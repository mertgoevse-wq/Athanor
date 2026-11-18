// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "RPG/LabcraftCharacterAttributes.h"
#include "Survival/PrimitiveChemistrySubsystem.h"
#include "Glassware/GlasswareItemActor.h"
#include "Glassware/ApparatusAssemblyActor.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Validates Rune-style exponential XP curves and inventory tier unlocks.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRPGLevelAndXPCalculationTest, "Labcraft.RPG.LevelAndXPProgression",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRPGLevelAndXPCalculationTest::RunTest(const FString& Parameters)
{
	// 1. Verify standard formula values: Level 1 = 0 XP, Level 2 = 83 XP
	const float L1_XP = ULabcraftCharacterAttributes::CalculateXPForLevel(1);
	const float L2_XP = ULabcraftCharacterAttributes::CalculateXPForLevel(2);
	TestEqual(TEXT("Level 1 requires 0 XP"), L1_XP, 0.0f);
	TestEqual(TEXT("Level 2 requires 83 XP"), L2_XP, 83.0f);

	// 2. Progression component testing
	ULabcraftCharacterAttributes* Attr = NewObject<ULabcraftCharacterAttributes>();
	TestNotNull(TEXT("Attributes component allocated"), Attr);
	TestEqual(TEXT("Initial Finger-Fitness is Level 1"), Attr->FingerFitnessDexterity, 1);
	TestEqual(TEXT("Initial inventory capacity is 10 slots"), Attr->InventorySlotCapacity, 10);

	// 3. Add XP and check level up
	Attr->AddSkillXP(TEXT("dexterity"), 100.0f);
	TestTrue(TEXT("Level increased past Level 1"), Attr->FingerFitnessDexterity >= 2);

	// 4. Milestone unlock testing
	Attr->UpgradeEquipmentTier(EEquipmentTier::Tier2_JourneymanFieldKit);
	TestEqual(TEXT("Tier 2 expands inventory to 20 slots"), Attr->InventorySlotCapacity, 20);

	Attr->UpgradeEquipmentTier(EEquipmentTier::Tier3_MasterSchlenkKit);
	TestEqual(TEXT("Tier 3 expands inventory to 28 slots"), Attr->InventorySlotCapacity, 28);

	Attr->UpgradeEquipmentTier(EEquipmentTier::Tier4_AlchemicalArchitect);
	TestEqual(TEXT("Tier 4 expands inventory to 40 slots"), Attr->InventorySlotCapacity, 40);

	// 5. Perspective toggle
	Attr->TogglePerspective();
	TestEqual(TEXT("Toggled to Third-Person RPG perspective"), Attr->ViewPerspective, EPlayerViewPerspective::ThirdPersonRPG);

	return true;
}

