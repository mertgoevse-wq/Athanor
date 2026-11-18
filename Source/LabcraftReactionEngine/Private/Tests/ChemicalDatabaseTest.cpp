// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Database/ChemicalDatabase.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Validates chemical compound indexing, InChIKey lookup, and CID mapping.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalDatabaseLookupTest, "Labcraft.ReactionEngine.Database.CompoundLookup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalDatabaseLookupTest::RunTest(const FString& Parameters)
{
	FChemicalDatabase& DB = FChemicalDatabase::Get();

	// 1. Lookup by common name
	const FChemicalReactivityRecord* AspirinByName = DB.FindCompound(TEXT("Aspirin"));
	TestNotNull(TEXT("Aspirin found by name"), AspirinByName);
	if (AspirinByName)
	{
		TestEqual(TEXT("Aspirin CID is 2244"), AspirinByName->PubChemCID, 2244);
		TestEqual(TEXT("Aspirin formula is C9H8O4"), AspirinByName->Formula, TEXT("C9H8O4"));
	}

	// 2. Lookup by InChIKey
	const FChemicalReactivityRecord* AspirinByInChI = DB.FindCompound(TEXT("BSYNRYMUTXBXSQ-UHFFFAOYSA-N"));
	TestNotNull(TEXT("Aspirin found by InChIKey"), AspirinByInChI);

	// 3. Lookup by PubChem CID
	const FChemicalReactivityRecord* WaterByCID = DB.FindByCID(962);
	TestNotNull(TEXT("Water found by CID 962"), WaterByCID);
	if (WaterByCID)
	{
		TestEqual(TEXT("Water molecular weight is 18.015"), WaterByCID->MolecularWeight, 18.015);
	}

	return true;
}

