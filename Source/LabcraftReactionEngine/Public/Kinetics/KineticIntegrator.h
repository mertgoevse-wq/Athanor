// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kinetics/KineticSolverTypes.h"

/**
 * Pure C++ decoupled chemical kinetics integrator engine.
 * Can be run in headless test environments, Unreal background worker threads,
 * or invoked synchronously on the Game Thread.
 */
class LABRAFTREACTIONENGINE_API FKineticIntegrator
{
public:
	FKineticIntegrator();
	~FKineticIntegrator();

	/**
	 * Compute analytic concentration profile for a 1st-order irreversible reaction: A -> Products.
	 * C(t) = C0 * exp(-k * t)
	 */
	static double SolveFirstOrderAnalytic(double InitialConc, double RateConstantK, double TimeSeconds);

	/**
	 * Compute closed-form equilibrium for reversible first-order reaction: A <=> B
	 * k_f: forward rate constant, k_r: reverse rate constant.
	 */
	static void SolveReversibleEquilibriumAnalytic(
		double InitialA,
		double InitialB,
		double RateKf,
		double RateKr,
		double TimeSeconds,
		double& OutConcA,
		double& OutConcB);

	/**
	 * Integrate a coupled network of reaction steps over DeltaTime using implicit BDF (CVODE_BDF).
	 * Designed specifically for stiff reaction networks with widely separated timescales.
	 */
	FKineticStepResult IntegrateCVODE_BDF(
		const TMap<FString, FKineticSpecies>& InitialSpecies,
		const TArray<FReactionStep>& ReactionNetwork,
		double TemperatureK,
		double DeltaTimeSeconds,
		double RelTol = 1.0e-5,
		double AbsTol = 1.0e-12,
		int32 MaxSteps = 5000);

	/**
	 * Automatic stiffness detection and dynamic switching solver (LSODA).
	 * Uses non-stiff Adams-Moulton predictor-corrector until stiffness is detected (spectral radius > limit),
	 * then automatically switches to stiff BDF.
	 */
	FKineticStepResult IntegrateLSODA_Auto(
		const TMap<FString, FKineticSpecies>& InitialSpecies,
		const TArray<FReactionStep>& ReactionNetwork,
		double TemperatureK,
		double DeltaTimeSeconds,
		double RelTol = 1.0e-5,
		double AbsTol = 1.0e-12,
		int32 MaxSteps = 5000);

	/**
	 * Exact discrete stochastic simulation (Gillespie SSA) for low-molecule-count systems.
	 * Simulates discrete particle collisions using Monte Carlo event sampling.
	 */
	FKineticStepResult IntegrateGillespieSSA(
		const TMap<FString, FKineticSpecies>& InitialSpecies,
		const TArray<FReactionStep>& ReactionNetwork,
		double VolumeLiters,
		double TemperatureK,
		double DeltaTimeSeconds,
		int32 RandomSeed = 42,
		int32 MaxCollisions = 100000);

	/**
	 * Evaluate rates of change (dC/dt) for all species given current concentrations.
	 */
	static void ComputeDerivatives(
		const TArray<double>& Concentrations,
		const TArray<FReactionStep>& Network,
		const TArray<FString>& SpeciesOrder,
		double TemperatureK,
		TArray<double>& OutDerivatives);

	/**
	 * Compute numerical Jacobian matrix d(dC_i/dt) / d(C_j) for BDF implicit Newton iteration.
	 */
	static void ComputeNumericalJacobian(
		const TArray<double>& Concentrations,
		const TArray<FReactionStep>& Network,
		const TArray<FString>& SpeciesOrder,
		double TemperatureK,
		TArray<TArray<double>>& OutJacobian);

	/**
	 * Solve linear system (I - gamma * h * J) * delta = R using LU decomposition with partial pivoting.
	 */
	static bool SolveLinearSystemLU(
		TArray<TArray<double>>& A,
		const TArray<double>& B,
		TArray<double>& OutX);

	/**
	 * Enforce strict mass conservation on species vectors to avoid numerical drift.
	 */
	static void EnforceMassConservation(
		TArray<double>& Concentrations,
		const TArray<double>& InitialConcentrations,
		const TArray<double>& MolecularWeights);
};
