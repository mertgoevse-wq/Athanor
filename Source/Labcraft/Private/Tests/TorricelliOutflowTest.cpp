// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Glassware/TorricelliOutflowComponent.h"
#include "Glassware/GlasswareItemActor.h"
#include "Engine/World.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Validates dynamic spill threshold angle calculations across varying vessel fill fractions.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTorricelliDynamicSpillThresholdTest, "Labcraft.Glassware.TorricelliDynamicSpillThreshold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTorricelliDynamicSpillThresholdTest::RunTest(const FString& Parameters)
{
	UTorricelliOutflowComponent* OutflowComp = NewObject<UTorricelliOutflowComponent>();
	TestNotNull(TEXT("OutflowComponent allocated"), OutflowComp);

	const double MaxCap = 0.5; // 500 mL beaker

	// 1. Completely full vessel (f = 1.0): Should spill at very shallow tilt
	const float FullSpillAngle = OutflowComp->CalculateDynamicSpillThreshold(0.5, MaxCap);
	TestTrue(TEXT("Full vessel spills at shallow angle (<= 15 deg)"), FullSpillAngle <= 15.0f);

	// 2. Half-full vessel (f = 0.5): Intermediate tilt (~45 deg)
	const float HalfSpillAngle = OutflowComp->CalculateDynamicSpillThreshold(0.25, MaxCap);
	TestTrue(TEXT("Half-full vessel spills between 35 and 65 deg"), HalfSpillAngle >= 35.0f && HalfSpillAngle <= 65.0f);

	// 3. Nearly empty vessel (f = 0.05): Requires steep tilt (> 75 deg)
	const float LowSpillAngle = OutflowComp->CalculateDynamicSpillThreshold(0.025, MaxCap);
	TestTrue(TEXT("Low-fill vessel requires steep tilt (>= 75 deg)"), LowSpillAngle >= 75.0f);

	// 4. Empty vessel (0.0 L): Returns 90 deg
	const float EmptySpillAngle = OutflowComp->CalculateDynamicSpillThreshold(0.0, MaxCap);
	TestEqual(TEXT("Empty vessel cannot spill until completely horizontal (90 deg)"), EmptySpillAngle, 90.0f);

	return true;
}

