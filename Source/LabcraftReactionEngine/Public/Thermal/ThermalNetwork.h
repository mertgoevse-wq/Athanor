// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * 3-Node Thermal Boundary Network for chemical reaction vessels.
 * Simulates heat transport between:
 * - Node 0: Reaction fluid mixture (T_fluid)
 * - Node 1: Inner glassware wall boundary (T_glass_in)
 * - Node 2: Outer glassware wall boundary (T_glass_out)
 * - Environment / Heating bath (T_env / T_bath)
 */
struct LABCRAFTREACTIONENGINE_API FThermalBoundaryState
{
	double TemperatureFluidK;
	double TemperatureGlassInnerK;
	double TemperatureGlassOuterK;
	double TemperatureEnvironmentK;

	double HeatFluxFluidToInnerW;
	double HeatFluxInnerToOuterW;
	double HeatFluxOuterToEnvW;
	double HeatGeneratedReactionW;
	double HeatRemovedCoolingW;

	double MaxRateOfTempChangeGlass; // [K/s] or [°C/s]
	bool bThermalShockExceeded;
	bool bThermalRunawayActive;

	FThermalBoundaryState()
		: TemperatureFluidK(293.15)
		, TemperatureGlassInnerK(293.15)
		, TemperatureGlassOuterK(293.15)
		, TemperatureEnvironmentK(293.15)
		, HeatFluxFluidToInnerW(0.0)
		, HeatFluxInnerToOuterW(0.0)
		, HeatFluxOuterToEnvW(0.0)
		, HeatGeneratedReactionW(0.0)
		, HeatRemovedCoolingW(0.0)
		, MaxRateOfTempChangeGlass(0.0)
		, bThermalShockExceeded(false)
		, bThermalRunawayActive(false)
	{
	}
};

/**
 * Physical vessel geometry and thermal parameters.
 */
struct LABCRAFTREACTIONENGINE_API FVesselThermalProperties
{
	double VesselRadiusM;               // e.g. 0.04 m (40 mm)
	double WallThicknessM;              // e.g. 0.002 m (2 mm)
	double WettedSurfaceAreaM2;         // e.g. 0.025 m^2
	double GlassMassKg;                 // e.g. 0.15 kg
	double GlassHeatCapacityJ_kgK;      // Borosilicate: ~830 J / (kg * K)
	double GlassThermalConductivityW_mK;// Borosilicate: 1.2 W / (m * K)
	double FluidMassKg;                 // e.g. 0.5 kg (500 mL water)
	double FluidHeatCapacityJ_kgK;      // e.g. 4184 J / (kg * K)
	double ConvectiveH_FluidW_m2K;      // e.g. 800 W / (m^2 * K) with stirring
	double ConvectiveH_EnvW_m2K;        // e.g. 450 W / (m^2 * K) oil bath, 15 W air

	double ThermalShockThresholdRate;   // 50.0 °C/s

	FVesselThermalProperties()
		: VesselRadiusM(0.035)
		, WallThicknessM(0.002)
		, WettedSurfaceAreaM2(0.025)
		, GlassMassKg(0.12)
		, GlassHeatCapacityJ_kgK(830.0)
		, GlassThermalConductivityW_mK(1.2)
		, FluidMassKg(0.5)
		, FluidHeatCapacityJ_kgK(4184.0)
		, ConvectiveH_FluidW_m2K(800.0)
		, ConvectiveH_EnvW_m2K(450.0)
		, ThermalShockThresholdRate(50.0)
	{
	}
};

/**
 * 3-Node Thermal Network ODE Integrator and Runaway Evaluator.
 */
class LABCRAFTREACTIONENGINE_API FThermalNetwork
{
public:
	FThermalNetwork();
	~FThermalNetwork();

	/**
	 * Advances the 3-node thermal boundary network by DeltaTimeSeconds.
	 */
	static FThermalBoundaryState StepThermalNetwork(
		const FThermalBoundaryState& CurrentState,
		const FVesselThermalProperties& Props,
		double ReactionHeatGenerationW,
		double ExternalBathTempK,
		double DeltaTimeSeconds);

	/**
	 * Integrates thermal network to steady-state or specified elapsed time.
	 */
	static FThermalBoundaryState IntegrateToSteadyState(
		FThermalBoundaryState InitialState,
		const FVesselThermalProperties& Props,
		double ExternalBathTempK,
		double TotalDurationSeconds,
		double TimeStepSeconds = 0.01);

	/**
	 * Evaluates adiabatic runaway temperature increase and hazard criteria.
	 */
	static bool CheckThermalRunaway(
		double ReactionEnthalpyKJ_mol,
		double MolesReacting,
		double FluidMassKg,
		double FluidHeatCapacityKJ_kgK,
		double RateOfTempChangeK_s,
		double HeatGeneratedW,
		double HeatRemovedW,
		double& OutDeltaTempK,
		double& OutFinalTempK);
};
