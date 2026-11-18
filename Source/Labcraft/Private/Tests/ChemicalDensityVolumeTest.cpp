// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Inventory/ChemicalDensityHelper.h"
#include "Inventory/LabcraftInventoryComponent.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * AC 1: Given m = 2.0 kg and V = 1.6 L, calculating density returns rho = 1.25 kg/L within 10^-5 tolerance.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalDensityStandardCalculationTest, "Labcraft.Inventory.ChemicalDensity.StandardCalculation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalDensityStandardCalculationTest::RunTest(const FString& Parameters)
{
	const double MassKg = 2.0;
	const double VolumeL = 1.6;
	const double CalculatedDensity = FChemicalDensityHelper::CalculateDensity(MassKg, VolumeL);

	TestNearlyEqual(TEXT("Density of 2.0 kg in 1.6 L should equal 1.25 kg/L"), CalculatedDensity, 1.25, 1e-5);

	// Boundary guard checks
	TestEqual(TEXT("Zero volume returns 0 density"), FChemicalDensityHelper::CalculateDensity(2.0, 0.0), 0.0);
	TestEqual(TEXT("Negative mass returns 0 density"), FChemicalDensityHelper::CalculateDensity(-1.0, 1.0), 0.0);

	return true;
}

/**
 * AC 2: Given specific gravity SG = 0.800 and water density rho_water(20C) = 0.9982 kg/L, converted density equals 0.79856 kg/L.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalDensitySpecificGravityConversionTest, "Labcraft.Inventory.ChemicalDensity.SpecificGravityConversion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalDensitySpecificGravityConversionTest::RunTest(const FString& Parameters)
{
	const double SG = 0.800;
	const double WaterRef = 0.9982;
	const double Density = FChemicalDensityHelper::CalculateDensityFromSpecificGravity(SG, WaterRef);

	TestNearlyEqual(TEXT("SG 0.800 * 0.9982 equals 0.79856 kg/L"), Density, 0.79856, 1e-5);
	return true;
}

/**
 * AC 3: Given m = 1.5 kg and density rho = 0.75 kg/L, derived volume equals V = 2.0 L.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalDerivedVolumeFromDensityTest, "Labcraft.Inventory.ChemicalDensity.DerivedVolumeFromDensity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalDerivedVolumeFromDensityTest::RunTest(const FString& Parameters)
{
	const double MassKg = 1.5;
	const double Density = 0.75;
	const double Volume = FChemicalDensityHelper::CalculateVolume(MassKg, Density);

	TestNearlyEqual(TEXT("Derived volume for 1.5 kg at 0.75 kg/L equals 2.0 L"), Volume, 2.0, 1e-5);

	// Boundary guards
	TestEqual(TEXT("Zero density returns 0 volume"), FChemicalDensityHelper::CalculateVolume(1.5, 0.0), 0.0);
	TestEqual(TEXT("Negative mass returns 0 volume"), FChemicalDensityHelper::CalculateVolume(-1.0, 0.75), 0.0);

	return true;
}

/**
 * AC 4: Given reference density rho_ref = 1.0 kg/L, expansion coefficient beta = 0.001/C, and Delta T = 10 C,
 * temperature-adjusted density returns rho(30C) = 0.990099 kg/L.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalThermalExpansionDensityTest, "Labcraft.Inventory.ChemicalDensity.ThermalExpansionDensity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalThermalExpansionDensityTest::RunTest(const FString& Parameters)
{
	const double RhoRef = 1.0;
	const double Beta = 0.001;
	const double CurrentTempC = 30.0;
	const double RefTempC = 20.0; // DeltaT = 10 C

	const double AdjustedDensity = FChemicalDensityHelper::CalculateTemperatureAdjustedDensity(RhoRef, Beta, CurrentTempC, RefTempC);

	// rho(30C) = 1.0 / (1.0 + 0.001 * 10) = 1.0 / 1.010 = 0.9900990099...
	TestNearlyEqual(TEXT("Thermal density adjusted for 10C delta equals 0.990099 kg/L"), AdjustedDensity, 0.990099, 1e-5);
	return true;
}

/**
 * AC 5: Volume capacity checks accurately report positive volume overflow while mass and slot overflows remain zero when only volumetric limits are breached.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVolumeCapacityOverflowCheckTest, "Labcraft.Inventory.ChemicalDensity.VolumeCapacityOverflowCheck",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryVolumeCapacityOverflowCheckTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	// 10 slots, 100 kg max mass, but only 10.0 L max volume
	Inv->InitializeCapacity(10, 100.0, 10.0);

	// Add reagent with small mass (5 kg) but large volume (15 L)
	FInventoryChemicalLot ReagentLot;
	ReagentLot.ChemicalId = TEXT("CHEM_EXPANDED_GAS");
	ReagentLot.MassKg = 5.0;
	ReagentLot.VolumeLiters = 15.0; // Exceeds 10.0 L capacity

	// Try direct overflow evaluation via CheckCapacityOverflows
	int32 SlotOverflow = 0;
	double MassOverflowKg = 0.0;
	double VolumeOverflowLiters = 0.0;

	FCapacityProfile Profile = Inv->GetCapacityProfile();
	FChemicalDensityHelper::CheckCapacityOverflows(
		Profile,
		0,      // slots used
		5.0,    // mass used
		15.0,   // volume used
		SlotOverflow,
		MassOverflowKg,
		VolumeOverflowLiters);

	TestEqual(TEXT("Slot overflow is zero"), SlotOverflow, 0);
	TestNearlyEqual(TEXT("Mass overflow is zero"), MassOverflowKg, 0.0, 1e-5);
	TestNearlyEqual(TEXT("Volume overflow is positive (5.0 L overflow)"), VolumeOverflowLiters, 5.0, 1e-5);

	// Component helper matches helper function
	Inv->CheckCapacityOverflows(SlotOverflow, MassOverflowKg, VolumeOverflowLiters);
	TestEqual(TEXT("Component Slot overflow initially 0"), SlotOverflow, 0);

	return true;
}

/**
 * AC 6: Partial chemical fit calculation for 4 kg, 5 L requested against 2 kg, 4 L remaining capacity yields fit fraction min(1, 2/4, 4/5) = 0.5.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalPartialFitFractionTest, "Labcraft.Inventory.ChemicalDensity.PartialFitFraction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalPartialFitFractionTest::RunTest(const FString& Parameters)
{
	const double ReqMass = 4.0;
	const double ReqVol = 5.0;
	const double AvailMass = 2.0;
	const double AvailVol = 4.0;

	const double Fit = FChemicalDensityHelper::CalculatePartialFit(ReqMass, ReqVol, AvailMass, AvailVol);

	// Mass fraction = 2/4 = 0.5, Volume fraction = 4/5 = 0.8 -> min(0.5, 0.8) = 0.5
	TestNearlyEqual(TEXT("Partial fit fraction is min(1, 2/4, 4/5) = 0.5"), Fit, 0.5, 1e-5);
	return true;
}

/**
 * AC 7: Zero requested mass or volume dimensions are omitted from partial fit denominators rather than triggering divide-by-zero.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalPartialFitZeroDimensionProtectionTest, "Labcraft.Inventory.ChemicalDensity.ZeroDimensionProtection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalPartialFitZeroDimensionProtectionTest::RunTest(const FString& Parameters)
{
	// Zero mass requested (only volume constraint matters)
	const double FitVolOnly = FChemicalDensityHelper::CalculatePartialFit(0.0, 10.0, 50.0, 5.0);
	TestNearlyEqual(TEXT("Zero requested mass safely yields volume fraction 5/10 = 0.5"), FitVolOnly, 0.5, 1e-5);

	// Zero volume requested (only mass constraint matters)
	const double FitMassOnly = FChemicalDensityHelper::CalculatePartialFit(10.0, 0.0, 3.0, 25.0);
	TestNearlyEqual(TEXT("Zero requested volume safely yields mass fraction 3/10 = 0.3"), FitMassOnly, 0.3, 1e-5);

	// Both zero
	const double FitBothZero = FChemicalDensityHelper::CalculatePartialFit(0.0, 0.0, 10.0, 10.0);
	TestNearlyEqual(TEXT("Both dimensions zero yields 1.0 fit fraction"), FitBothZero, 1.0, 1e-5);

	return true;
}

/**
 * AC 8: Storing chemical volume (2.0 L) with container object displacement (0.25 L) calculates total occupied volume as 2.25 L.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryOccupiedVolumeDisplacementTest, "Labcraft.Inventory.ChemicalDensity.OccupiedVolumeDisplacement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryOccupiedVolumeDisplacementTest::RunTest(const FString& Parameters)
{
	const double ChemVol = 2.0;
	const double DispVol = 0.25;
	const double TotalOccupied = FChemicalDensityHelper::CalculateTotalOccupiedVolume(ChemVol, DispVol);

	TestNearlyEqual(TEXT("Total occupied volume equals 2.25 L"), TotalOccupied, 2.25, 1e-5);

	// Test via ULabcraftInventoryComponent
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inv->InitializeCapacity(10, 50.0, 20.0);

	FInventoryEquipmentItem Flask;
	Flask.ItemDefinitionId = TEXT("FLASK_VOLUMETRIC");
	Flask.ContainerDisplacementVolumeLiters = 0.25;
	Flask.TareMassKg = 0.3;

	FInventoryChemicalLot LiquidLot;
	LiquidLot.ChemicalId = TEXT("SOLVENT_ETHANOL");
	LiquidLot.MassKg = 1.6;
	LiquidLot.VolumeLiters = 2.0;
	Flask.ContainedChemicals.Add(LiquidLot);

	const bool bAdded = Inv->TryAddEquipmentItem(Flask);
	TestTrue(TEXT("Flask with chemical added"), bAdded);

	TestNearlyEqual(TEXT("Component chemical volume is 2.0 L"), Inv->CalculateChemicalVolume(), 2.0, 1e-5);
	TestNearlyEqual(TEXT("Component container displacement volume is 0.25 L"), Inv->CalculateContainerDisplacementVolume(), 0.25, 1e-5);
	TestNearlyEqual(TEXT("Component total occupied volume is 2.25 L"), Inv->CalculateTotalOccupiedVolume(), 2.25, 1e-5);

	return true;
}

/**
 * AC 9: Merging two compatible chemical lots (1 kg/1 L and 2 kg/1 L) conserves total mass (3 kg) and volume (2 L),
 * computing merged density as 1.5 kg/L.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalLotMergeConservationTest, "Labcraft.Inventory.ChemicalDensity.LotMergeConservation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalLotMergeConservationTest::RunTest(const FString& Parameters)
{
	FChemicalLotExtended LotA;
	LotA.ChemicalId = TEXT("SOLVENT_WATER");
	LotA.MassKg = 1.0;
	LotA.VolumeLiters = 1.0;
	LotA.TemperatureK = 293.15;
	LotA.PhaseState = EChemicalPhaseState::Liquid;
	LotA.ContaminationState = EEquipmentContaminationState::Clean;

	FChemicalLotExtended LotB;
	LotB.ChemicalId = TEXT("SOLVENT_WATER");
	LotB.MassKg = 2.0;
	LotB.VolumeLiters = 1.0; // Higher density lot
	LotB.TemperatureK = 293.15;
	LotB.PhaseState = EChemicalPhaseState::Liquid;
	LotB.ContaminationState = EEquipmentContaminationState::Clean;

	FChemicalLotExtended MergedLot;
	const bool bSuccess = FChemicalDensityHelper::MergeChemicalLots(LotA, LotB, MergedLot);

	TestTrue(TEXT("Merge of compatible lots succeeds"), bSuccess);
	TestNearlyEqual(TEXT("Merged mass is conserved at 3.0 kg"), MergedLot.MassKg, 3.0, 1e-5);
	TestNearlyEqual(TEXT("Merged volume is conserved at 2.0 L"), MergedLot.VolumeLiters, 2.0, 1e-5);
	TestNearlyEqual(TEXT("Merged density is 1.5 kg/L"), MergedLot.GetDensity(), 1.5, 1e-5);

	return true;
}

/**
 * AC 10: Merging chemical lots with mismatched phase, contamination tags, or incompatible mixtures is rejected without mutating either source lot.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalLotMergeRejectionTest, "Labcraft.Inventory.ChemicalDensity.LotMergeRejection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalLotMergeRejectionTest::RunTest(const FString& Parameters)
{
	FChemicalLotExtended LotA;
	LotA.ChemicalId = TEXT("CHEM_ACID_HCL");
	LotA.MassKg = 1.0;
	LotA.VolumeLiters = 1.0;
	LotA.PhaseState = EChemicalPhaseState::Liquid;
	LotA.ContaminationState = EEquipmentContaminationState::Clean;

	// Incompatible species
	FChemicalLotExtended LotSpeciesMismatch = LotA;
	LotSpeciesMismatch.ChemicalId = TEXT("CHEM_BASE_NAOH");
	FChemicalLotExtended OutMerged;
	TestFalse(TEXT("Reject merge on chemical ID mismatch"), FChemicalDensityHelper::MergeChemicalLots(LotA, LotSpeciesMismatch, OutMerged));

	// Phase mismatch (Liquid vs Gas)
	FChemicalLotExtended LotPhaseMismatch = LotA;
	LotPhaseMismatch.PhaseState = EChemicalPhaseState::Gas;
	TestFalse(TEXT("Reject merge on phase mismatch"), FChemicalDensityHelper::MergeChemicalLots(LotA, LotPhaseMismatch, OutMerged));

	// Contamination mismatch
	FChemicalLotExtended LotContaminated = LotA;
	LotContaminated.ContaminationState = EEquipmentContaminationState::Contaminated;
	TestFalse(TEXT("Reject merge on contamination mismatch"), FChemicalDensityHelper::MergeChemicalLots(LotA, LotContaminated, OutMerged));

	// Ensure LotA was not mutated
	TestEqual(TEXT("LotA mass unchanged after rejections"), LotA.MassKg, 1.0);
	TestEqual(TEXT("LotA volume unchanged after rejections"), LotA.VolumeLiters, 1.0);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
