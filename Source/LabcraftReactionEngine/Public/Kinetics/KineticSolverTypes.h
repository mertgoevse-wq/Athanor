// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * Enumeration of available numerical integration methods in Labcraft.
 */
enum class EKineticSolverMethod : uint8
{
	ArrheniusAnalytic = 0,   // Closed-form exponential decay/growth for single uncoupled reactions
	CVODE_BDF = 1,           // Stiff implicit Backward Differentiation Formula for dense coupled networks
	LSODA_Auto = 2,          // Automatic stiffness detection switching between Adams-Moulton and BDF
	GillespieSSA = 3,        // Exact discrete stochastic simulation algorithm for low molecule counts
	MarcusAnalytic = 4,      // Non-adiabatic electron transfer rate integration
	MichaelisMenten = 5      // Quasi-steady-state enzyme kinetics with inhibition
};

/**
 * Enzyme inhibition mechanisms.
 */
enum class EEnzymeInhibitionType : uint8
{
	None = 0,
	Competitive = 1,
	Uncompetitive = 2,
	NonCompetitive = 3
};

/**
 * Pure C++ physical state of a single participating chemical species.
 */
struct FKineticSpecies
{
	FString SpeciesId;
	double Concentration;     // Molar concentration [mol / L] (M)
	int64 MoleculeCount;       // Discrete molecule count for stochastic Gillespie solver
	double MolecularWeight;    // g / mol
	double Charge;             // Formal electrical charge (e.g. +1.0, -2.0)
	double EnthalpyOfFormation;// kJ / mol
	double Entropy;            // J / (mol * K)

	FKineticSpecies()
		: SpeciesId(TEXT(""))
		, Concentration(0.0)
		, MoleculeCount(0)
		, MolecularWeight(0.0)
		, Charge(0.0)
		, EnthalpyOfFormation(0.0)
		, Entropy(0.0)
	{
	}

	FKineticSpecies(const FString& InId, double InConc, int64 InCount = 0)
		: SpeciesId(InId)
		, Concentration(InConc)
		, MoleculeCount(InCount)
		, MolecularWeight(0.0)
		, Charge(0.0)
		, EnthalpyOfFormation(0.0)
		, Entropy(0.0)
	{
	}
};

/**
 * Standard Arrhenius kinetic rate parameters.
 * k(T) = A * (T / T_ref)^n * exp(-E_a / (R * T))
 */
struct FArrheniusParameters
{
	double PreExponentialA;    // Frequency factor A [s^-1 or M^(1-n) s^-1]
	double ActivationEnergyEa; // Activation energy E_a [J / mol]
	double TemperatureExpN;    // Modified Arrhenius temperature exponent n (default 0.0)
	double ReferenceTempT0;    // Reference temperature T_ref [K] (default 298.15 K)

	FArrheniusParameters()
		: PreExponentialA(1.0e13)
		, ActivationEnergyEa(75000.0)
		, TemperatureExpN(0.0)
		, ReferenceTempT0(298.15)
	{
	}

	FArrheniusParameters(double InA, double InEa, double InN = 0.0, double InT0 = 298.15)
		: PreExponentialA(InA)
		, ActivationEnergyEa(InEa)
		, TemperatureExpN(InN)
		, ReferenceTempT0(InT0)
	{
	}

	double CalculateRateConstant(double TemperatureK) const
	{
		constexpr double R = 8.31446261815324; // Universal gas constant J/(mol*K)
		if (TemperatureK <= 0.0)
		{
			return 0.0;
		}

		double TempFactor = 1.0;
		if (FMath::Abs(TemperatureExpN) > 1.0e-9 && ReferenceTempT0 > 0.0)
		{
			TempFactor = FMath::Pow(TemperatureK / ReferenceTempT0, TemperatureExpN);
		}

		const double ExpArg = -ActivationEnergyEa / (R * TemperatureK);
		// Clamp exponential to avoid floating point overflow / underflow
		if (ExpArg < -150.0)
		{
			return 0.0;
		}
		if (ExpArg > 150.0)
		{
			return PreExponentialA * TempFactor * FMath::Exp(150.0);
		}

		return PreExponentialA * TempFactor * FMath::Exp(ExpArg);
	}
};

/**
 * Marcus non-adiabatic electron transfer parameters.
 * k_ET = (2*pi / hbar) * |H_AB|^2 * (1 / sqrt(4*pi*lambda*k_B*T)) * exp(-(DeltaG + lambda)^2 / (4*lambda*k_B*T))
 */
struct FMarcusParameters
{
	double ReorganizationEnergyLambda; // lambda in electron-volts [eV]
	double StandardGibbsFreeEnergy;    // Delta G^0 in electron-volts [eV]
	double ElectronicCouplingHAB;      // H_AB in electron-volts [eV]
	double TemperatureK;                // T in Kelvin

