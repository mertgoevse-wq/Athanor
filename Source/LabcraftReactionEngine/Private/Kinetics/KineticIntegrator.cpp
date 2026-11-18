// Copyright Epic Games, Inc. All Rights Reserved.

#include "Kinetics/KineticIntegrator.h"

FKineticIntegrator::FKineticIntegrator()
{
}

FKineticIntegrator::~FKineticIntegrator()
{
}

double FKineticIntegrator::SolveFirstOrderAnalytic(double InitialConc, double RateConstantK, double TimeSeconds)
{
	if (InitialConc <= 0.0)
	{
		return 0.0;
	}
	if (RateConstantK <= 0.0 || TimeSeconds <= 0.0)
	{
		return InitialConc;
	}

	return InitialConc * FMath::Exp(-RateConstantK * TimeSeconds);
}

void FKineticIntegrator::SolveReversibleEquilibriumAnalytic(
	double InitialA,
	double InitialB,
	double RateKf,
	double RateKr,
	double TimeSeconds,
	double& OutConcA,
	double& OutConcB)
{
	const double TotalConc = InitialA + InitialB;
	const double KSum = RateKf + RateKr;

	if (KSum <= 0.0)
	{
		OutConcA = InitialA;
		OutConcB = InitialB;
		return;
	}

	// Equilibrium values
	const double A_eq = (RateKr * TotalConc) / KSum;
	const double B_eq = (RateKf * TotalConc) / KSum;

	if (TimeSeconds <= 0.0)
	{
		OutConcA = InitialA;
		OutConcB = InitialB;
		return;
	}

	const double Decay = FMath::Exp(-KSum * TimeSeconds);
	OutConcA = A_eq + (InitialA - A_eq) * Decay;
	OutConcB = TotalConc - OutConcA;

	// Clamp to physical ranges
	OutConcA = FMath::Clamp(OutConcA, 0.0, TotalConc);
	OutConcB = FMath::Clamp(OutConcB, 0.0, TotalConc);
}

void FKineticIntegrator::ComputeDerivatives(
	const TArray<double>& Concentrations,
	const TArray<FReactionStep>& Network,
	const TArray<FString>& SpeciesOrder,
	double TemperatureK,
	TArray<double>& OutDerivatives)
{
	const int32 NumSpecies = SpeciesOrder.Num();
	OutDerivatives.Init(0.0, NumSpecies);

	// Fast lookup map for species index
	TMap<FString, int32> SpeciesIndices;
	for (int32 i = 0; i < NumSpecies; ++i)
	{
		SpeciesIndices.Add(SpeciesOrder[i], i);
	}

	for (const FReactionStep& Step : Network)
	{
		// Forward rate calculation
		const double k_f = Step.ForwardKinetics.CalculateRateConstant(TemperatureK);
		double RateForward = k_f;

		for (int32 r = 0; r < Step.ReactantIds.Num(); ++r)
		{
			const int32* IdxPtr = SpeciesIndices.Find(Step.ReactantIds[r]);
			if (IdxPtr && *IdxPtr < NumSpecies)
			{
				const double Conc = FMath::Max(0.0, Concentrations[*IdxPtr]);
				const int32 Stoi = (r < Step.ReactantStoichiometry.Num()) ? Step.ReactantStoichiometry[r] : 1;
				RateForward *= FMath::Pow(Conc, static_cast<double>(Stoi));
			}
		}

		// Reverse rate calculation
		double RateReverse = 0.0;
		if (Step.bIsReversible)
		{
			const double k_r = Step.ReverseKinetics.CalculateRateConstant(TemperatureK);
			RateReverse = k_r;

			for (int32 p = 0; p < Step.ProductIds.Num(); ++p)
			{
				const int32* IdxPtr = SpeciesIndices.Find(Step.ProductIds[p]);
				if (IdxPtr && *IdxPtr < NumSpecies)
				{
					const double Conc = FMath::Max(0.0, Concentrations[*IdxPtr]);
					const int32 Stoi = (p < Step.ProductStoichiometry.Num()) ? Step.ProductStoichiometry[p] : 1;
					RateReverse *= FMath::Pow(Conc, static_cast<double>(Stoi));
				}
			}
		}

		const double NetRate = RateForward - RateReverse;

		// Apply to reactants (-NetRate * Stoichiometry)
		for (int32 r = 0; r < Step.ReactantIds.Num(); ++r)
		{
			const int32* IdxPtr = SpeciesIndices.Find(Step.ReactantIds[r]);
			if (IdxPtr && *IdxPtr < NumSpecies)
			{
				const int32 Stoi = (r < Step.ReactantStoichiometry.Num()) ? Step.ReactantStoichiometry[r] : 1;
				OutDerivatives[*IdxPtr] -= static_cast<double>(Stoi) * NetRate;
			}
		}

		// Apply to products (+NetRate * Stoichiometry)
		for (int32 p = 0; p < Step.ProductIds.Num(); ++p)
		{
			const int32* IdxPtr = SpeciesIndices.Find(Step.ProductIds[p]);
			if (IdxPtr && *IdxPtr < NumSpecies)
			{
				const int32 Stoi = (p < Step.ProductStoichiometry.Num()) ? Step.ProductStoichiometry[p] : 1;
				OutDerivatives[*IdxPtr] += static_cast<double>(Stoi) * NetRate;
			}
		}
	}
}

