// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * Thermodynamic activity coefficient models.
 */
enum class EActivityModel : uint8
{
	Ideal = 0,
	DebyeHuckel = 1,
	ExtendedDebyeHuckel = 2,
	PitzerElectrolyte = 3,
	UNIFAC_Dortmund = 4,
	NRTL = 5,
	UNIQUAC = 6
};

/**
 * Analytical chemical spectroscopy modalities.
 */
enum class ESpectrumType : uint8
{
	H1_NMR = 0,
	C13_NMR = 1,
	EI_MS = 2,
	ESI_MS = 3,
	FTIR = 4,
	UV_Vis = 5,
	Raman = 6
};

/**
 * Physical phase state.
 */
enum class EPhaseState : uint8
{
	Solid = 0,
	Liquid = 1,
	Vapor = 2,
	Supercritical = 3
};

/**
 * Pure C++ thermodynamic state of a chemical species at standard conditions (T0 = 298.15 K, P0 = 1.0 bar).
 */
struct FThermodynamicSpecies
{
	FString SpeciesId;
	FString Formula;
	double MolecularWeight;            // g / mol
	double EnthalpyOfFormation298;      // Delta H_f^0 [kJ / mol]
	double StandardEntropy298;          // S^0 [J / (mol * K)]
	double GibbsFreeEnergy298;          // Delta G_f^0 [kJ / mol]
	double HeatCapacityCp;              // C_p [J / (mol * K)]

	// Antoine vapor pressure equation parameters: log10(P_sat [bar]) = A - B / (T[K] + C)
	double AntoineA;
	double AntoineB;
	double AntoineC;
	double TminK;
	double TmaxK;

	FThermodynamicSpecies()
		: SpeciesId(TEXT(""))
		, Formula(TEXT(""))
		, MolecularWeight(0.0)
		, EnthalpyOfFormation298(0.0)
		, StandardEntropy298(0.0)
		, GibbsFreeEnergy298(0.0)
		, HeatCapacityCp(75.3)
		, AntoineA(0.0)
		, AntoineB(0.0)
		, AntoineC(0.0)
		, TminK(200.0)
		, TmaxK(500.0)
	{
	}

	FThermodynamicSpecies(
		const FString& InId,
		const FString& InFormula,
		double InMW,
		double InHf,
		double InS,
		double InGf,
		double InCp,
		double InAntA = 0.0,
		double InAntB = 0.0,
		double InAntC = 0.0)
		: SpeciesId(InId)
		, Formula(InFormula)
		, MolecularWeight(InMW)
		, EnthalpyOfFormation298(InHf)
		, StandardEntropy298(InS)
		, GibbsFreeEnergy298(InGf)
		, HeatCapacityCp(InCp)
		, AntoineA(InAntA)
		, AntoineB(InAntB)
		, AntoineC(InAntC)
		, TminK(200.0)
		, TmaxK(500.0)
	{
	}

	/**
	 * Computes saturation vapor pressure in bar at temperature T (Kelvin).
	 */
	double CalculateVaporPressureBar(double TemperatureK) const
	{
		if (TemperatureK <= 0.0 || AntoineA <= 0.0 || AntoineB <= 0.0)
		{
			return 1.0e-6;
		}

		const double Log10P = AntoineA - (AntoineB / (TemperatureK + AntoineC));
		return FMath::Pow(10.0, Log10P);
	}
};

/**
 * Reaction enthalpy, entropy, Gibbs energy and equilibrium constant.
 */
struct FReactionThermodynamics
{
	double DeltaEnthalpyKJ_mol;        // Delta H_rxn^0 [kJ / mol]
	double DeltaEntropyJ_molK;          // Delta S_rxn^0 [J / (mol * K)]
	double DeltaGibbsKJ_mol;            // Delta G_rxn^0 [kJ / mol]
	double EquilibriumConstantKeq;      // K_eq at specified temperature
	double TemperatureK;

	FReactionThermodynamics()
		: DeltaEnthalpyKJ_mol(0.0)
		, DeltaEntropyJ_molK(0.0)
		, DeltaGibbsKJ_mol(0.0)
		, EquilibriumConstantKeq(1.0)
		, TemperatureK(298.15)
	{
	}
};

/**
 * Flash calculation vapor-liquid equilibrium (VLE) result.
 */
struct FFlashVLEState
{
	double TemperatureK;
	double PressureBar;
	double VaporFractionPsi;            // Molar vapor fraction psi = V / F (0.0 = bubble point, 1.0 = dew point)
	TMap<FString, double> LiquidFractionsX;
	TMap<FString, double> VaporFractionsY;
	TMap<FString, double> ActivityCoefficientsGamma;
	TMap<FString, double> EquilibriumRatiosK;
	bool bIsAzeotrope;
	bool bConverged;
	int32 IterationsTaken;

	FFlashVLEState()
		: TemperatureK(298.15)
		, PressureBar(1.01325)
		, VaporFractionPsi(0.0)
		, bIsAzeotrope(false)
		, bConverged(true)
		, IterationsTaken(0)
	{
	}
};

/**
 * Yield, selectivity, purity and stereochemical enantiomeric excess metrics.
 */
struct FYieldPurityMetrics
{
	double StoichiometricYieldPercent;  // % of theoretical maximum
	double SelectivityRatio;            // Main product moles / side product moles
	double ChemicalPurityPercent;        // Main product mass / total mass isolated
	double EnantiomericExcessPercent;    // % ee = |R - S| / (R + S) * 100%
	double EnantiomericSelectivityE;    // E = ln(1 - c(1+ee)) / ln(1 - c(1-ee))

	FYieldPurityMetrics()
		: StoichiometricYieldPercent(0.0)
		, SelectivityRatio(1.0)
		, ChemicalPurityPercent(100.0)
		, EnantiomericExcessPercent(0.0)
		, EnantiomericSelectivityE(1.0)
	{
	}
};

/**
 * Single spectral peak or absorption band.
 */
struct FSpectralPeak
{
	double Position;                    // Chemical shift (ppm), m/z, wavenumber (cm^-1), or wavelength (nm)
	double Intensity;                   // Normalized height or % transmittance (0 - 100)
	FString Multiplicity;               // s, d, t, q, m, br s
	double IntegrationH;                // Proton integration (e.g. 1H, 3H)
	FString FunctionalGroupAssignment;  // e.g. "C=O ester", "aromatic C-H", "CH3 acetyl"

	FSpectralPeak()
		: Position(0.0)
		, Intensity(100.0)
		, Multiplicity(TEXT("s"))
		, IntegrationH(1.0)
		, FunctionalGroupAssignment(TEXT(""))
	{
	}

	FSpectralPeak(double InPos, double InInt, const FString& InMult, double InH, const FString& InAssign)
		: Position(InPos)
		, Intensity(InInt)
		, Multiplicity(InMult)
		, IntegrationH(InH)
		, FunctionalGroupAssignment(InAssign)
	{
	}
};

/**
 * Complete structured analytical chemical spectrum data container.
 */
struct FChemicalSpectrumData
{
	ESpectrumType SpectrumType;
	FString CompoundName;
	FString Solvent;
	double FrequencyMHz;                // For NMR (e.g. 600 MHz)
	TArray<FSpectralPeak> Peaks;
	double MinRange;
	double MaxRange;

	FChemicalSpectrumData()
		: SpectrumType(ESpectrumType::H1_NMR)
		, CompoundName(TEXT(""))
		, Solvent(TEXT("CDCl3"))
		, FrequencyMHz(600.0)
		, MinRange(0.0)
		, MaxRange(14.0)
	{
	}
};