	FMarcusParameters()
		: ReorganizationEnergyLambda(1.2)
		, StandardGibbsFreeEnergy(-0.8)
		, ElectronicCouplingHAB(0.01)
		, TemperatureK(298.15)
	{
	}

	FMarcusParameters(double InLambda, double InDeltaG, double InHAB, double InT = 298.15)
		: ReorganizationEnergyLambda(InLambda)
		, StandardGibbsFreeEnergy(InDeltaG)
		, ElectronicCouplingHAB(InHAB)
		, TemperatureK(InT)
	{
	}

	double CalculateRateConstant() const
	{
		// Physical constants in eV and SI
		constexpr double hbar_eV_s = 6.582119569e-16; // reduced Planck constant in eV*s
		constexpr double kB_eV_K = 8.617333262145e-5; // Boltzmann constant in eV/K
		constexpr double PI = 3.14159265358979323846;

		if (ReorganizationEnergyLambda <= 0.0 || TemperatureK <= 0.0)
		{
			return 0.0;
		}

		const double PreFactor = (2.0 * PI / hbar_eV_s) * (ElectronicCouplingHAB * ElectronicCouplingHAB);
		const double Variance = 4.0 * ReorganizationEnergyLambda * kB_eV_K * TemperatureK;
		const double SqrtDenom = FMath::Sqrt(PI * Variance);

		const double ActivationBarrier = (StandardGibbsFreeEnergy + ReorganizationEnergyLambda);
		const double ExpArg = -(ActivationBarrier * ActivationBarrier) / Variance;

		if (ExpArg < -150.0)
		{
			return 0.0;
		}

		return (PreFactor / SqrtDenom) * FMath::Exp(ExpArg);
	}
};

/**
 * Michaelis-Menten enzyme kinetics parameters with inhibition.
 */
struct FMichaelisMentenParameters
{
	double Vmax;                          // Maximum reaction velocity [M / s]
	double Km;                            // Michaelis constant [M]
	double InhibitorConcentration;        // [I] in M
	double Ki;                            // Dissociation constant for inhibitor [M]
	EEnzymeInhibitionType InhibitionType; // Type of inhibition

	FMichaelisMentenParameters()
		: Vmax(1.0e-3)
		, Km(1.0e-4)
		, InhibitorConcentration(0.0)
		, Ki(5.0e-5)
		, InhibitionType(EEnzymeInhibitionType::None)
	{
	}

	double CalculateVelocity(double SubstrateConcentration) const
	{
		if (SubstrateConcentration <= 0.0 || Vmax <= 0.0)
		{
			return 0.0;
		}

		double EffectiveKm = Km;
		double EffectiveVmax = Vmax;

		if (InhibitorConcentration > 0.0 && Ki > 0.0)
		{
			const double InhibitorFactor = 1.0 + (InhibitorConcentration / Ki);

			switch (InhibitionType)
			{
			case EEnzymeInhibitionType::Competitive:
				EffectiveKm = Km * InhibitorFactor;
				break;
			case EEnzymeInhibitionType::Uncompetitive:
				EffectiveVmax = Vmax / InhibitorFactor;
				EffectiveKm = Km / InhibitorFactor;
				break;
			case EEnzymeInhibitionType::NonCompetitive:
				EffectiveVmax = Vmax / InhibitorFactor;
				break;
			default:
				break;
			}
		}

		return (EffectiveVmax * SubstrateConcentration) / (EffectiveKm + SubstrateConcentration);
	}
};

/**
 * Elementary reaction step definition in a coupled reaction network.
 */
struct FReactionStep
{
	FString ReactionId;
	TArray<FString> ReactantIds;
	TArray<int32> ReactantStoichiometry;
	TArray<FString> ProductIds;
	TArray<int32> ProductStoichiometry;

	FArrheniusParameters ForwardKinetics;
	FArrheniusParameters ReverseKinetics;
	bool bIsReversible;

	FReactionStep()
		: ReactionId(TEXT(""))
		, bIsReversible(false)
	{
	}
};

/**
 * Execution metrics and results from a numerical integration step.
 */
struct FKineticStepResult
{
	TMap<FString, double> FinalConcentrations;
	TMap<FString, int64> FinalMoleculeCounts;
	double TimeElapsed;
	double MassConservationError;
	int32 SubstepsExecuted;
	bool bStiffnessDetected;
	bool bConverged;
	FString TelemetryMessage;

	FKineticStepResult()
		: TimeElapsed(0.0)
		, MassConservationError(0.0)
		, SubstepsExecuted(0)
		, bStiffnessDetected(false)
		, bConverged(true)
		, TelemetryMessage(TEXT("OK"))
	{
	}
};