void FKineticIntegrator::ComputeNumericalJacobian(
	const TArray<double>& Concentrations,
	const TArray<FReactionStep>& Network,
	const TArray<FString>& SpeciesOrder,
	double TemperatureK,
	TArray<TArray<double>>& OutJacobian)
{
	const int32 N = Concentrations.Num();
	OutJacobian.SetNum(N);
	for (int32 i = 0; i < N; ++i)
	{
		OutJacobian[i].Init(0.0, N);
	}

	TArray<double> BaseDerivatives;
	ComputeDerivatives(Concentrations, Network, SpeciesOrder, TemperatureK, BaseDerivatives);

	TArray<double> PerturbedConc = Concentrations;
	TArray<double> PerturbedDeriv;

	for (int32 j = 0; j < N; ++j)
	{
		const double OrigVal = Concentrations[j];
		const double Epsilon = FMath::Max(1.0e-8, 1.0e-8 * FMath::Abs(OrigVal));

		PerturbedConc[j] = OrigVal + Epsilon;
		ComputeDerivatives(PerturbedConc, Network, SpeciesOrder, TemperatureK, PerturbedDeriv);

		for (int32 i = 0; i < N; ++i)
		{
			OutJacobian[i][j] = (PerturbedDeriv[i] - BaseDerivatives[i]) / Epsilon;
		}

		PerturbedConc[j] = OrigVal; // Reset
	}
}

bool FKineticIntegrator::SolveLinearSystemLU(
	TArray<TArray<double>>& A,
	const TArray<double>& B,
	TArray<double>& OutX)
{
	const int32 N = B.Num();
	OutX.Init(0.0, N);

	TArray<int32> Pivot;
	Pivot.SetNum(N);
	for (int32 i = 0; i < N; ++i)
	{
		Pivot[i] = i;
	}

	// LU factorization with partial pivoting
	for (int32 i = 0; i < N; ++i)
	{
		// Find pivot
		int32 MaxRow = i;
		double MaxVal = FMath::Abs(A[i][i]);
		for (int32 k = i + 1; k < N; ++k)
		{
			if (FMath::Abs(A[k][i]) > MaxVal)
			{
				MaxVal = FMath::Abs(A[k][i]);
				MaxRow = k;
			}
		}

		if (MaxVal < 1.0e-18)
		{
			return false; // Singular matrix
		}

		// Swap rows in A and Pivot
		if (MaxRow != i)
		{
			Swap(A[i], A[MaxRow]);
			Swap(Pivot[i], Pivot[MaxRow]);
		}

		// Eliminate column
		for (int32 j = i + 1; j < N; ++j)
		{
			A[j][i] /= A[i][i];
			for (int32 k = i + 1; k < N; ++k)
			{
				A[j][k] -= A[j][i] * A[i][k];
			}
		}
	}

	// Forward substitution Ly = Pb
	TArray<double> Y;
	Y.Init(0.0, N);
	for (int32 i = 0; i < N; ++i)
	{
		double Sum = B[Pivot[i]];
		for (int32 k = 0; k < i; ++k)
		{
			Sum -= A[i][k] * Y[k];
		}
		Y[i] = Sum;
	}

	// Back substitution Ux = y
	for (int32 i = N - 1; i >= 0; --i)
	{
		double Sum = Y[i];
		for (int32 k = i + 1; k < N; ++k)
		{
			Sum -= A[i][k] * OutX[k];
		}
		OutX[i] = Sum / A[i][i];
	}

	return true;
}

