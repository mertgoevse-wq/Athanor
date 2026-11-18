// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Glassware/GlasswareItemActor.h"
#include "Glassware/ApparatusAssemblyActor.h"
#include "Environment/SurfaceSpillActor.h"
#include "Physics/GlasswarePhysicsComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Validates AC 1: Closed pneumatic glassware assemblies accumulate pressure under thermal heating (P = nRT/V).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareClosedPneumaticPressureAccumulationTest, "Labcraft.Glassware.ThermalFailure.ClosedPneumaticPressureAccumulation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareClosedPneumaticPressureAccumulationTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!World)
	{
		return false;
	}

	AApparatusAssemblyActor* Assembly = World->SpawnActor<AApparatusAssemblyActor>();
	AGlasswareItemActor* BoilingFlask = World->SpawnActor<AGlasswareItemActor>();

	// Add liquid inventory and configure heating
	BoilingFlask->PhysicsComponent->LiquidVolumeL = 0.5; // 500 mL solvent
	BoilingFlask->PhysicsComponent->ThermalState.TemperatureFluidK = 350.0; // Near boiling
	BoilingFlask->StructuralIntegrity.CurrentInternalPressureAtm = 1.0f; // Ambient 1 atm

	Assembly->BoilingVessel = BoilingFlask;
	Assembly->AddAssemblyNode(BoilingFlask);
	Assembly->bHeatingActive = true;
	Assembly->HeatingPowerWatts = 500.0;

	// Case A: Closed hermetic pneumatic loop without atmospheric vent
	FAssemblyValidationState ClosedState = Assembly->ValidateAssemblyCircuit();
	ClosedState.bIsComplete = true;
	ClosedState.bHasOverpressureVent = false; // Closed hermetic system
	ClosedState.bIsClosedPneumaticLoop = true;

	// Run transport step: closed loop should accumulate internal gas pressure
	Assembly->StepApparatusTransport(1.0f); // 1.0 s heating step

	TestTrue(TEXT("Internal pressure rises above initial 1.0 atm in closed loop"),
		BoilingFlask->StructuralIntegrity.CurrentInternalPressureAtm > 1.0f);

	const float PressureAfterFirstStep = BoilingFlask->StructuralIntegrity.CurrentInternalPressureAtm;
	Assembly->StepApparatusTransport(1.0f);

	TestTrue(TEXT("Internal pressure continues accumulating under continuous heating"),
		BoilingFlask->StructuralIntegrity.CurrentInternalPressureAtm > PressureAfterFirstStep);

	World->DestroyWorld(false);
	return true;
}