/**
 * Validates capillary meniscus adhesion pinning preventing micro-dribble jitter.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTorricelliCapillaryAdhesionPinningTest, "Labcraft.Glassware.TorricelliCapillaryAdhesionPinning",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTorricelliCapillaryAdhesionPinningTest::RunTest(const FString& Parameters)
{
	UTorricelliOutflowComponent* OutflowComp = NewObject<UTorricelliOutflowComponent>();
	OutflowComp->CapillaryAdhesionAngleDeg = 4.0f; // 4° adhesion pin

	const double CurrentVol = 0.25;
	const double MaxCap = 0.5;
	const double VesselRadius = 0.035; // 35 mm radius
	const float SpillAngle = 45.0f;

	// 1. Below spill angle (e.g. 30°): Head is 0
	const float HeadBelow = OutflowComp->CalculateEffectiveHeadM(30.0f, SpillAngle, CurrentVol, MaxCap, VesselRadius);
	TestEqual(TEXT("Effective head is 0 below spill threshold"), HeadBelow, 0.0f);

	// 2. Inside capillary pinning window: Tilt = SpillAngle + 2° (Adhesion is 4°)
	// Excess tilt is 2°, which is <= 4° adhesion pinning threshold.
	const float HeadPinned = OutflowComp->CalculateEffectiveHeadM(47.0f, SpillAngle, CurrentVol, MaxCap, VesselRadius);
	TestEqual(TEXT("Capillary meniscus holds fluid during adhesion delay window"), HeadPinned, 0.0f);

	// 3. Exceeds capillary pinning threshold: Tilt = SpillAngle + 8° (4° past adhesion threshold)
	const float HeadFlowing = OutflowComp->CalculateEffectiveHeadM(53.0f, SpillAngle, CurrentVol, MaxCap, VesselRadius);
	TestTrue(TEXT("Effective head becomes positive once adhesion is broken"), HeadFlowing > 0.0f);
	TestTrue(TEXT("Effective head is within realistic meniscus bounds (1 mm to 70 mm)"), HeadFlowing >= 0.001f && HeadFlowing <= (VesselRadius * 2.0));

	return true;
}

/**
 * Validates Torricelli outflow rate scaling from slow droplet to rapid decanting.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTorricelliOutflowRateAndScalingTest, "Labcraft.Glassware.TorricelliOutflowRateAndScaling",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTorricelliOutflowRateAndScalingTest::RunTest(const FString& Parameters)
{
	UTorricelliOutflowComponent* OutflowComp = NewObject<UTorricelliOutflowComponent>();
	OutflowComp->DischargeCoefficientCd = 0.62;
	OutflowComp->OrificeRadiusM = 0.008; // 8 mm radius orifice

	// 1. Zero head yields zero flow rate
	const double FlowZero = OutflowComp->CalculateTorricelliFlowRateL_s(0.0);
	TestEqual(TEXT("Zero head yields zero discharge"), FlowZero, 0.0);

	// 2. Small head (1 mm = 0.001 m) through a fully open 8 mm orifice is NOT a drip:
	//    Q = 0.62 * pi * 0.008^2 * sqrt(2 * 9.80665 * 0.001) * 1000 ~= 0.0175 L/s (17.5 mL/s).
	const double FlowSmallHeadFullOpen = OutflowComp->CalculateTorricelliFlowRateL_s(0.001);
	TestTrue(TEXT("1 mm head, fully open orifice, is ~17.5 mL/s (not a drip)"),
		FlowSmallHeadFullOpen > 0.015 && FlowSmallHeadFullOpen < 0.020);

	// 2b. Drip regime is reached by a barely opened wetted lip (WettedOpeningFraction = 0.01):
	//     0.01 * 0.0175 L/s ~= 0.000175 L/s, inside [MinDropFlowRateL_s, DrippingFlowThresholdL_s).
	const double FlowDrop = OutflowComp->CalculateTorricelliFlowRateL_s(0.001, 0.001, 0.01);
	TestTrue(TEXT("Barely open lip yields a drip (>= 0.05 mL/s and < Dripping threshold)"),
		FlowDrop >= OutflowComp->MinDropFlowRateL_s && FlowDrop < OutflowComp->DrippingFlowThresholdL_s);

	// 2c. Zero opening yields zero flow, and opening fraction scales flow monotonically
	TestEqual(TEXT("Closed lip yields zero discharge"), OutflowComp->CalculateTorricelliFlowRateL_s(0.001, 0.001, 0.0), 0.0);
	TestTrue(TEXT("Wider opening yields more flow"),
		OutflowComp->CalculateTorricelliFlowRateL_s(0.010, 0.001, 0.5) > OutflowComp->CalculateTorricelliFlowRateL_s(0.010, 0.001, 0.1));

	// 3. Large head (50 mm = 0.050 m): Rapid bulk decanting
	const double FlowDecant = OutflowComp->CalculateTorricelliFlowRateL_s(0.050);
	TestTrue(TEXT("Large head yields rapid decanting (> 30 mL/s)"), FlowDecant >= 0.030);
	TestTrue(TEXT("Flow rate is capped at MaxDecantFlowRateL_s"), FlowDecant <= OutflowComp->MaxDecantFlowRateL_s);

	// 4. Monotonic scaling: Q(50 mm) > Q(1 mm)
	TestTrue(TEXT("Torricelli discharge rate increases monotonically with fluid head"), FlowDecant > FlowSmallHeadFullOpen);

	// 4b. Regression: the component must not tick itself. AGlasswareItemActor::Tick steps it once per frame;
	//     a second self-tick previously double-stepped the simulation (2x drain rate).
	TestFalse(TEXT("Outflow component does not tick on its own (no double stepping)"), OutflowComp->PrimaryComponentTick.bCanEverTick);

	// 5. Viscosity damping: Viscous liquid (e.g. 0.050 Pa*s vs 0.001 Pa*s water) flows slower
	const double FlowViscous = OutflowComp->CalculateTorricelliFlowRateL_s(0.050, 0.050);
	TestTrue(TEXT("Viscous fluid experiences viscous wall damping"), FlowViscous < FlowDecant);

	return true;
}

/**
 * Validates two-phase atomic chemical transfer reservation and commit.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTorricelliTwoPhaseChemicalTransferTest, "Labcraft.Glassware.TorricelliTwoPhaseChemicalTransfer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTorricelliTwoPhaseChemicalTransferTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!World)
	{
		return false;
	}

	UTorricelliOutflowComponent* OutflowComp = NewObject<UTorricelliOutflowComponent>();
	AGlasswareItemActor* SourceVessel = World->SpawnActor<AGlasswareItemActor>();
	AGlasswareItemActor* TargetVessel = World->SpawnActor<AGlasswareItemActor>();

	SourceVessel->PhysicsComponent->LiquidVolumeL = 0.250; // 250 mL
	SourceVessel->PhysicsComponent->MaxCapacityL = 0.500;
	TargetVessel->PhysicsComponent->LiquidVolumeL = 0.000; // Empty
	TargetVessel->PhysicsComponent->MaxCapacityL = 0.500;

	// 1. Phase 1: Reserve transfer of 0.050 L (50 mL)
	const bool bReserved = OutflowComp->ReserveChemicalTransfer(
		0.050,
		SourceVessel,
		TargetVessel,
		FVector::ZeroVector,
		ESurfaceSubstrate::LabBenchChemicalResistant);

	TestTrue(TEXT("Transfer reservation successful"), bReserved);
	TestTrue(TEXT("Active reservation flag set"), OutflowComp->ActiveReservation.bIsActive);
	TestEqual(TEXT("Reserved volume recorded"), OutflowComp->ActiveReservation.ReservedVolumeL, 0.050);

	// Volumes must NOT change during reservation phase
	TestEqual(TEXT("Source volume unchanged prior to commit"), SourceVessel->PhysicsComponent->LiquidVolumeL, 0.250);
	TestEqual(TEXT("Target volume unchanged prior to commit"), TargetVessel->PhysicsComponent->LiquidVolumeL, 0.000);

	// 2. Phase 2: Commit transfer
	const bool bCommitted = OutflowComp->CommitChemicalTransfer();
	TestTrue(TEXT("Transfer commit successful"), bCommitted);
	TestFalse(TEXT("Active reservation cleared after commit"), OutflowComp->ActiveReservation.bIsActive);

	// Total mass/volume conservation verified
	TestEqual(TEXT("Source vessel volume deducted cleanly"), SourceVessel->PhysicsComponent->LiquidVolumeL, 0.200);
	TestEqual(TEXT("Target vessel volume credited cleanly"), TargetVessel->PhysicsComponent->LiquidVolumeL, 0.050);
	TestEqual(TEXT("Total system volume strictly conserved"),
		SourceVessel->PhysicsComponent->LiquidVolumeL + TargetVessel->PhysicsComponent->LiquidVolumeL, 0.250);

	// 3. Test cancellation: Reserve transfer then cancel
	const bool bRes2 = OutflowComp->ReserveChemicalTransfer(
		0.050,
		SourceVessel,
		TargetVessel,
		FVector::ZeroVector,
		ESurfaceSubstrate::LabBenchChemicalResistant);
	TestTrue(TEXT("Second reservation accepted"), bRes2);

	OutflowComp->CancelChemicalTransfer();
	TestFalse(TEXT("Reservation cancelled"), OutflowComp->ActiveReservation.bIsActive);
	TestEqual(TEXT("Source volume unchanged after cancellation"), SourceVessel->PhysicsComponent->LiquidVolumeL, 0.200);

	World->DestroyWorld(false);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
