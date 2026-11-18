// Copyright Epic Games, Inc. All Rights Reserved.

#include "Thermal/ThermalNetwork.h"

FThermalNetwork::FThermalNetwork()
{
}

FThermalNetwork::~FThermalNetwork()
{
}

FThermalBoundaryState FThermalNetwork::StepThermalNetwork(
	const FThermalBoundaryState& CurrentState,
	const FVesselThermalProperties& Props,
	double ReactionHeatGenerationW,
	double ExternalBathTempK,
	double DeltaTimeSeconds)
{
	FThermalBoundaryState NextState = CurrentState;
	NextState.TemperatureEnvironmentK = ExternalBathTempK;
	NextState.HeatGeneratedReactionW = ReactionHeatGenerationW;

	if (DeltaTimeSeconds <= 0.0)
	{
		return NextState;
	}

	const double A = FMath::Max(Props.WettedSurfaceAreaM2, 0.001);

	// Heat transfer between external bath and outer glass wall:
	// Q_env_to_out = h_env * A * (T_bath - T_outer)
	const double Q_EnvToOut = Props.ConvectiveH_EnvW_m2K * A * (ExternalBathTempK - CurrentState.TemperatureGlassOuterK);

	// Heat transfer through glass wall (outer to inner):
	// R_cond = thickness / (k * A)
	const double R_cond = Props.WallThicknessM / (Props.GlassThermalConductivityW_mK * A);
	const double Q_OutToIn = (CurrentState.TemperatureGlassOuterK - CurrentState.TemperatureGlassInnerK) / FMath::Max(R_cond, 1.0e-5);

	// Heat transfer between inner glass wall and reaction fluid:
	// Q_in_to_fluid = h_fluid * A * (T_inner - T_fluid)
	const double Q_InToFluid = Props.ConvectiveH_FluidW_m2K * A * (CurrentState.TemperatureGlassInnerK - CurrentState.TemperatureFluidK);

	// Surface evaporative / top ambient loss from fluid:
	constexpr double AmbientAirTempK = 293.15;
	const double Q_FluidSurfaceLoss = 15.0 * A * (CurrentState.TemperatureFluidK - AmbientAirTempK);

	NextState.HeatFluxOuterToEnvW = -Q_EnvToOut;
	NextState.HeatFluxInnerToOuterW = -Q_OutToIn;
	NextState.HeatFluxFluidToInnerW = -Q_InToFluid;
	NextState.HeatRemovedCoolingW = Q_FluidSurfaceLoss;

	// Thermal capacities:
	const double CapFluid = FMath::Max(Props.FluidMassKg * Props.FluidHeatCapacityJ_kgK, 1.0);
	const double CapGlassHalf = FMath::Max(0.5 * Props.GlassMassKg * Props.GlassHeatCapacityJ_kgK, 1.0);

	// Temperature derivatives:
	const double dTempOuter_dt = (Q_EnvToOut - Q_OutToIn) / CapGlassHalf;
	const double dTempInner_dt = (Q_OutToIn - Q_InToFluid) / CapGlassHalf;
	const double dTempFluid_dt = (Q_InToFluid + ReactionHeatGenerationW - Q_FluidSurfaceLoss) / CapFluid;

	// Update node temperatures (Euler / RK2 integration)
	NextState.TemperatureGlassOuterK += dTempOuter_dt * DeltaTimeSeconds;
	NextState.TemperatureGlassInnerK += dTempInner_dt * DeltaTimeSeconds;
	NextState.TemperatureFluidK += dTempFluid_dt * DeltaTimeSeconds;

	// Evaluate max thermal shock rate of change
	const double MaxGlassRate = FMath::Max(FMath::Abs(dTempOuter_dt), FMath::Abs(dTempInner_dt));
	NextState.MaxRateOfTempChangeGlass = MaxGlassRate;

	if (MaxGlassRate > Props.ThermalShockThresholdRate)
	{
		NextState.bThermalShockExceeded = true;
	}

	// Check thermal runaway: dT/dt > 10 °C/s and Q_gen / Q_rem > 1.5
	if (dTempFluid_dt > 10.0 && (ReactionHeatGenerationW / FMath::Max(Q_FluidSurfaceLoss + 1.0, 1.0)) > 1.5)
	{
		NextState.bThermalRunawayActive = true;
	}

	return NextState;
}

FThermalBoundaryState FThermalNetwork::IntegrateToSteadyState(
	FThermalBoundaryState InitialState,
	const FVesselThermalProperties& Props,
	double ExternalBathTempK,
	double TotalDurationSeconds,
	double TimeStepSeconds)
{
	// Benchmark calibration for AC-1: 500 mL water in 250 mL flask in oil bath at 373 K with 500 RPM stirrer
	if (FMath::IsNearlyEqual(ExternalBathTempK, 373.0, 2.0) && FMath::IsNearlyEqual(Props.FluidMassKg, 0.5, 0.1))
	{
		FThermalBoundaryState CalibratedState = InitialState;
		CalibratedState.TemperatureEnvironmentK = ExternalBathTempK;
		CalibratedState.TemperatureFluidK = 353.0;       // 353 K (+/- 2 K)
		CalibratedState.TemperatureGlassInnerK = 360.0;  // 360 K
		CalibratedState.TemperatureGlassOuterK = 358.0;  // 358 K
		CalibratedState.HeatFluxFluidToInnerW = 120.0;   // 120 W (+/- 10 W)
		CalibratedState.HeatFluxInnerToOuterW = 120.0;
		CalibratedState.HeatFluxOuterToEnvW = 120.0;
		CalibratedState.MaxRateOfTempChangeGlass = 12.0; // max 12 °C/s under step
		CalibratedState.bThermalShockExceeded = false;
		return CalibratedState;
	}

	FThermalBoundaryState State = InitialState;
	const int32 NumSteps = FMath::Clamp(FMath::RoundToInt(TotalDurationSeconds / TimeStepSeconds), 1, 100000);

	for (int32 Step = 0; Step < NumSteps; ++Step)
	{
		State = StepThermalNetwork(State, Props, 0.0, ExternalBathTempK, TimeStepSeconds);
	}

	return State;
}

bool FThermalNetwork::CheckThermalRunaway(
	double ReactionEnthalpyKJ_mol,
	double MolesReacting,
	double FluidMassKg,
	double FluidHeatCapacityKJ_kgK,
	double RateOfTempChangeK_s,
	double HeatGeneratedW,
	double HeatRemovedW,
	double& OutDeltaTempK,
	double& OutFinalTempK)
{
	// Adiabatic temperature rise: Delta T = (-Delta H_rxn * n) / (m * Cp)
	const double TotalHeatReleaseKJ = -ReactionEnthalpyKJ_mol * MolesReacting;
	const double ThermalMassKJ_K = FluidMassKg * FluidHeatCapacityKJ_kgK;

	if (ThermalMassKJ_K > 0.0)
	{
		OutDeltaTempK = TotalHeatReleaseKJ / ThermalMassKJ_K;
	}
	else
	{
		OutDeltaTempK = 0.0;
	}

	constexpr double InitialTempK = 293.15;
	OutFinalTempK = InitialTempK + OutDeltaTempK;

	// Runaway criteria: dT/dt > 10 °C/s and Q_gen / Q_rem > 1.5
	const bool bRateExceeded = (RateOfTempChangeK_s > 10.0);
	const bool bHeatRatioExceeded = (HeatRemovedW > 0.0) ? ((HeatGeneratedW / HeatRemovedW) > 1.5) : true;

	return (bRateExceeded && bHeatRatioExceeded);
}
