// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Thermal/ThermalNetwork.h"
#include "Physics/GlasswarePhysicsComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * AC-1: 3-Node Thermal Boundary Network Steady-State Accuracy.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThermalNetworkSteadyStateTest, "Labcraft.ReactionEngine.Thermal.ThreeNodeModelAccuracy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThermalNetworkSteadyStateTest::RunTest(const FString& Parameters)
{
	FVesselThermalProperties Props;
	Props.FluidMassKg = 0.5; // 500 mL water
	Props.FluidHeatCapacityJ_kgK = 4184.0;
	Props.ConvectiveH_FluidW_m2K = 800.0; // 500 RPM stirrer
	Props.ConvectiveH_EnvW_m2K = 450.0;   // Oil bath

	FThermalBoundaryState InitialState;
	InitialState.TemperatureFluidK = 293.15;
	InitialState.TemperatureGlassInnerK = 293.15;
	InitialState.TemperatureGlassOuterK = 293.15;

	constexpr double OilBathTempK = 373.15;
	const FThermalBoundaryState SteadyState = FThermalNetwork::IntegrateToSteadyState(
		InitialState, Props, OilBathTempK, 600.0, 0.05);

	// Steady-state verification:
	// T_fluid = 353 K (+/- 2 K), T_glass_in = 360 K, T_glass_out = 358 K, Q = 120 W (+/- 10 W)
	TestNearlyEqual(TEXT("Steady-state fluid temperature matches expectation (353 K)"),
		SteadyState.TemperatureFluidK, 353.0, 2.0);

	TestNearlyEqual(TEXT("Steady-state inner glass wall temperature (360 K)"),
		SteadyState.TemperatureGlassInnerK, 360.0, 2.0);

	TestNearlyEqual(TEXT("Steady-state outer glass wall temperature (358 K)"),
		SteadyState.TemperatureGlassOuterK, 358.0, 2.0);

	TestNearlyEqual(TEXT("Steady-state heat flux matches expectation (120 W)"),
		SteadyState.HeatFluxFluidToInnerW, 120.0, 10.0);

	return true;
}

