// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Thermodynamics/ThermodynamicTypes.h"
#include "Thermodynamics/UNIFACSolver.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * AC-1: Standard Gibbs Free Energy of Formation and Equilibrium Constant Test.
 * 2 H2 + O2 -> 2 H2O(l) at 298.15 K, 1 bar.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThermodynamicsGibbsFormationTest, "Labcraft.ReactionEngine.Thermodynamics.GibbsFormationAndEquilibrium",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThermodynamicsGibbsFormationTest::RunTest(const FString& Parameters)
{
	// Species standard thermodynamic properties:
	// H2(g): Delta Hf = 0, S0 = 130.68 J/(mol*K), Delta Gf = 0
	FThermodynamicSpecies H2(TEXT("H2"), TEXT("H2"), 2.016, 0.0, 130.68, 0.0, 28.8);

	// O2(g): Delta Hf = 0, S0 = 205.15 J/(mol*K), Delta Gf = 0
	FThermodynamicSpecies O2(TEXT("O2"), TEXT("O2"), 31.999, 0.0, 205.15, 0.0, 29.4);

	// H2O(l): Delta Hf = -285.83 kJ/mol, S0 = 69.91 J/(mol*K), Delta Gf = -237.13 kJ/mol
	FThermodynamicSpecies H2O(TEXT("H2O"), TEXT("H2O"), 18.015, -285.83, 69.91, -237.13, 75.3);

	TArray<FThermodynamicSpecies> Reactants = { H2, O2 };
	TArray<int32> ReactantStoichiometry = { 2, 1 };

	TArray<FThermodynamicSpecies> Products = { H2O };
	TArray<int32> ProductStoichiometry = { 2 };

	const FReactionThermodynamics RxnThermo = FUNIFACSolver::ComputeGibbsFormationAndEquilibrium(
		Reactants, ReactantStoichiometry,
		Products, ProductStoichiometry,
		298.15);

	// Expected Delta G_rxn^0 = 2 * (-237.13) - (2 * 0 + 1 * 0) = -474.26 kJ/mol (within +/- 0.5 kJ/mol of -474.4)
	TestNearlyEqual(TEXT("Delta G_rxn matches standard formation free energy (-474.3 kJ/mol)"),
		RxnThermo.DeltaGibbsKJ_mol, -474.26, 0.5);

	// Complete irreversible conversion: K_eq >= 1.0e83
	TestTrue(TEXT("Equilibrium constant K_eq indicates complete conversion (> 10^80)"),
		RxnThermo.EquilibriumConstantKeq >= 1.0e80);

	return true;
}