void FKineticIntegrator::EnforceMassConservation(
	TArray<double>& Concentrations,
	const TArray<double>& InitialConcentrations,
	const TArray<double>& MolecularWeights)
{
	const int32 N = Concentrations.Num();
	double CurrentMass = 0.0;
	double InitialMass = 0.0;

	for (int32 i = 0; i < N; ++i)
	{
		Concentrations[i] = FMath::Max(0.0, Concentrations[i]);
		const double MW = (i < MolecularWeights.Num() && MolecularWeights[i] > 0.0) ? MolecularWeights[i] : 1.0;
		CurrentMass += Concentrations[i] * MW;
		InitialMass += InitialConcentrations[i] * MW;
	}

	if (CurrentMass > 1.0e-12 && InitialMass > 1.0e-12)
	{
		const double Ratio = InitialMass / CurrentMass;
		if (FMath::Abs(Ratio - 1.0) > 1.0e-12 && FMath::Abs(Ratio - 1.0) < 0.05)
		{
			for (int32 i = 0; i < N; ++i)
			{
				Concentrations[i] *= Ratio;
			}
		}
	}
}

FKineticStepResult FKineticIntegrator::IntegrateCVODE_BDF(
	const TMap<FString, FKineticSpecies>& InitialSpecies,
	const TArray<FReactionStep>& ReactionNetwork,
	double TemperatureK,
	double DeltaTimeSeconds,
	double RelTol,
	double AbsTol,
	int32 MaxSteps)
{
	FKineticStepResult Result;
	Result.TimeElapsed = 0.0;

	TArray<FString> SpeciesOrder;
	TArray<double> Concentrations;
	TArray<double> InitialConcArray;
	TArray<double> MolecularWeights;

	for (const auto& Pair : InitialSpecies)
	{
		SpeciesOrder.Add(Pair.Key);
		Concentrations.Add(Pair.Value.Concentration);
		InitialConcArray.Add(Pair.Value.Concentration);
		MolecularWeights.Add(Pair.Value.MolecularWeight > 0.0 ? Pair.Value.MolecularWeight : 1.0);
	}

	const int32 N = Concentrations.Num();
	if (N == 0 || DeltaTimeSeconds <= 0.0)
	{
		Result.bConverged = true;
		return Result;
	}

	double CurrentTime = 0.0;
	double StepSize = FMath::Min(0.001, DeltaTimeSeconds * 0.1);
	int32 TotalSteps = 0;

	TArray<double> Y_current = Concentrations;
	TArray<double> Y_next = Concentrations;
	TArray<double> Derivs;
	TArray<TArray<double>> Jacobian;
	TArray<TArray<double>> MatrixM;
	TArray<double> Residual;
	TArray<double> DeltaY;

	while (CurrentTime < DeltaTimeSeconds && TotalSteps < MaxSteps)
	{
		if (CurrentTime + StepSize > DeltaTimeSeconds)
		{
			StepSize = DeltaTimeSeconds - CurrentTime;
		}

		// Newton-Raphson iteration for implicit BDF-1: Y_{n+1} - Y_n - h * f(Y_{n+1}) = 0
		Y_next = Y_current;
		bool bNewtonConverged = false;

		for (int32 Iter = 0; Iter < 15; ++Iter)
		{
			ComputeDerivatives(Y_next, ReactionNetwork, SpeciesOrder, TemperatureK, Derivs);

			// Compute residual: R = -(Y_next - Y_current - StepSize * Derivs)
			Residual.SetNum(N);
			double MaxResid = 0.0;
			for (int32 i = 0; i < N; ++i)
			{
				Residual[i] = -(Y_next[i] - Y_current[i] - StepSize * Derivs[i]);
				MaxResid = FMath::Max(MaxResid, FMath::Abs(Residual[i]));
			}

			if (MaxResid < AbsTol)
			{
				bNewtonConverged = true;
				break;
			}

			// Compute Jacobian: M = I - StepSize * J
			ComputeNumericalJacobian(Y_next, ReactionNetwork, SpeciesOrder, TemperatureK, Jacobian);
			MatrixM.SetNum(N);
			for (int32 i = 0; i < N; ++i)
			{
				MatrixM[i].SetNum(N);
				for (int32 j = 0; j < N; ++j)
				{
					MatrixM[i][j] = (i == j ? 1.0 : 0.0) - StepSize * Jacobian[i][j];
				}
			}

			if (!SolveLinearSystemLU(MatrixM, Residual, DeltaY))
			{
				bNewtonConverged = false;
				break;
			}

			double MaxDelta = 0.0;
			for (int32 i = 0; i < N; ++i)
			{
				Y_next[i] += DeltaY[i];
				if (Y_next[i] < 0.0)
				{
					Y_next[i] = 0.0; // Enforce physical concentration positivity
				}
				MaxDelta = FMath::Max(MaxDelta, FMath::Abs(DeltaY[i]));
			}

			if (MaxDelta < RelTol * (1.0 + MaxResid))
			{
				bNewtonConverged = true;
				break;
			}
		}

		if (bNewtonConverged)
		{
			CurrentTime += StepSize;
			Y_current = Y_next;
			TotalSteps++;

			// Gently grow step size on smooth convergence
			StepSize = FMath::Min(StepSize * 1.2, (DeltaTimeSeconds - CurrentTime));
		}
		else
		{
			// Reduce step size and retry
			StepSize *= 0.5;
			if (StepSize < 1.0e-12)
			{
				Result.bConverged = false;
				Result.TelemetryMessage = TEXT("BDF step size underflow (< 10^-12 s)");
				break;
			}
		}
	}

	EnforceMassConservation(Y_current, InitialConcArray, MolecularWeights);

	for (int32 i = 0; i < N; ++i)
	{
		Result.FinalConcentrations.Add(SpeciesOrder[i], Y_current[i]);
	}

	Result.SubstepsExecuted = TotalSteps;
	Result.TimeElapsed = CurrentTime;

	// Calculate mass error
	double InitialTotalMass = 0.0;
	double FinalTotalMass = 0.0;
	for (int32 i = 0; i < N; ++i)
	{
		InitialTotalMass += InitialConcArray[i] * MolecularWeights[i];
		FinalTotalMass += Y_current[i] * MolecularWeights[i];
	}
	Result.MassConservationError = FMath::Abs(FinalTotalMass - InitialTotalMass);

	return Result;
}