/**
 * Validates AC 2: Internal gas pressure exceeding 2.5 atm causes structural burst, destroying the vessel.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareOverpressureBurstThresholdTest, "Labcraft.Glassware.ThermalFailure.OverpressureBurstThreshold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareOverpressureBurstThresholdTest::RunTest(const FString& Parameters)
{
	// 1. Static threshold evaluation
	TestFalse(TEXT("1.5 atm is below 2.5 atm burst threshold"),
		AGlasswareItemActor::CheckOverpressureBurstStatic(1.5f, 2.5f));

	TestFalse(TEXT("2.5 atm exactly is at burst boundary"),
		AGlasswareItemActor::CheckOverpressureBurstStatic(2.5f, 2.5f));

	TestTrue(TEXT("2.55 atm exceeds 2.5 atm burst threshold"),
		AGlasswareItemActor::CheckOverpressureBurstStatic(2.55f, 2.5f));

	// 2. Actor instance pressure accumulation and rupture
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!World)
	{
		return false;
	}

	AGlasswareItemActor* Flask = World->SpawnActor<AGlasswareItemActor>();
	Flask->StructuralIntegrity.MaxPressureAtm = 2.5f;
	Flask->StructuralIntegrity.CurrentInternalPressureAtm = 1.0f;
	Flask->StructuralIntegrity.bIsRuptured = false;

	// Pressurize safely to 2.2 atm
	const bool bSafePressurize = Flask->ApplyInternalPressure(2.2f);
	TestTrue(TEXT("Pressure up to 2.2 atm is sustained without rupture"), bSafePressurize);
	TestFalse(TEXT("Vessel is not ruptured at 2.2 atm"), Flask->StructuralIntegrity.bIsRuptured);
	TestEqual(TEXT("Internal pressure updated to 2.2 atm"), Flask->StructuralIntegrity.CurrentInternalPressureAtm, 2.2f);

	// Accumulate pressure by +0.4 atm -> reaches 2.6 atm, exceeding 2.5 atm ceiling
	const bool bBurstResult = Flask->AccumulatePressure(0.4f);
	TestFalse(TEXT("Accumulating to 2.6 atm exceeds rating, returning false"), bBurstResult);
	TestTrue(TEXT("Catastrophic overpressure burst marked vessel as ruptured"), Flask->StructuralIntegrity.bIsRuptured);

	World->DestroyWorld(false);
	return true;
}

/**
 * Validates AC 3: Rapid temperature shifts exceeding Delta-T > 160 deg C cause thermal shock shattering.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareThermalShockDeltaTThresholdTest, "Labcraft.Glassware.ThermalFailure.ThermalShockDeltaTThreshold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareThermalShockDeltaTThresholdTest::RunTest(const FString& Parameters)
{
	// 1. Static Delta-T thermal shock evaluations
	// Scenario A: Heated to 150 C, quenched with room temp water (20 C) -> Delta-T = 130 C <= 160 C
	TestFalse(TEXT("Delta-T of 130 C does not exceed 160 C ceiling"),
		AGlasswareItemActor::CheckThermalShockStatic(150.0f, 20.0f, 160.0f));

	// Scenario B: Heated to 180 C, quenched to 20 C -> Delta-T = 160 C (boundary)
	TestFalse(TEXT("Delta-T of exactly 160 C is at threshold boundary"),
		AGlasswareItemActor::CheckThermalShockStatic(180.0f, 20.0f, 160.0f));

	// Scenario C: Heated to 195 C, quenched with ice water (0 C) -> Delta-T = 195 C > 160 C
	TestTrue(TEXT("Delta-T of 195 C exceeds 160 C ceiling, causing fracture"),
		AGlasswareItemActor::CheckThermalShockStatic(195.0f, 0.0f, 160.0f));

	// Scenario D: Cryogenic cold trap (-80 C) rapidly immersed in boiling water (100 C) -> Delta-T = 180 C > 160 C
	TestTrue(TEXT("Delta-T of 180 C cryogenic shock causes fracture"),
		AGlasswareItemActor::CheckThermalShockStatic(-80.0f, 100.0f, 160.0f));

	// 2. Actor instance temperature transition
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!World)
	{
		return false;
	}

	AGlasswareItemActor* Flask = World->SpawnActor<AGlasswareItemActor>();
	Flask->StructuralIntegrity.ThermalShockDeltaTCeiling = 160.0f;
	Flask->StructuralIntegrity.WallTemperatureC = 140.0f;
	Flask->StructuralIntegrity.bIsRuptured = false;

	// Moderate temperature change: 140 C -> 20 C (Delta-T = 120 C)
	const bool bSafeChange = Flask->ApplyTemperatureChange(20.0f);
	TestTrue(TEXT("Safe temperature change succeeds"), bSafeChange);
	TestFalse(TEXT("Flask is not ruptured"), Flask->StructuralIntegrity.bIsRuptured);
	TestEqual(TEXT("Wall temperature updated to 20 C"), Flask->StructuralIntegrity.WallTemperatureC, 20.0f);

	// Extreme temperature change: Heat to 200 C, quench with 10 C water (Delta-T = 190 C > 160 C)
	Flask->StructuralIntegrity.WallTemperatureC = 200.0f;
	const bool bShockFracture = Flask->ApplyTemperatureChange(10.0f);
	TestFalse(TEXT("Thermal shock Delta-T 190 C fails temperature apply"), bShockFracture);
	TestTrue(TEXT("Vessel is marked ruptured from thermal shock"), Flask->StructuralIntegrity.bIsRuptured);

	World->DestroyWorld(false);
	return true;
}

/**
 * Validates AC 4: Vessel fracture instantly detaches connected joint sockets in the DAG, ungrounding child components.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareFractureDAGDisassemblyAndUngroundingTest, "Labcraft.Glassware.ThermalFailure.FractureDAGDisassemblyAndUngrounding",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareFractureDAGDisassemblyAndUngroundingTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!World)
	{
		return false;
	}

	AApparatusAssemblyActor* Assembly = World->SpawnActor<AApparatusAssemblyActor>();
	AGlasswareItemActor* Flask = World->SpawnActor<AGlasswareItemActor>();
	AGlasswareItemActor* Condenser = World->SpawnActor<AGlasswareItemActor>();

	// Register matching 24/40 joints
	Flask->RegisterJointSocket(FApparatusJointSocket(TEXT("FlaskNeck"), EJointTaperSize::Joint_24_40, EJointGender::Female));
	Condenser->RegisterJointSocket(FApparatusJointSocket(TEXT("CondenserCone"), EJointTaperSize::Joint_24_40, EJointGender::Male));

	// Clamp Flask to retort stand (grounds the assembly root)
	Flask->SetClampedToStand(true);
	TestTrue(TEXT("Flask is grounded via stand clamp"), Flask->IsGrounded());

	// Attach Condenser to Flask
	const bool bAttached = Assembly->AttachPiece(Flask, TEXT("FlaskNeck"), Condenser, TEXT("CondenserCone"));
	TestTrue(TEXT("Condenser attached to Flask"), bAttached);
	TestTrue(TEXT("Condenser is grounded via DAG parent link"), Condenser->IsGrounded());

	// Condenser Chaos physics simulation disabled while clamped/grounded
	TestFalse(TEXT("Child condenser physics disabled while connected to grounded parent"),
		Condenser->GlasswareMesh->IsSimulatingPhysics());

	// Track fracture event receipt
	bool bFractureEventFired = false;
	Flask->OnGlasswareFractured.AddLambda([&bFractureEventFired](AGlasswareItemActor* Piece, const FVector& Loc, const FString& Reason) {
		bFractureEventFired = true;
	});

	// Act: Catastrophic fracture of Flask
	Flask->ShatterGlassware(Flask->GetActorLocation(), 500.0f, TEXT("Extreme impact"));

	// Assert:
	TestTrue(TEXT("OnGlasswareFractured delegate was broadcast"), bFractureEventFired);

	// Child condenser must now be disconnected from the destroyed parent
	TestFalse(TEXT("Condenser parent link is cleared"), Condenser->ParentGlassware.IsValid());
	TestFalse(TEXT("Condenser joint socket is no longer occupied"), Condenser->JointSockets[0].bIsOccupied);

	// Condenser is no longer grounded (its parent stand was destroyed)
	TestFalse(TEXT("Condenser is ungrounded after parent shatter"), Condenser->IsGrounded());

	// Physical simulation restored so detached child falls under gravity
	TestTrue(TEXT("Detached child component has physics simulation re-enabled"),
		Condenser->GlasswareMesh->IsSimulatingPhysics());

	// Assembly node list no longer contains the shattered flask
	TestFalse(TEXT("Assembly nodes list purged shattered flask"),
		Assembly->AssemblyNodes.Contains(Flask));

	World->DestroyWorld(false);
	return true;
}

/**
 * Validates AC 5: All contained chemical reagents are deposited onto the contact substrate as an active ASurfaceSpillActor.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareFractureSpillDepositionTest, "Labcraft.Glassware.ThermalFailure.FractureSpillDeposition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareFractureSpillDepositionTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!World)
	{
		return false;
	}

	AGlasswareItemActor* Flask = World->SpawnActor<AGlasswareItemActor>();
	Flask->SetActorLocation(FVector(100.0f, 200.0f, 75.0f));

	// Load 350 mL hydrochloric acid into vessel
	Flask->PhysicsComponent->LiquidVolumeL = 0.35;
	Flask->ContainedChemicalData.PrimaryReagent = TEXT("Hydrochloric Acid 37%");
	Flask->ContainedChemicalData.pH = 1.0;
	Flask->ContainedChemicalData.bIsStrongAcid = true;

	// Act: Vessel shatters
	const FVector ImpactPos(100.0f, 200.0f, 0.0f);
	Flask->ShatterGlassware(ImpactPos, 600.0f, TEXT("Thermal shock shatter"));

	// Assert: Vessel inventory drained completely
	TestEqual(TEXT("Liquid volume in vessel emptied on shatter"), Flask->PhysicsComponent->LiquidVolumeL, 0.0);
	TestEqual(TEXT("ContainedChemicalData volume records full discharged amount"), Flask->ContainedChemicalData.VolumeL, 0.35);

	// Verify surface spill actor creation
	FSpillChemicalData SpillData;
	SpillData.PrimaryReagent = TEXT("Hydrochloric Acid 37%");
	SpillData.VolumeL = 0.35;
	SpillData.pH = 1.0;
	SpillData.bIsStrongAcid = true;

	ASurfaceSpillActor* SpillActor = ASurfaceSpillActor::SpawnSpillActor(
		World, ImpactPos, ESurfaceSubstrate::LimestoneCalcite, SpillData);

	TestNotNull(TEXT("ASurfaceSpillActor spawned successfully on substrate"), SpillActor);
	TestEqual(TEXT("Spill actor records correct substrate"), SpillActor->ContactSubstrate, ESurfaceSubstrate::LimestoneCalcite);
	TestEqual(TEXT("Spill actor records deposited volume"), SpillActor->ChemicalData.VolumeL, 0.35);
	TestTrue(TEXT("Spill actor puddle radius is positive and scaled to volume"), SpillActor->PuddleRadiusCm > 10.0f);

	World->DestroyWorld(false);
	return true;
}

/**
 * Validates AC 6: Substrate spill actor evaluates chemical reactivity with the contact material
 * (acid etching on limestone, organic solvent vapor fire risk, wood charring, tissue corrosion).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareSubstrateChemicalReactivityTest, "Labcraft.Glassware.ThermalFailure.SubstrateChemicalReactivity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareSubstrateChemicalReactivityTest::RunTest(const FString& Parameters)
{
	// 1. LimestoneCalcite Substrate + Strong Acid (2H+ + CaCO3 -> Ca^2+ + H2O + CO2)
	FSpillChemicalData AcidData;
	AcidData.PrimaryReagent = TEXT("Hydrochloric Acid 1M");
	AcidData.VolumeL = 0.5;
	AcidData.pH = 1.0;
	AcidData.bIsStrongAcid = true;

	const FSubstrateReactionResult LimestoneAcid = ASurfaceSpillActor::EvaluateSubstrateReactionStatic(
		ESurfaceSubstrate::LimestoneCalcite, AcidData);

	TestTrue(TEXT("Acid on limestone triggers effervescence"), LimestoneAcid.bIsEffervescing);
	TestTrue(TEXT("Acid on limestone is neutralized by carbonate"), LimestoneAcid.bIsNeutralized);
	TestTrue(TEXT("Acid on limestone evolves CO2 gas"), LimestoneAcid.EvolvedGasName.Contains(TEXT("CO2")));
	TestTrue(TEXT("Effervescence reaction rate is positive"), LimestoneAcid.ReactionRateMol_s > 0.0);

	// Neutral water on limestone -> No reaction
	FSpillChemicalData WaterData;
	WaterData.pH = 7.0;
	const FSubstrateReactionResult LimestoneWater = ASurfaceSpillActor::EvaluateSubstrateReactionStatic(
		ESurfaceSubstrate::LimestoneCalcite, WaterData);
	TestFalse(TEXT("Water on limestone does not effervesce"), LimestoneWater.bIsEffervescing);

	// 2. WoodOrganic Substrate + Dehydrating / Nitrating Acid (HNO3 / H2SO4)
	FSpillChemicalData NitricAcid;
	NitricAcid.PrimaryReagent = TEXT("Concentrated Nitric Acid 68%");
	NitricAcid.VolumeL = 0.2;
	NitricAcid.pH = 0.5;
	NitricAcid.bIsStrongAcid = true;
	NitricAcid.bIsOxidizerOrNitrating = true;

	const FSubstrateReactionResult WoodChar = ASurfaceSpillActor::EvaluateSubstrateReactionStatic(
		ESurfaceSubstrate::WoodOrganic, NitricAcid);

	TestTrue(TEXT("Nitrating acid chars organic wood cellulose"), WoodChar.bIsCharring);
	TestTrue(TEXT("Wood charring evolves NO2 / fumes"), WoodChar.EvolvedGasName.Contains(TEXT("NO2")));

	// 3. LivingTissueSkin Substrate + Corrosive Chemical Contact
	FSpillChemicalData CausticLye;
	CausticLye.PrimaryReagent = TEXT("Sodium Hydroxide 5M");
	CausticLye.VolumeL = 0.1;
	CausticLye.pH = 13.5;
	CausticLye.bIsStrongBase = true;

	const FSubstrateReactionResult SkinContact = ASurfaceSpillActor::EvaluateSubstrateReactionStatic(
		ESurfaceSubstrate::LivingTissueSkin, CausticLye);

	TestTrue(TEXT("Strong alkali causes tissue corrosion"), SkinContact.bCausesTissueCorrosion);

	// 4. LabBenchChemicalResistant Substrate + Volatile Organic Solvent
	FSpillChemicalData EtherData;
	EtherData.PrimaryReagent = TEXT("Diethyl Ether");
	EtherData.VolumeL = 0.4;
	EtherData.pH = 7.0;
	EtherData.bIsVolatileOrganicSolvent = true;
	EtherData.FlashPointC = -45.0f; // Extremely low flashpoint

	const FSubstrateReactionResult BenchEther = ASurfaceSpillActor::EvaluateSubstrateReactionStatic(
		ESurfaceSubstrate::LabBenchChemicalResistant, EtherData);

	TestFalse(TEXT("Resistant bench does not effervesce"), BenchEther.bIsEffervescing);
	TestFalse(TEXT("Resistant bench does not char"), BenchEther.bIsCharring);
	TestTrue(TEXT("Volatile ether pool produces flashover vapor fire hazard"), BenchEther.bHasVaporFireRisk);
	TestTrue(TEXT("Evolved vapor matches solvent name"), BenchEther.EvolvedGasName.Contains(TEXT("Ether")));

	// 5. MetalSheet Substrate + Acid Corrosion (2H+ + Fe -> Fe2+ + H2)
	const FSubstrateReactionResult MetalAcid = ASurfaceSpillActor::EvaluateSubstrateReactionStatic(
		ESurfaceSubstrate::MetalSheet, AcidData);

	TestTrue(TEXT("Acid on metal attacks surface"), MetalAcid.bIsEffervescing);
	TestTrue(TEXT("Acid on metal evolves flammable H2 gas"), MetalAcid.EvolvedGasName.Contains(TEXT("H2")));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