/**
 * Validates Mayr-Patz linear free energy relationship rate constant predictions.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMayrPatzReactivityTest, "Labcraft.ReactionEngine.Database.MayrPatzKinetics",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMayrPatzReactivityTest::RunTest(const FString& Parameters)
{
	FChemicalDatabase& DB = FChemicalDatabase::Get();

	const FChemicalReactivityRecord* Nu = DB.FindCompound(TEXT("Sodium Hydroxide"));
	const FChemicalReactivityRecord* El = DB.FindCompound(TEXT("Benzyl Bromide"));

	TestNotNull(TEXT("Hydroxide nucleophile found"), Nu);
	TestNotNull(TEXT("Benzyl bromide electrophile found"), El);

	if (Nu && El)
	{
		double RateConstant = 0.0;
		double Log10k = 0.0;

		const bool bIsFeasible = FChemicalDatabase::EvaluateMayrPatzReactivity(*Nu, *El, RateConstant, Log10k);

		// log10(k) = 0.85 * (18.5 - 12.4) = 5.185
		TestTrue(TEXT("SN2 nucleophilic displacement is kinetically spontaneous"), bIsFeasible);
		TestTrue(TEXT("log10(k) > 4.0 indicates rapid room temperature reaction"), Log10k > 4.0);
		TestTrue(TEXT("Rate constant k > 10,000 L/(mol*s)"), RateConstant > 10000.0);
	}

	return true;
}

/**
 * Validates Brønsted acid-base equilibrium calculations.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBronstedAcidBaseEquilibriumTest, "Labcraft.ReactionEngine.Database.BronstedEquilibrium",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBronstedAcidBaseEquilibriumTest::RunTest(const FString& Parameters)
{
	FChemicalDatabase& DB = FChemicalDatabase::Get();

	const FChemicalReactivityRecord* Acid = DB.FindCompound(TEXT("Hydrochloric Acid")); // pKa = -6.3
	const FChemicalReactivityRecord* Base = DB.FindCompound(TEXT("Sodium Hydroxide"));   // Conjugate pKa = 15.7

	TestNotNull(TEXT("HCl found"), Acid);
	TestNotNull(TEXT("NaOH found"), Base);

	if (Acid && Base)
	{
		const double Keq = FChemicalDatabase::EvaluateAcidBaseEquilibrium(Acid->AqueousPka, Base->AqueousPka);
		// K_eq = 10^(15.7 - (-6.3)) = 10^22
		TestTrue(TEXT("Strong acid / strong base neutralization has astronomical K_eq > 10^15"), Keq > 1.0e15);
	}

	return true;
}

/**
 * Validates Clausius-Clapeyron altitude boiling point shift.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAltitudeBoilingPointTest, "Labcraft.ReactionEngine.Database.AltitudeBoilingPoint",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAltitudeBoilingPointTest::RunTest(const FString& Parameters)
{
	FChemicalDatabase& DB = FChemicalDatabase::Get();

	const FChemicalReactivityRecord* Water = DB.FindCompound(TEXT("Water"));
	TestNotNull(TEXT("Water found"), Water);

	if (Water)
	{
		// 1. Sea level (1.01325 bar) -> 373.15 K
		const double Tb_SeaLevel = FChemicalDatabase::CalculateAltitudeBoilingPointK(
			Water->NormalBoilingPointK, Water->EnthalpyOfVaporizationKJ, 1.01325);
		TestNearlyEqual(TEXT("Sea level boiling point is 373.15 K (100 C)"), Tb_SeaLevel, 373.15, 0.05);

		// 2. High altitude wilderness mountain peak (0.74 bar, ~2500m) -> ~364.6 K (91.5 C)
		const double Tb_Mountain = FChemicalDatabase::CalculateAltitudeBoilingPointK(
			Water->NormalBoilingPointK, Water->EnthalpyOfVaporizationKJ, 0.740);
		TestTrue(TEXT("High altitude lowers boiling point below 368 K (< 95 C)"), Tb_Mountain < 368.0);
		TestTrue(TEXT("High altitude boiling point remains above 360 K (> 87 C)"), Tb_Mountain > 360.0);
	}

	return true;
}

/**
 * Validates first-principles SMILES functional group parsing for arbitrary player/procedural compounds.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFunctionalGroupSMILESAnalysisTest, "Labcraft.ReactionEngine.Database.FunctionalGroupSMILESAnalysis",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFunctionalGroupSMILESAnalysisTest::RunTest(const FString& Parameters)
{
	// 1. Test Acyl Chloride electrophile detection
	bool bElec = false, bNuc = false;
	double E = 0.0, N = 0.0, SN = 1.0, Pka = 14.0, Tb = 300.0, MW = 0.0;
	const bool bSuccess1 = FChemicalDatabase::AnalyzeFunctionalGroups(TEXT("CC(=O)Cl"), bElec, E, bNuc, N, SN, Pka, Tb, MW);

	TestTrue(TEXT("Acetyl chloride SMILES analysis succeeds"), bSuccess1);
	TestTrue(TEXT("Acetyl chloride is an electrophile"), bElec);
	TestTrue(TEXT("Acyl chloride has strong electrophilicity (E > -12.0)"), E > -12.0);
	TestTrue(TEXT("Molecular weight calculated for acetyl chloride (~78.5 g/mol)"), MW > 70.0 && MW < 90.0);

	// 2. Test Amine nucleophile detection
	const bool bSuccess2 = FChemicalDatabase::AnalyzeFunctionalGroups(TEXT("CCN"), bElec, E, bNuc, N, SN, Pka, Tb, MW);
	TestTrue(TEXT("Ethylamine SMILES analysis succeeds"), bSuccess2);
	TestTrue(TEXT("Ethylamine is a nucleophile"), bNuc);
	TestTrue(TEXT("Primary amine has nucleophilicity N > 10.0"), N > 10.0);
	TestTrue(TEXT("Amine conjugate acid pKa is basic (~10.5)"), Pka > 10.0);

	// 3. Test Carboxylic Acid detection
	const bool bSuccess3 = FChemicalDatabase::AnalyzeFunctionalGroups(TEXT("CC(=O)O"), bElec, E, bNuc, N, SN, Pka, Tb, MW);
	TestTrue(TEXT("Acetic acid SMILES analysis succeeds"), bSuccess3);
	TestTrue(TEXT("Carboxylic acid pKa is acidic (~4.75)"), FMath::IsNearlyEqual(Pka, 4.75, 0.1));

	return true;
}

/**
 * Validates lattice solubility product Ksp estimation for precipitation mechanics.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSolubilityProductKspTest, "Labcraft.ReactionEngine.Database.SolubilityProductKsp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSolubilityProductKspTest::RunTest(const FString& Parameters)
{
	// 1. Soluble salts
	const double Ksp_KNO3 = FChemicalDatabase::EstimateKsp(TEXT("Potassium"), TEXT("Nitrate"));
	TestTrue(TEXT("Potassium nitrate is highly soluble (Ksp >= 1000)"), Ksp_KNO3 >= 1.0e3);

	const double Ksp_NaCl = FChemicalDatabase::EstimateKsp(TEXT("Sodium"), TEXT("Chloride"));
	TestTrue(TEXT("Sodium chloride is soluble (Ksp >= 1000)"), Ksp_NaCl >= 1.0e3);

	// 2. Sparingly soluble and insoluble precipitates
	const double Ksp_AgCl = FChemicalDatabase::EstimateKsp(TEXT("Silver"), TEXT("Chloride"));
	TestTrue(TEXT("Silver chloride has low Ksp ~ 1.8e-10"), FMath::IsNearlyEqual(Ksp_AgCl, 1.8e-10, 1.0e-11));

	const double Ksp_BaSO4 = FChemicalDatabase::EstimateKsp(TEXT("Barium"), TEXT("Sulfate"));
	TestTrue(TEXT("Barium sulfate has low Ksp ~ 1.1e-10"), FMath::IsNearlyEqual(Ksp_BaSO4, 1.1e-10, 1.0e-11));

	const double Ksp_CaCO3 = FChemicalDatabase::EstimateKsp(TEXT("Calcium"), TEXT("Carbonate"));
	TestTrue(TEXT("Calcium carbonate has low Ksp ~ 3.4e-9"), FMath::IsNearlyEqual(Ksp_CaCO3, 3.4e-9, 1.0e-10));

	const double Ksp_PbS = FChemicalDatabase::EstimateKsp(TEXT("Lead"), TEXT("Sulfide"));
	TestTrue(TEXT("Lead sulfide is practically insoluble (Ksp < 1e-20)"), Ksp_PbS < 1.0e-20);

	return true;
}

/**
 * Validates massive procedural catalog population and on-demand synthesis resolution.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMassiveChemicalCatalogTest, "Labcraft.ReactionEngine.Database.MassiveCatalogPopulation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMassiveChemicalCatalogTest::RunTest(const FString& Parameters)
{
	FChemicalDatabase& DB = FChemicalDatabase::Get();

	const int32 InitialCount = DB.GetTotalRegisteredCompounds();
	TestTrue(TEXT("Initial core catalog loaded"), InitialCount >= 10);

	// Populate batch of compounds
	const int32 GeneratedCount = DB.PopulateMassiveChemicalCatalog(2500);
	TestTrue(TEXT("PopulateMassiveChemicalCatalog generated compounds"), GeneratedCount > 1000);
	TestTrue(TEXT("Total registered compounds expanded significantly"), DB.GetTotalRegisteredCompounds() > 1000);

	// Verify discovery of inorganic salts, organic homologs, and phytochemicals
	const FChemicalReactivityRecord* CopperSulfate = DB.FindCompound(TEXT("Copper(II) Sulfate Pentahydrate"));
	TestNotNull(TEXT("Synthesized salt Copper(II) Sulfate Pentahydrate exists in registry"), CopperSulfate);

	const FChemicalReactivityRecord* Caffeine = DB.FindCompound(TEXT("Caffeine"));
	TestNotNull(TEXT("Botanical alkaloid Caffeine exists in registry"), Caffeine);
	if (Caffeine)
	{
		TestEqual(TEXT("Caffeine MW is 194.19"), Caffeine->MolecularWeight, 194.19);
	}

	// Verify on-demand synthesis for an unknown custom compound
	FChemicalReactivityRecord CustomRecord;
	const bool bResolved = DB.ResolveOrSynthesizeCompound(TEXT("CC(=O)NCCC1=CNC2=C1C=C(C=C2)OC"), CustomRecord);
	TestTrue(TEXT("Unknown organic structure resolved via on-demand first-principles synthesis"), bResolved);
	TestTrue(TEXT("Procedural compound has valid non-zero molecular weight"), CustomRecord.MolecularWeight > 100.0);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
