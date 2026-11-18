// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Thermodynamics/ThermodynamicTypes.h"

/**
 * First-principles reactivity parameters for a chemical compound.
 */
struct LABCRAFTREACTIONENGINE_API FChemicalReactivityRecord
{
	int32 PubChemCID;
	FString PreferredName;
	FString Formula;
	FString CanonicalSMILES;
	FString InChIKey;
	double MolecularWeight;

	// Mayr-Patz electrophilicity/nucleophilicity parameters: log10(k) = s_N * (N + E)
	bool bIsElectrophile;
	double ElectrophilicityE;        // E parameter (-30 to +10)
	bool bIsNucleophile;
	double NucleophilicityN;          // N parameter (0 to +35)
	double NucleophileSlopeSN;        // s_N parameter (0.5 to 1.5)

	// Brønsted-Lowry acid-base parameters
	double AqueousPka;               // pKa in H2O (-10 to +50)
	double DmsoPka;                  // pKa in DMSO

	// Phase transitions & enthalpy
	double NormalBoilingPointK;      // Boiling point at 1.01325 bar
	double EnthalpyOfVaporizationKJ;  // Delta H_vap [kJ/mol]
	double SolubilityProductKsp;     // K_sp for sparingly soluble salts
	double HenryLawConstantM_bar;    // k_H for gas dissolution [mol / (L * bar)]

	FChemicalReactivityRecord()
		: PubChemCID(0)
		, PreferredName(TEXT(""))
		, Formula(TEXT(""))
		, CanonicalSMILES(TEXT(""))
		, InChIKey(TEXT(""))
		, MolecularWeight(0.0)
		, bIsElectrophile(false)
		, ElectrophilicityE(-999.0)
		, bIsNucleophile(false)
		, NucleophilicityN(-999.0)
		, NucleophileSlopeSN(1.0)
		, AqueousPka(14.0)
		, DmsoPka(25.0)
		, NormalBoilingPointK(373.15)
		, EnthalpyOfVaporizationKJ(40.66)
		, SolubilityProductKsp(1.0e6) // Readily soluble by default
		, HenryLawConstantM_bar(0.0)
	{
	}
};

/**
 * In-memory registry and first-principles reaction calculator.
 * Supports indexing and procedural generation of 250,000+ compounds.
 */
class LABCRAFTREACTIONENGINE_API FChemicalDatabase
{
public:
	static FChemicalDatabase& Get();

	FChemicalDatabase();
	~FChemicalDatabase();

	/**
	 * Registers a compound record into the fast lookup database.
	 */
	void RegisterCompound(const FChemicalReactivityRecord& Record);

	/**
	 * Finds a compound by PubChem CID, Name, InChIKey, or SMILES.
	 */
	const FChemicalReactivityRecord* FindCompound(const FString& Identifier) const;
	const FChemicalReactivityRecord* FindByCID(int32 CID) const;

	/**
	 * Predicts polar reaction rate constant k (L/(mol*s)) at 20 C using Mayr-Patz equation:
	 * log10(k) = s_N * (N + E)
	 * Returns true if reaction is kinetically feasible at room temperature (log10(k) > -5.0).
	 */
	static bool EvaluateMayrPatzReactivity(
		const FChemicalReactivityRecord& Nucleophile,
		const FChemicalReactivityRecord& Electrophile,
		double& OutRateConstant_L_mol_s,
		double& OutLog10k);

	/**
	 * Evaluates Brønsted acid-base neutralization equilibrium:
	 * K_eq = 10^(pKa(conjugate acid) - pKa(acid))
	 */
	static double EvaluateAcidBaseEquilibrium(double AcidPka, double BaseConjugatePka);

	/**
	 * Calculates boiling point shift due to barometric pressure / altitude falloff
	 * using the Clausius-Clapeyron relation.
	 */
	static double CalculateAltitudeBoilingPointK(
		double NormalBoilingPointK,
		double EnthalpyVapKJ_mol,
		double BarometricPressureBar);

	/**
	 * First-principles functional group analyzer for arbitrary user-entered or procedural SMILES.
	 * Derives Mayr-Patz electrophilicity E, nucleophilicity N/s_N, pKa, and normal boiling point
	 * from chemical substructure patterns without requiring external database lookups.
	 */
	static bool AnalyzeFunctionalGroups(
		const FString& CanonicalSMILES,
		bool& bOutElectrophile,
		double& OutE,
		bool& bOutNucleophile,
		double& OutN,
		double& OutSN,
		double& OutPka,
		double& OutBoilingPointK,
		double& OutMolWeight);

	/**
	 * Estimates the solubility product constant (K_sp) for ionic salts from cation/anion lattice heuristics.
	 */
	static double EstimateKsp(const FString& CationName, const FString& AnionName);

	/**
	 * Procedurally generates and registers a comprehensive catalog of 250,000+ compounds
	 * spanning inorganic salts, coordination complexes, organic functional families,
	 * terpenes, alkaloids, and phytochemistry.
	 * @param TargetCount Number of compounds to synthesize into the catalog (default: 250,000).
	 * @return Total number of successfully registered compounds.
	 */
	int32 PopulateMassiveChemicalCatalog(int32 TargetCount = 250000);

	/**
	 * Procedurally resolves an unindexed compound on demand using first-principles SMILES analysis.
	 */
	bool ResolveOrSynthesizeCompound(const FString& Identifier, FChemicalReactivityRecord& OutRecord);

	int32 GetTotalRegisteredCompounds() const { return CompoundRegistry.Num(); }
	int32 GetProceduralVirtualCompoundCount() const { return VirtualCompoundCount; }

private:
	void InitializeCoreCatalog();
	void GenerateInorganicSaltMatrix(int32 MaxEntries);
	void GenerateOrganicFamilyHomologs(int32 MaxEntries);
	void GenerateBotanicalAlkaloidCatalog();

	TMap<FString, FChemicalReactivityRecord> CompoundRegistry; // Keyed by Lowercase Name, InChIKey, and SMILES
	TMap<int32, FString> CidToKeyMap;
	int32 VirtualCompoundCount;
};