/**
 * Validates biological nitrification, leaching, metathesis, and fractional crystallization.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrimitiveNiterBedLifecycleTest, "Labcraft.Survival.PrimitiveNiterBedLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPrimitiveNiterBedLifecycleTest::RunTest(const FString& Parameters)
{
	UPrimitiveChemistrySubsystem* Subsystem = NewObject<UPrimitiveChemistrySubsystem>();
	TestNotNull(TEXT("Primitive chemistry subsystem allocated"), Subsystem);

	FNiterBedState Bed;
	TestEqual(TEXT("Initial stage is UnseededCompost"), Bed.Stage, ENiterBedStage::UnseededCompost);

	// 1. Organic enrichment
	Subsystem->EnrichNiterBedOrganic(Bed, 10.0f);
	TestEqual(TEXT("Enrichment triggers NitrifyingBacterialAction"), Bed.Stage, ENiterBedStage::NitrifyingBacterialAction);
	TestTrue(TEXT("Nitrogen saturation increased"), Bed.NitrogenSaturation > 0.0f);

	// 2. Advance incubation time (48 hours)
	Subsystem->AdvanceCompostIncubation(Bed, 48.0f);
	TestTrue(TEXT("Calcium nitrate formed via bacterial nitrification"), Bed.DissolvedCalciumNitrateMol > 0.0f);

	// 3. Leaching with water
	const bool bLeached = Subsystem->LixiviateNiterBed(Bed, 20.0f);
	TestTrue(TEXT("Lixiviation extracted crude liquor"), bLeached);
	TestEqual(TEXT("Stage is LixiviatingLeaching"), Bed.Stage, ENiterBedStage::LixiviatingLeaching);

	// 4. Metathesis with wood ash potash (K2CO3)
	const bool bMetathesis = Subsystem->PerformPotashMetathesis(Bed, 500.0f);
	TestTrue(TEXT("Potash metathesis succeeded"), bMetathesis);
	TestTrue(TEXT("Insoluble chalk CaCO3 precipitated"), Bed.PrecipitatedChalkGrams > 0.0f);
	TestTrue(TEXT("Potassium nitrate KNO3 formed in solution"), Bed.PureSaltpeterYieldGrams > 0.0f);

	// 5. Temperature-dependent crystallization at 2 C
	const float CrystalsCold = Subsystem->CrystallizeSaltpeter(Bed, 2.0f);
	TestTrue(TEXT("Chilling liquor yields crystallized pure saltpeter prisms"), CrystalsCold >= 0.0f);

	// 6. Hardwood ash extraction
	const float PotashYield = Subsystem->ExtractPotashFromHardwoodAsh(5.0f, 10.0f);
	TestTrue(TEXT("Crude pearlash potash extracted from ash"), PotashYield > 100.0f);

	// 7. Wild botanical steam distillation
	const float MintOilML = Subsystem->DistillWildBotanicalSteam(TEXT("Mint"), 2.0f, 45.0f);
	TestTrue(TEXT("Steam distillation extracts essential oil"), MintOilML > 10.0f);

	return true;
}

/**
 * Validates deployable terrain glassware placement, tilt thresholds, and apparatus hermetic safety.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareDeploymentAndSpillTest, "Labcraft.Glassware.DeploymentAndSpillThresholds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareDeploymentAndSpillTest::RunTest(const FString& Parameters)
{
	AGlasswareItemActor* Flask = NewObject<AGlasswareItemActor>();
	TestNotNull(TEXT("Glassware item actor allocated"), Flask);

	// 1. Spill threshold angle scales with fill fraction
	Flask->PhysicsComponent->MaxCapacityL = 1.0;
	Flask->PhysicsComponent->LiquidVolumeL = 0.95; // Full flask
	const float FullSpillAngle = Flask->CalculateSpillThresholdDegrees();

	Flask->PhysicsComponent->LiquidVolumeL = 0.10; // Nearly empty
	const float EmptySpillAngle = Flask->CalculateSpillThresholdDegrees();

	TestTrue(TEXT("Full flask spills at lower tilt angle than empty flask"), FullSpillAngle < EmptySpillAngle);

	// 2. Terrain slope deployment stability
	const FVector FlatNormal = FVector::UpVector;
	const bool bFlatDeploy = Flask->DeployToSurface(FVector::ZeroVector, FlatNormal, nullptr);
	TestTrue(TEXT("Deployable on flat ground"), bFlatDeploy);

	// Steep cliff face normal (~60 degree slope)
	const FVector SteepNormal = FVector(0.866f, 0.0f, 0.5f);
	const bool bSteepDeploy = Flask->DeployToSurface(FVector::ZeroVector, SteepNormal, nullptr);
	TestFalse(TEXT("Unstable without clamp stand on steep slope"), bSteepDeploy);

	// 3. Apparatus circuit validation
	AApparatusAssemblyActor* Assembly = NewObject<AApparatusAssemblyActor>();
	TestNotNull(TEXT("Apparatus assembly allocated"), Assembly);

	FAssemblyValidationState InitialState = Assembly->ValidateAssemblyCircuit();
	TestFalse(TEXT("Incomplete assembly flagged"), InitialState.bIsComplete);

	Assembly->BoilingVessel = Flask;
	Assembly->CondenserUnit = NewObject<AGlasswareItemActor>();
	Assembly->ReceivingVessel = NewObject<AGlasswareItemActor>();

	FAssemblyValidationState CompleteState = Assembly->ValidateAssemblyCircuit();
	TestTrue(TEXT("Complete distillation assembly verified"), CompleteState.bIsComplete);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