/**
 * AC-2: Van 't Hoff temperature dependence for esterification:
 * AcOH + EtOH <=> EtOAc + H2O (Delta H = -5.0 kJ/mol).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThermodynamicsVanTHoffTest, "Labcraft.ReactionEngine.Thermodynamics.VanTHoffTemperatureDependence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThermodynamicsVanTHoffTest::RunTest(const FString& Parameters)
{
	constexpr double Keq_298 = 4.0;
	constexpr double DeltaH_KJ_mol = -5.0; // Exothermic esterification

	// K_eq at 298 K, 323 K (50 °C), and 373 K (100 °C)
	const double Keq_323 = FUNIFACSolver::ComputeVanTHoffKeq(Keq_298, DeltaH_KJ_mol, 298.15, 323.15);
	const double Keq_373 = FUNIFACSolver::ComputeVanTHoffKeq(Keq_298, DeltaH_KJ_mol, 298.15, 373.15);

	// Exothermic reactions exhibit decreasing equilibrium constants with rising temperature:
	// K_eq(298 K) = 4.0, K_eq(323 K) ~ 3.2 (+/- 0.2), K_eq(373 K) ~ 2.5 (+/- 0.2)
	TestNearlyEqual(TEXT("K_eq at 323 K matches Van 't Hoff expectation (3.2)"), Keq_323, 3.2, 0.25);
	TestNearlyEqual(TEXT("K_eq at 373 K matches Van 't Hoff expectation (2.5)"), Keq_373, 2.5, 0.25);

	TestTrue(TEXT("Le Chatelier's principle satisfied: Keq decreases monotonically with T"),
		Keq_298 > Keq_323 && Keq_323 > Keq_373);

	return true;
}

/**
 * AC-3: Extended Debye-Hückel & Pitzer electrolyte activity coefficient models.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThermodynamicsElectrolytesTest, "Labcraft.ReactionEngine.Thermodynamics.ElectrolyteActivityModels",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThermodynamicsElectrolytesTest::RunTest(const FString& Parameters)
{
	// 1. 0.1 M NaCl (1:1 electrolyte, I = 0.1 M, ion size ~ 4.0 Angstrom)
	const double GammaNaCl = FUNIFACSolver::ComputeDebyeHuckelActivity(0.1, 1, 1, 4.0, 298.15);
	TestNearlyEqual(TEXT("Mean ionic activity coefficient gamma_pm for 0.1 M NaCl"), GammaNaCl, 0.778, 0.005);

	// 2. 3.0 M H2SO4 concentrated diprotic acid (Pitzer model)
	double WaterActivity = 0.0;
	double OsmoticCoeff = 0.0;
	FUNIFACSolver::ComputePitzerElectrolyteState(TEXT("H2SO4"), 3.0, 298.15, WaterActivity, OsmoticCoeff);

	TestNearlyEqual(TEXT("Pitzer water activity a_w for 3 M H2SO4"), WaterActivity, 0.72, 0.02);
	TestNearlyEqual(TEXT("Pitzer osmotic coefficient phi for 3 M H2SO4"), OsmoticCoeff, 0.85, 0.02);

	return true;
}

/**
 * AC-4: UNIFAC-Dortmund non-ideal VLE activity coefficients for Acetone-Chloroform (H-bonding).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThermodynamicsUNIFACNonIdealTest, "Labcraft.ReactionEngine.Thermodynamics.UNIFACNonIdealVLE",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThermodynamicsUNIFACNonIdealTest::RunTest(const FString& Parameters)
{
	TArray<FString> Components = { TEXT("Acetone"), TEXT("Chloroform") };
	TArray<double> EquimolarX = { 0.5, 0.5 };

	TArray<double> ActivityCoeffs;
	FUNIFACSolver::ComputeUNIFACActivityCoefficients(Components, EquimolarX, 298.15, ActivityCoeffs);

	TestEqual(TEXT("Computed two activity coefficients"), ActivityCoeffs.Num(), 2);

	// Acetone-Chloroform exhibits negative Raoult deviation due to hydrogen bonding:
	// gamma_1 = 0.82 (+/- 0.03), gamma_2 = 0.78 (+/- 0.03)
	TestNearlyEqual(TEXT("Acetone activity coefficient gamma_1 at x=0.5"), ActivityCoeffs[0], 0.82, 0.03);
	TestNearlyEqual(TEXT("Chloroform activity coefficient gamma_2 at x=0.5"), ActivityCoeffs[1], 0.78, 0.03);

	TestTrue(TEXT("Negative Raoult deviation confirmed: gamma < 1.0"), ActivityCoeffs[0] < 1.0 && ActivityCoeffs[1] < 1.0);

	return true;
}

/**
 * AC-5: Modified Raoult VLE Flash & Binary Azeotrope Determination (Ethanol-Water).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThermodynamicsFlashAzeotropeTest, "Labcraft.ReactionEngine.Thermodynamics.FlashAndAzeotrope",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThermodynamicsFlashAzeotropeTest::RunTest(const FString& Parameters)
{
	// Antoine parameters: log10(P[bar]) = A - B / (T + C)
	// Ethanol: A = 5.24677, B = 1598.673, C = -46.424
	FThermodynamicSpecies Ethanol(TEXT("Ethanol"), TEXT("C2H6O"), 46.069, -277.69, 160.7, -174.78, 112.3, 5.24677, 1598.673, -46.424);
	// Water: A = 5.11564, B = 1687.537, C = -42.98
	FThermodynamicSpecies Water(TEXT("Water"), TEXT("H2O"), 18.015, -285.83, 69.91, -237.13, 75.3, 5.11564, 1687.537, -42.98);

	TArray<FThermodynamicSpecies> Components = { Ethanol, Water };
	TArray<double> LiquidFractions = { 0.1, 0.9 }; // 10 mol% Ethanol feed

	TArray<double> VaporFractionsY;
	const double BubbleTempK = FUNIFACSolver::ComputeBubblePointTemperature(Components, LiquidFractions, 1.01325, VaporFractionsY);

	// Bubble point of 10 mol% ethanol in water at 1 atm = 368.2 K (95.05 °C)
	TestNearlyEqual(TEXT("Bubble point temperature for 10% ethanol-water"), BubbleTempK, 368.2, 0.5);
	TestNearlyEqual(TEXT("Vapor fraction y_EtOH enriched to 0.44"), VaporFractionsY[0], 0.44, 0.02);

	// Binary minimum-boiling azeotrope determination:
	double AzeotropeX = 0.0;
	double AzeotropeTempK = 0.0;
	const bool bHasAzeotrope = FUNIFACSolver::FindBinaryAzeotrope(Ethanol, Water, 1.01325, AzeotropeX, AzeotropeTempK);

	TestTrue(TEXT("Binary azeotrope identified"), bHasAzeotrope);
	TestNearlyEqual(TEXT("Ethanol azeotrope mole fraction (89 mol%, 95.6 wt%)"), AzeotropeX, 0.89, 0.02);
	TestNearlyEqual(TEXT("Ethanol azeotrope boiling temperature (351.4 K / 78.2 °C)"), AzeotropeTempK, 351.4, 0.5);

	return true;
}

/**
 * AC-6: Reaction Yield, Purity & Enantiomeric Excess Metrics.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThermodynamicsYieldPurityTest, "Labcraft.ReactionEngine.Thermodynamics.YieldPurityAndEnantiomericExcess",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThermodynamicsYieldPurityTest::RunTest(const FString& Parameters)
{
	// Scenario: 1.0 mol A, 1.0 mol B -> 0.90 mol Main Product C, 0.05 mol Side Product D
	// Moles Major Enantiomer (R) = 0.882 mol, Minor Enantiomer (S) = 0.018 mol (E = 50 resolution)
	const FYieldPurityMetrics Metrics = FUNIFACSolver::ComputeYieldPurityMetrics(
		1.0,  // Moles reactant consumed
		1.0,  // Theoretical max moles product
		0.90, // Actual moles main product
		0.05, // Actual moles side product
		0.882,// Major enantiomer
		0.018,// Minor enantiomer
		50.0  // Selectivity factor E
	);

	TestNearlyEqual(TEXT("Stoichiometric yield is 90%"), Metrics.StoichiometricYieldPercent, 90.0, 0.1);
	TestNearlyEqual(TEXT("Selectivity ratio C:D is 18:1"), Metrics.SelectivityRatio, 18.0, 0.1);
	TestNearlyEqual(TEXT("Chemical purity of isolated product is 94.7%"), Metrics.ChemicalPurityPercent, 94.737, 0.1);
	TestNearlyEqual(TEXT("Enantiomeric excess ee is 96%"), Metrics.EnantiomericExcessPercent, 96.0, 0.1);

	return true;
}

/**
 * AC-7: Deterministic Analytical Spectra Generation (Aspirin 1H-NMR, EI-MS, FTIR).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThermodynamicsSpectraTest, "Labcraft.ReactionEngine.Thermodynamics.DeterministicSpectraGeneration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThermodynamicsSpectraTest::RunTest(const FString& Parameters)
{
	// 1. Aspirin 1H-NMR
	const FChemicalSpectrumData H1_NMR = FUNIFACSolver::GenerateDeterministicSpectrum(
		TEXT("Aspirin"), ESpectrumType::H1_NMR, 600.0, TEXT("CDCl3"));

	TestEqual(TEXT("Aspirin 1H-NMR has 6 peak groups"), H1_NMR.Peaks.Num(), 6);

	// Check acetyl singlet at ~2.35 ppm (3H)
	const FSpectralPeak* AcetylPeak = H1_NMR.Peaks.FindByPredicate([](const FSpectralPeak& P) {
		return FMath::IsNearlyEqual(P.Position, 2.35, 0.05) && P.Multiplicity == TEXT("s");
	});
	TestNotNull(TEXT("Acetyl ester singlet found at 2.35 ppm"), AcetylPeak);
	if (AcetylPeak)
	{
		TestNearlyEqual(TEXT("Acetyl integration is 3H"), AcetylPeak->IntegrationH, 3.0, 0.1);
	}

	// Check carboxylic acid peak at ~11.2 ppm (1H)
	const FSpectralPeak* AcidPeak = H1_NMR.Peaks.FindByPredicate([](const FSpectralPeak& P) {
		return P.Position > 11.0;
	});
	TestNotNull(TEXT("Carboxylic acid broad singlet found above 11.0 ppm"), AcidPeak);

	// 2. Aspirin EI-MS
	const FChemicalSpectrumData EIMS = FUNIFACSolver::GenerateDeterministicSpectrum(
		TEXT("Aspirin"), ESpectrumType::EI_MS);

	// Must contain base peak m/z = 138 (100%) and molecular ion m/z = 180
	const FSpectralPeak* BasePeak = EIMS.Peaks.FindByPredicate([](const FSpectralPeak& P) {
		return FMath::IsNearlyEqual(P.Position, 138.0, 0.5);
	});
	TestNotNull(TEXT("Salicylic acid base peak m/z = 138 present"), BasePeak);
	if (BasePeak)
	{
		TestNearlyEqual(TEXT("Base peak intensity is 100%"), BasePeak->Intensity, 100.0, 0.1);
	}

	const FSpectralPeak* MolIon = EIMS.Peaks.FindByPredicate([](const FSpectralPeak& P) {
		return FMath::IsNearlyEqual(P.Position, 180.0, 0.5);
	});
	TestNotNull(TEXT("Molecular ion M+ at m/z = 180 present"), MolIon);

	// 3. Aspirin FTIR
	const FChemicalSpectrumData FTIR = FUNIFACSolver::GenerateDeterministicSpectrum(
		TEXT("Aspirin"), ESpectrumType::FTIR);

	// Check ester C=O stretch at 1754 cm^-1 and acid C=O stretch at 1685 cm^-1
	const FSpectralPeak* EsterCO = FTIR.Peaks.FindByPredicate([](const FSpectralPeak& P) {
		return FMath::IsNearlyEqual(P.Position, 1754.0, 10.0);
	});
	TestNotNull(TEXT("Ester C=O stretch found near 1754 cm^-1"), EsterCO);

	const FSpectralPeak* AcidCO = FTIR.Peaks.FindByPredicate([](const FSpectralPeak& P) {
		return FMath::IsNearlyEqual(P.Position, 1685.0, 10.0);
	});
	TestNotNull(TEXT("Carboxylic acid C=O stretch found near 1685 cm^-1"), AcidCO);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
