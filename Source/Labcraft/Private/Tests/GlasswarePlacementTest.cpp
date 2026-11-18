// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Glassware/GlasswareItemActor.h"
#include "Physics/GlasswarePhysicsComponent.h"
#include "Engine/World.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Validates flat-bottom vessel (beaker, Erlenmeyer) slope stability thresholds (< 15 deg).
 * Acceptance Criteria 1: Flat-bottom vessels placed on slopes < 15 deg remain stable without tipping.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareFlatBottomSlopeStabilityTest, "Labcraft.Glassware.Placement.FlatBottomSlopeStability",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareFlatBottomSlopeStabilityTest::RunTest(const FString& Parameters)
{
	// 1. Flat surface (0 deg): Beaker and Erlenmeyer are completely stable
	const EGlasswarePlacementStability BeakerFlat = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::Beaker, 0.0f, false, false);
	TestEqual(TEXT("Beaker on flat surface is Stable"), BeakerFlat, EGlasswarePlacementStability::Stable);

	const EGlasswarePlacementStability ErlenmeyerFlat = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::ErlenmeyerFlask, 0.0f, false, false);
	TestEqual(TEXT("Erlenmeyer flask on flat surface is Stable"), ErlenmeyerFlat, EGlasswarePlacementStability::Stable);

	// 2. Mild slopes (< 15 deg): Should remain stable
	const EGlasswarePlacementStability BeakerSlope10 = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::Beaker, 10.0f, false, false);
	TestEqual(TEXT("Beaker on 10 deg slope is Stable"), BeakerSlope10, EGlasswarePlacementStability::Stable);

	const EGlasswarePlacementStability ErlenmeyerSlope14 = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::ErlenmeyerFlask, 14.5f, false, false);
	TestEqual(TEXT("Erlenmeyer on 14.5 deg slope is Stable"), ErlenmeyerSlope14, EGlasswarePlacementStability::Stable);

	// 3. Slope at or above 15 deg (and <= 18 deg): Triggers tipping instability
	const EGlasswarePlacementStability BeakerSlope15 = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::Beaker, 15.0f, false, false);
	TestEqual(TEXT("Beaker on 15 deg slope experiences tipping instability"), BeakerSlope15, EGlasswarePlacementStability::UnstableSlopeTipping);

	const EGlasswarePlacementStability ErlenmeyerSlope17 = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::ErlenmeyerFlask, 17.5f, false, false);
	TestEqual(TEXT("Erlenmeyer on 17.5 deg slope experiences tipping instability"), ErlenmeyerSlope17, EGlasswarePlacementStability::UnstableSlopeTipping);

	return true;
}