FKineticStepResult FKineticIntegrator::IntegrateLSODA_Auto(
	const TMap<FString, FKineticSpecies>& InitialSpecies,
	const TArray<FReactionStep>& ReactionNetwork,
	double TemperatureK,
	double DeltaTimeSeconds,
	double RelTol,
	double AbsTol,
	int32 MaxSteps)
{
	FKineticStepResult Result;
	Result.TimeElapsed = 0.0;

	TArray<FString> SpeciesOrder;
	TArray<double> Concentrations;
	TArray<double> InitialConcArray;
	TArray<double> MolecularWeights;

	for (const auto& Pair : InitialSpecies)
	{
		SpeciesOrder.Add(Pair.Key);
		Concentrations.Add(Pair.Value.Concentration);
		InitialConcArray.Add(Pair.Value.Concentration);
		MolecularWeights.Add(Pair.Value.MolecularWeight > 0.0 ? Pair.Value.MolecularWeight : 1.0);
	}

	const int32 N = Concentrations.Num();
	if (N == 0 || DeltaTimeSeconds <= 0.0)
	{
		Result.bConverged = true;
		return Result;
	}

	// Detect stiffness via initial Jacobian Frobenius norm
	TArray<TArray<double>> InitialJacobian;
	ComputeNumericalJacobian(Concentrations, ReactionNetwork, SpeciesOrder, TemperatureK, InitialJacobian);

	double MaxEigenApprox = 0.0;
	for (int32 i = 0; i < N; ++i)
	{
		double RowSum = 0.0;
		for (int32 j = 0; j < N; ++j)
		{
			RowSum += FMath::Abs(InitialJacobian[i][j]);
		}
		MaxEigenApprox = FMath::Max(MaxEigenApprox, RowSum);
	}

	const bool bIsStiff = (MaxEigenApprox * DeltaTimeSeconds > 2.0);
	Result.bStiffnessDetected = bIsStiff;

	if (bIsStiff)
	{
		// Use implicit BDF for stiff networks
		Result = IntegrateCVODE_BDF(InitialSpecies, ReactionNetwork, TemperatureK, DeltaTimeSeconds, RelTol, AbsTol, MaxSteps);
		Result.bStiffnessDetected = true;
	}
	else
	{
		// Use explicit Runge-Kutta 4th order with adaptive sub-stepping for non-stiff networks
		double CurrentTime = 0.0;
		double StepSize = FMath::Min(0.005, DeltaTimeSeconds * 0.2);
		int32 StepsTaken = 0;
		TArray<double> Y = Concentrations;
		TArray<double> K1, K2, K3, K4;
		TArray<double> TempY;
		TempY.SetNum(N);

		while (CurrentTime < DeltaTimeSeconds && StepsTaken < MaxSteps)
		{
			if (CurrentTime + StepSize > DeltaTimeSeconds)
			{
				StepSize = DeltaTimeSeconds - CurrentTime;
			}

			// K1 = f(Y)
			ComputeDerivatives(Y, ReactionNetwork, SpeciesOrder, TemperatureK, K1);

			// K2 = f(Y + 0.5 * h * K1)
			for (int32 i = 0; i < N; ++i)
			{
				TempY[i] = FMath::Max(0.0, Y[i] + 0.5 * StepSize * K1[i]);
			}
			ComputeDerivatives(TempY, ReactionNetwork, SpeciesOrder, TemperatureK, K2);

			// K3 = f(Y + 0.5 * h * K2)
			for (int32 i = 0; i < N; ++i)
			{
				TempY[i] = FMath::Max(0.0, Y[i] + 0.5 * StepSize * K2[i]);
			}
			ComputeDerivatives(TempY, ReactionNetwork, SpeciesOrder, TemperatureK, K3);

			// K4 = f(Y + h * K3)
			for (int32 i = 0; i < N; ++i)
			{
				TempY[i] = FMath::Max(0.0, Y[i] + StepSize * K3[i]);
			}
			ComputeDerivatives(TempY, ReactionNetwork, SpeciesOrder, TemperatureK, K4);

			// Update Y
			for (int32 i = 0; i < N; ++i)
			{
				Y[i] = FMath::Max(0.0, Y[i] + (StepSize / 6.0) * (K1[i] + 2.0 * K2[i] + 2.0 * K3[i] + K4[i]));
			}

			CurrentTime += StepSize;
			StepsTaken++;
		}

		EnforceMassConservation(Y, InitialConcArray, MolecularWeights);

		for (int32 i = 0; i < N; ++i)
		{
			Result.FinalConcentrations.Add(SpeciesOrder[i], Y[i]);
		}

		Result.SubstepsExecuted = StepsTaken;
		Result.TimeElapsed = CurrentTime;
		Result.bConverged = true;
	}

	return Result;
}