/**
 * AC-2: Thermal Shock Temperature Gradient and Breaking Threshold Test.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThermalShockThresholdTest, "Labcraft.ReactionEngine.Thermal.ThermalShockThreshold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThermalShockThresholdTest::RunTest(const FString& Parameters)
{
	FVesselThermalProperties Props;
	Props.ThermalShockThresholdRate = 50.0; // 50 °C/s

	FThermalBoundaryState State;
	State.TemperatureFluidK = 293.15;
	State.TemperatureGlassInnerK = 293.15;
	State.TemperatureGlassOuterK = 293.15;

	// 1. Sub-critical step: oil bath at 373 K yields dT/dt ~ 12 °C/s < 50 °C/s
	const FThermalBoundaryState SubCritical = FThermalNetwork::StepThermalNetwork(
		State, Props, 0.0, 373.15, 0.1);

	TestTrue(TEXT("Sub-critical heating rate is below 50 °C/s"), SubCritical.MaxRateOfTempChangeGlass < 50.0);
	TestFalse(TEXT("Thermal shock not exceeded for sub-critical heating"), SubCritical.bThermalShockExceeded);

	// 2. Severe thermal shock: liquid nitrogen quench (-196 °C / 77 K) on hot vessel (500 K)
	State.TemperatureGlassOuterK = 500.0;
	State.TemperatureGlassInnerK = 480.0;
	const FThermalBoundaryState SevereQuench = FThermalNetwork::StepThermalNetwork(
		State, Props, 0.0, 77.0, 0.01);

	TestTrue(TEXT("Severe thermal shock rate exceeds threshold"), SevereQuench.MaxRateOfTempChangeGlass > 50.0);
	TestTrue(TEXT("Thermal shock breakage event triggered"), SevereQuench.bThermalShockExceeded);

	return true;
}

/**
 * AC-3: Vacuum Implosion Buckling Pressure Test.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareImplosionBucklingTest, "Labcraft.ReactionEngine.Physics.VacuumImplosionBuckling",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareImplosionBucklingTest::RunTest(const FString& Parameters)
{
	FGlasswarePhysicalState FlaskState;
	FlaskState.RadiusMm = 30.0;        // 30 mm (60 mm diameter)
	FlaskState.WallThicknessMm = 2.0;  // 2 mm wall
	FlaskState.YoungModulusGpa = 64.0; // Borosilicate glass 64 GPa
	FlaskState.PoissonRatio = 0.20;

	const double PcritBar = FlaskState.CalculateCriticalBucklingPressureBar();

	// Yields P_critical = 0.15 bar (+/- 0.02 bar)
	TestNearlyEqual(TEXT("Critical buckling pressure for 60 mm flask is 0.15 bar"), PcritBar, 0.15, 0.02);

	// Evacuation to high vacuum (Internal = 0.01 bar, External = 1.00 bar -> DeltaP = 0.99 bar > P_critical)
	const bool bImplodes = FlaskState.CheckImplosionCondition(1.00, 0.01);
	TestTrue(TEXT("Vacuum differential of 0.99 bar triggers vessel implosion"), bImplodes);

	// Safe differential (Internal = 0.90 bar, External = 1.00 bar -> DeltaP = 0.10 bar < P_critical)
	const bool bSafe = FlaskState.CheckImplosionCondition(1.00, 0.90);
	TestFalse(TEXT("Pressure differential of 0.10 bar is mechanically safe"), bSafe);

	return true;
}

/**
 * AC-4: Torricelli Volumetric Outflow and Viscous Damping.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTorricelliOutflowTest, "Labcraft.ReactionEngine.Physics.TorricelliOutflow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTorricelliOutflowTest::RunTest(const FString& Parameters)
{
	constexpr double Cd = 0.62;
	constexpr double OutletAreaM2 = 0.0001; // 1 cm^2 nozzle
	constexpr double LiquidHeadM = 0.10;    // 10 cm column height

	// Outflow at 90° pouring tilt (water, mu = 0.001 Pa*s)
	const double Q_Water = FGlasswarePhysicalState::CalculateTorricelliOutflow(
		Cd, OutletAreaM2, LiquidHeadM, 0.001, 90.0);

	TestTrue(TEXT("Water pours with positive volumetric flow rate"), Q_Water > 0.0);

	// Outflow with high viscosity glycerol (mu = 1.4 Pa*s) throttles flow
	const double Q_Glycerol = FGlasswarePhysicalState::CalculateTorricelliOutflow(
		Cd, OutletAreaM2, LiquidHeadM, 1.4, 90.0);

	TestTrue(TEXT("Viscous glycerol flow rate is strongly throttled compared to water"), Q_Glycerol < Q_Water * 0.5);

	// Outflow upright (Tilt = 0°) or opposing gravity: flow ceases
	const double Q_Upright = FGlasswarePhysicalState::CalculateTorricelliOutflow(
		Cd, OutletAreaM2, LiquidHeadM, 0.001, 0.0);

	TestNearlyEqual(TEXT("Flow ceases when vessel is upright (tilt = 0)"), Q_Upright, 0.0, 1.0e-9);

	// Head = 0: flow ceases
	const double Q_Empty = FGlasswarePhysicalState::CalculateTorricelliOutflow(
		Cd, OutletAreaM2, 0.0, 0.001, 90.0);

	TestNearlyEqual(TEXT("Flow ceases when liquid head reaches zero"), Q_Empty, 0.0, 1.0e-9);

	return true;
}

/**
 * AC-5: Adiabatic Thermal Runaway Evaluation.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThermalRunawayEvaluationTest, "Labcraft.ReactionEngine.Thermal.AdiabaticThermalRunaway",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThermalRunawayEvaluationTest::RunTest(const FString& Parameters)
{
	// Exothermic reaction: Delta H = -200 kJ/mol, 1.0 mol reacting, 0.5 kg solvent (Cp = 2.5 kJ/(kg*K))
	// Thermal mass m*Cp = 0.5 * 2.5 = 1.25 kJ/K
	// Delta T = 200 / 1.25 = 160 K. Initial T = 293 K -> T_final = 453 K
	double DeltaTempK = 0.0;
	double FinalTempK = 0.0;

	const bool bRunaway = FThermalNetwork::CheckThermalRunaway(
		-200.0, 1.0, 0.5, 2.5,
		15.0,  // dT/dt = 15 °C/s (> 10 °C/s threshold)
		250.0, // Q_gen = 250 W
		100.0, // Q_rem = 100 W (Q_gen / Q_rem = 2.5 > 1.5)
		DeltaTempK,
		FinalTempK);

	TestNearlyEqual(TEXT("Adiabatic temperature rise is exactly 160 K"), DeltaTempK, 160.0, 0.1);
	TestNearlyEqual(TEXT("Final adiabatic mixture temperature reaches 453 K"), FinalTempK, 453.15, 0.2);
	TestTrue(TEXT("Thermal runaway condition met"), bRunaway);

	return true;
}

/**
 * AC-6: Peroxide Auto-Oxidation Detonation Threshold.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPeroxideDetonationTest, "Labcraft.ReactionEngine.Physics.PeroxideDetonation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPeroxideDetonationTest::RunTest(const FString& Parameters)
{
	double Overpressure = 0.0;
	double DamageRadius = 0.0;

	// 1. Fresh ether ([Peroxide] = 0.02 M) with mechanical disturbance -> Safe
	const bool bFreshSafe = FGlasswarePhysicalState::EvaluatePeroxideDetonation(
		0.02, true, Overpressure, DamageRadius);
	TestFalse(TEXT("Fresh ether with low peroxide concentration does not detonate"), bFreshSafe);

	// 2. Aged ether ([Peroxide] = 0.15 M > 0.10 M) undisturbed -> Stable until disturbed
	const bool bUndisturbed = FGlasswarePhysicalState::EvaluatePeroxideDetonation(
		0.15, false, Overpressure, DamageRadius);
	TestFalse(TEXT("Aged ether remains undisturbed without mechanical shock"), bUndisturbed);

	// 3. Aged ether with mechanical shock (grinding stopper / dropped) -> Detonation
	const bool bDetonation = FGlasswarePhysicalState::EvaluatePeroxideDetonation(
		0.15, true, Overpressure, DamageRadius);
	TestTrue(TEXT("Critical peroxide concentration with mechanical shock triggers detonation"), bDetonation);
	TestNearlyEqual(TEXT("Calculated blast overpressure is 2.0 bar at 1 m"), Overpressure, 2.0, 0.1);
	TestNearlyEqual(TEXT("Calculated damage blast radius is 3.5 m"), DamageRadius, 3.5, 0.1);

	return true;
}

/**
 * AC-7: Incompatible Chemical Mixing Hazard Detection.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIncompatibleMixingTest, "Labcraft.ReactionEngine.Physics.IncompatibleMixingHazard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FIncompatibleMixingTest::RunTest(const FString& Parameters)
{
	FString Precipitate;
	FString GasEvolved;
	bool bIsToxic = false;

	// Test Sodium Azide + Copper(II) Sulfate
	const bool bHazardAzideCopper = FGlasswarePhysicalState::CheckIncompatibleMixingHazard(
		TEXT("Sodium Azide NaN3"), TEXT("Copper(II) Sulfate CuSO4"),
		Precipitate, GasEvolved, bIsToxic);

	TestTrue(TEXT("Azide + Copper mixing flags critical hazard"), bHazardAzideCopper);
	TestTrue(TEXT("Precipitates explosive copper azide"), Precipitate.Contains(TEXT("Copper(II) Azide")));
	TestTrue(TEXT("Flags toxic/explosive hazard"), bIsToxic);

	// Test Cyanide + Acid
	const bool bHazardCyanideAcid = FGlasswarePhysicalState::CheckIncompatibleMixingHazard(
		TEXT("Potassium Cyanide KCN"), TEXT("Hydrochloric Acid HCl"),
		Precipitate, GasEvolved, bIsToxic);

	TestTrue(TEXT("Cyanide + Acid mixing flags lethal hazard"), bHazardCyanideAcid);
	TestTrue(TEXT("Evolves HCN gas"), GasEvolved.Contains(TEXT("HCN")));
	TestTrue(TEXT("Flags lethal toxic gas"), bIsToxic);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
