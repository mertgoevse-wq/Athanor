// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Thermodynamics/ThermodynamicTypes.h"

/**
 * High-performance C++ chemical thermodynamics and phase equilibrium solver.
 * Completely decoupled from UObject for headless unit testing and worker thread execution.
 */
class LABCRAFTREACTIONENGINE_API FUNIFACSolver
{
public:
	FUNIFACSolver();
	~FUNIFACSolver();

	/**
	 * Compute standard Gibbs free energy of reaction Delta G_rxn^0 and equilibrium constant K_eq.
	 * Evaluates Delta G^0 = Delta H^0 - T * Delta S^0 and K_eq = exp(-Delta G^0 / (R * T)).
	 */
	static FReactionThermodynamics ComputeGibbsFormationAndEquilibrium(
		const TArray<FThermodynamicSpecies>& Reactants,
		const TArray<int32>& ReactantStoichiometry,
		const TArray<FThermodynamicSpecies>& Products,
		const TArray<int32>& ProductStoichiometry,
		double TemperatureK = 298.15);

	/**
	 * Computes temperature-dependent equilibrium constant K_eq(T) using the integrated Van 't Hoff relation:
	 * ln(K2 / K1) = -(Delta H^0 / R) * (1/T2 - 1/T1)
	 */
	static double ComputeVanTHoffKeq(
		double KeqReference,
		double DeltaH_KJ_mol,
		double ReferenceTemperatureK,
		double TargetTemperatureK);

	/**
	 * Computes mean ionic activity coefficient gamma_pm in aqueous electrolyte solution
	 * using the extended Debye-Hückel (Davies / B-dot) formulation:
	 * log10(gamma_pm) = - (A * |z+ * z-| * sqrt(I)) / (1 + B * a * sqrt(I)) + b * I
	 */
	static double ComputeDebyeHuckelActivity(
		double IonicStrengthMolar,
		int32 CationValence,
		int32 AnionValence,
		double IonSizeAngstrom = 4.0,
		double TemperatureK = 298.15);

	/**
	 * Computes water activity a_w and osmotic coefficient phi for concentrated electrolytes
	 * using the Pitzer virial coefficient model.
	 */
	static void ComputePitzerElectrolyteState(
		const FString& ElectrolyteId,
		double Molality,
		double TemperatureK,
		double& OutWaterActivity,
		double& OutOsmoticCoefficient);

	/**
	 * Evaluates non-ideal liquid activity coefficients gamma_i for multi-component mixtures
	 * using the UNIFAC-Dortmund group contribution model (Combinatorial + Residual).
	 */
	static void ComputeUNIFACActivityCoefficients(
		const TArray<FString>& ComponentIds,
		const TArray<double>& MoleFractionsX,
		double TemperatureK,
		TArray<double>& OutActivityCoefficients);

	/**
	 * Solves isothermal / isobaric vapor-liquid equilibrium flash via Rachford-Rice equation
	 * and modified Raoult's law (y_i * P = x_i * gamma_i * P_i_sat).
	 */
	static FFlashVLEState SolveVaporLiquidFlash(
		const TArray<FThermodynamicSpecies>& Components,
		const TArray<double>& FeedFractionsZ,
		double TemperatureK,
		double PressureBar,
		EActivityModel ActivityModel = EActivityModel::UNIFAC_Dortmund);

	/**
	 * Computes bubble point temperature at given pressure and liquid composition.
	 */
	static double ComputeBubblePointTemperature(
		const TArray<FThermodynamicSpecies>& Components,
		const TArray<double>& LiquidFractionsX,
		double PressureBar,
		TArray<double>& OutVaporFractionsY);

	/**
	 * Identifies binary minimum or maximum boiling azeotropic point (x_azeo, T_azeo).
	 */
	static bool FindBinaryAzeotrope(
		const FThermodynamicSpecies& CompA,
		const FThermodynamicSpecies& CompB,
		double PressureBar,
		double& OutAzeotropeX_A,
		double& OutAzeotropeTempK);

	/**
	 * Computes reaction stoichiometric yield, selectivity ratio, purity %, and enantiomeric excess % ee.
	 */
	static FYieldPurityMetrics ComputeYieldPurityMetrics(
		double MolesReactantConsumed,
		double TheoreticalMaxMolesProduct,
		double ActualMolesMainProduct,
		double ActualMolesSideProduct,
		double MolesMajorEnantiomer = 0.0,
		double MolesMinorEnantiomer = 0.0,
		double SelectivityE = 1.0);

	/**
	 * Deterministically generates analytical chemical spectra (NMR, MS, FTIR)
	 * based on molecular structure and functional group parameters.
	 */
	static FChemicalSpectrumData GenerateDeterministicSpectrum(
		const FString& CompoundId,
		ESpectrumType SpectrumType,
		double FieldFrequencyMHz = 600.0,
		const FString& Solvent = TEXT("CDCl3"));
};