/**
 * Validates round-bottom flask rolling and tipping instability on flat surfaces without cork ring.
 * Acceptance Criteria 2: Round-bottom flasks placed on flat surfaces without cork ring or clamp roll and tip.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareRoundBottomInstabilityTest, "Labcraft.Glassware.Placement.RoundBottomInstability",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareRoundBottomInstabilityTest::RunTest(const FString& Parameters)
{
	// 1. Unsupported round-bottom flasks on flat ground (0 deg) roll and tip over
	const EGlasswarePlacementStability RoundBottomFlat = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::RoundBottomFlask, 0.0f, false, false);
	TestEqual(TEXT("Round-bottom flask unsupported on flat surface is UnstableRollingTipping"),
		RoundBottomFlat, EGlasswarePlacementStability::UnstableRollingTipping);

	const EGlasswarePlacementStability TwoNeckFlat = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::TwoNeckFlask, 0.0f, false, false);
	TestEqual(TEXT("Two-neck flask unsupported on flat surface is UnstableRollingTipping"),
		TwoNeckFlat, EGlasswarePlacementStability::UnstableRollingTipping);

	const EGlasswarePlacementStability ThreeNeckFlat = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::ThreeNeckFlask, 0.0f, false, false);
	TestEqual(TEXT("Three-neck flask unsupported on flat surface is UnstableRollingTipping"),
		ThreeNeckFlat, EGlasswarePlacementStability::UnstableRollingTipping);

	// 2. Supported by cork ring: Round-bottom flask rests stably like a flat-bottom vessel
	const EGlasswarePlacementStability CorkRingFlat = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::RoundBottomFlask, 0.0f, false, true);
	TestEqual(TEXT("Round-bottom flask on cork ring on flat surface is Stable"),
		CorkRingFlat, EGlasswarePlacementStability::Stable);

	const EGlasswarePlacementStability CorkRingSlope10 = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::RoundBottomFlask, 10.0f, false, true);
	TestEqual(TEXT("Round-bottom flask on cork ring on 10 deg slope is Stable"),
		CorkRingSlope10, EGlasswarePlacementStability::Stable);

	// 3. Cork ring on steep slope (>= 15 deg) still tips over
	const EGlasswarePlacementStability CorkRingSlope16 = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::RoundBottomFlask, 16.0f, false, true);
	TestEqual(TEXT("Round-bottom flask on cork ring on 16 deg slope experiences tipping instability"),
		CorkRingSlope16, EGlasswarePlacementStability::UnstableSlopeTipping);

	return true;
}

/**
 * Validates dynamic composite Center-of-Mass shift from liquid filling and vessel tilting.
 * Acceptance Criteria 3: Liquid filling shifts Center-of-Mass downward and toward fill centroid.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareCompositeCenterOfMassShiftTest, "Labcraft.Glassware.Placement.CompositeCenterOfMassShift",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareCompositeCenterOfMassShiftTest::RunTest(const FString& Parameters)
{
	const double TareMassKg = 0.20; // 200 g empty flask
	const FVector TareCoMLocalUU(0.0f, 0.0f, 5.0f); // Centroid is 5 cm above base
	const double LiquidDensityKg_L = 1.0; // Water (1 kg/L)
	const double VesselRadiusM = 0.04; // 4 cm radius (8 cm diameter)
	const double VesselHeightM = 0.12; // 12 cm height

	// 1. Empty vessel (0.0 L): Composite CoM equals tare CoM exactly
	const FVector CoMEmpty = AGlasswareItemActor::CalculateCompositeCenterOfMass(
		TareMassKg, TareCoMLocalUU, 0.0, LiquidDensityKg_L, VesselRadiusM, VesselHeightM, 0.0f);
	TestEqual(TEXT("Empty vessel composite CoM equals tare CoM"), CoMEmpty, TareCoMLocalUU);

	// 2. Liquid filling shifts composite CoM downward:
	// A shallow liquid fill (e.g. 0.10 L) sits near the bottom of the vessel (centroid z ~= 1 cm).
	// Because z_liquid < z_tare (1 cm < 5 cm), adding liquid MUST lower the composite Z coordinate.
	const FVector CoMFilled = AGlasswareItemActor::CalculateCompositeCenterOfMass(
		TareMassKg, TareCoMLocalUU, 0.15, LiquidDensityKg_L, VesselRadiusM, VesselHeightM, 0.0f);

	TestTrue(TEXT("Liquid filling lowers the composite vertical Center-of-Mass"), CoMFilled.Z < TareCoMLocalUU.Z);
	TestEqual(TEXT("Upright vessel has zero lateral CoM offset"), CoMFilled.X, 0.0f);
	TestEqual(TEXT("Upright vessel has zero lateral Y CoM offset"), CoMFilled.Y, 0.0f);

	// 3. Tilting the vessel shifts the liquid centroid laterally toward the pour lip / tilt direction
	const FVector CoMTilted = AGlasswareItemActor::CalculateCompositeCenterOfMass(
		TareMassKg, TareCoMLocalUU, 0.15, LiquidDensityKg_L, VesselRadiusM, VesselHeightM, 30.0f);

	TestTrue(TEXT("Tilting vessel shifts CoM laterally in tilt direction (X > 0)"), CoMTilted.X > 0.0f);
	TestTrue(TEXT("Tilted CoM Z coordinate remains below tare centroid"), CoMTilted.Z < TareCoMLocalUU.Z);

	return true;
}

/**
 * Validates 10 Hz throttling of Chaos physics Center-of-Mass and mass updates.
 * Acceptance Criteria 4: CoM updates are throttled to 10 Hz (0.1 s) or dispatched immediately on pour completion.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareCoMUpdateThrottlingTest, "Labcraft.Glassware.Placement.CoMUpdateThrottling",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareCoMUpdateThrottlingTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!World)
	{
		return false;
	}

	AGlasswareItemActor* Vessel = World->SpawnActor<AGlasswareItemActor>();
	TestNotNull(TEXT("GlasswareItemActor spawned"), Vessel);

	// 1. Initial state
	Vessel->TareMassKg = 0.20;
	Vessel->TareCoMLocalUU = FVector(0.0f, 0.0f, 5.0f);
	Vessel->PhysicsComponent->LiquidVolumeL = 0.25;

	// 2. Mark dirty: CoM is scheduled for update
	Vessel->MarkCoMDirty();

	// 3. High-frequency tick (16.6 ms = 60 Hz frame):
	// Accumulator (0.0166 s) is well below throttle interval (0.1 s = 10 Hz).
	// Update should be throttled and dirty flag should persist.
	Vessel->Tick(0.0166f);
	TestTrue(TEXT("Update is throttled on sub-10Hz frame (dirty flag remains set)"), Vessel->IsCoMDirty_ForTesting());

	// 4. Tick past the 0.1 s threshold: Accumulator exceeds 0.1 s
	Vessel->Tick(0.090f); // 0.0166 + 0.090 = 0.1066 s >= 0.10 s
	TestFalse(TEXT("Update executes once 10 Hz (0.1 s) threshold is crossed (dirty flag cleared)"), Vessel->IsCoMDirty_ForTesting());

	// 5. Discrete immediate update (bForce = true): Dispatches immediately without waiting for timer
	Vessel->MarkCoMDirty();
	TestTrue(TEXT("Marked dirty again"), Vessel->IsCoMDirty_ForTesting());

	Vessel->UpdateCompositeCenterOfMass(true);
	TestFalse(TEXT("Forced immediate update dispatches without timer delay"), Vessel->IsCoMDirty_ForTesting());

	World->DestroyWorld(false);
	return true;
}

/**
 * Validates retort stand clamping locking the assembly root against tipping.
 * Acceptance Criteria 5: Clamping glassware to a retort stand locks assembly root, preventing tipping regardless of CoM.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareRetortStandClampLockTest, "Labcraft.Glassware.Placement.RetortStandClampLock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareRetortStandClampLockTest::RunTest(const FString& Parameters)
{
	// 1. Clamped flat-bottom vessel is StableClamped even on extreme slopes
	const EGlasswarePlacementStability ClampedFlat = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::Beaker, 0.0f, true, false);
	TestEqual(TEXT("Clamped beaker on flat surface is StableClamped"), ClampedFlat, EGlasswarePlacementStability::StableClamped);

	const EGlasswarePlacementStability ClampedSlope25 = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::Beaker, 25.0f, true, false);
	TestEqual(TEXT("Clamped beaker on 25 deg slope is StableClamped"), ClampedSlope25, EGlasswarePlacementStability::StableClamped);

	const EGlasswarePlacementStability ClampedSlope60 = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::ErlenmeyerFlask, 60.0f, true, false);
	TestEqual(TEXT("Clamped Erlenmeyer on 60 deg slope is StableClamped"), ClampedSlope60, EGlasswarePlacementStability::StableClamped);

	// 2. Clamped round-bottom flask without cork ring is StableClamped
	const EGlasswarePlacementStability ClampedRoundBottom = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::RoundBottomFlask, 0.0f, true, false);
	TestEqual(TEXT("Clamped round-bottom flask unsupported by cork ring is StableClamped"),
		ClampedRoundBottom, EGlasswarePlacementStability::StableClamped);

	return true;
}

/**
 * Validates static-to-kinetic friction transition on slopes > 18 deg causing sliding down incline.
 * Acceptance Criteria 6: Placing glassware on slopes > 18 deg triggers static-to-kinetic friction transition.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareStaticToKineticFrictionTransitionTest, "Labcraft.Glassware.Placement.StaticToKineticFrictionTransition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareStaticToKineticFrictionTransitionTest::RunTest(const FString& Parameters)
{
	// 1. Slope <= 18 deg is in the static friction regime (may tip if >= 15 deg, but does not slide)
	const EGlasswarePlacementStability Slope18 = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::Beaker, 18.0f, false, false);
	TestEqual(TEXT("18.0 deg slope is UnstableSlopeTipping (static friction still holds base)"),
		Slope18, EGlasswarePlacementStability::UnstableSlopeTipping);

	// 2. Slope > 18 deg triggers static-to-kinetic friction transition: SlidingSlipping
	const EGlasswarePlacementStability Slope18Point5 = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::Beaker, 18.5f, false, false);
	TestEqual(TEXT("18.5 deg slope triggers static-to-kinetic friction transition (SlidingSlipping)"),
		Slope18Point5, EGlasswarePlacementStability::SlidingSlipping);

	const EGlasswarePlacementStability Slope30 = AGlasswareItemActor::EvaluatePlacementStabilityStatic(
		EGlasswareType::ErlenmeyerFlask, 30.0f, false, false);
	TestEqual(TEXT("30 deg slope triggers SlidingSlipping"),
		Slope30, EGlasswarePlacementStability::SlidingSlipping);

	// 3. Actor DeployToSurface on steep incline (> 18 deg) triggers friction transition state
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (World)
	{
		AGlasswareItemActor* Actor = World->SpawnActor<AGlasswareItemActor>();
		TestNotNull(TEXT("Actor spawned"), Actor);

		// Normal for 25 deg slope: cos(25 deg) = 0.9063, sin(25 deg) = 0.4226
		const FVector Normal25Deg = FVector(0.4226f, 0.0f, 0.9063f).GetSafeNormal();
		const bool bDeployed = Actor->DeployToSurface(FVector::ZeroVector, Normal25Deg, nullptr);

		TestFalse(TEXT("Deploy to 25 deg slope fails stable deployment"), bDeployed);
		TestTrue(TEXT("Static-to-kinetic transition flag is set"), Actor->bHasTransitionedToKineticFriction);
		TestEqual(TEXT("Friction coefficient drops to kinetic"), Actor->CurrentFrictionCoeff, Actor->KineticFrictionCoeff);
		TestEqual(TEXT("Placement stability recorded as SlidingSlipping"), Actor->PlacementStabilityState, EGlasswarePlacementStability::SlidingSlipping);

		World->DestroyWorld(false);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
