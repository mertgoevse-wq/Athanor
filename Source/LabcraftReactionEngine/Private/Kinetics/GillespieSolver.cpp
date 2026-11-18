// Copyright Epic Games, Inc. All Rights Reserved.

#include "Kinetics/KineticIntegrator.h"
#include "Math/RandomStream.h"

FKineticStepResult FKineticIntegrator::IntegrateGillespieSSA(
	const TMap<FString, FKineticSpecies>& InitialSpecies,
	const TArray<FReactionStep>& ReactionNetwork,
	double VolumeLiters,
	double TemperatureK,
	double DeltaTimeSeconds,
	int32 RandomSeed,
	int32 MaxCollisions)
{
	FKineticStepResult Result;
	Result.TimeElapsed = 0.0;
	Result.SubstepsExecuted = 0;
	Result.bConverged = true;

	if (VolumeLiters <= 0.0 || DeltaTimeSeconds <= 0.0)
	{
		return Result;
	}

	constexpr double Avogadro = 6.02214076e23; // molecules / mol
	const double VolumeInv = 1.0 / (VolumeLiters * Avogadro);

	// Setup discrete molecule counts and species lookup
	TArray<FString> SpeciesNames;
	TArray<int64> MoleculeCounts;
	TMap<FString, int32> SpeciesIndices;

	for (const auto& Pair : InitialSpecies)
	{
		const int32 Idx = SpeciesNames.Num();
		SpeciesNames.Add(Pair.Key);
		SpeciesIndices.Add(Pair.Key, Idx);

		// If molecule count is specified use it, otherwise derive from molar concentration
		int64 Count = Pair.Value.MoleculeCount;
		if (Count <= 0 && Pair.Value.Concentration > 0.0)
		{
			Count = static_cast<int64>(FMath::RoundToDouble(Pair.Value.Concentration * VolumeLiters * Avogadro));
		}
		MoleculeCounts.Add(FMath::Max(static_cast<int64>(0), Count));
	}

	const int32 NumSpecies = SpeciesNames.Num();
	const int32 NumReactions = ReactionNetwork.Num();

	if (NumSpecies == 0 || NumReactions == 0)
	{
		return Result;
	}

	FRandomStream Rng(RandomSeed);
	double CurrentTime = 0.0;
	int32 Collisions = 0;

	TArray<double> Propensities;
	Propensities.SetNum(NumReactions);

	while (CurrentTime < DeltaTimeSeconds && Collisions < MaxCollisions)
	{
		// 1. Calculate propensities for each reaction step
		double TotalPropensity = 0.0;

		for (int32 r = 0; r < NumReactions; ++r)
		{
			const FReactionStep& Step = ReactionNetwork[r];
			const double k_f = Step.ForwardKinetics.CalculateRateConstant(TemperatureK);
			double Propensity = 0.0;

			// Unimolecular: A -> Products
			if (Step.ReactantIds.Num() == 1 && (Step.ReactantStoichiometry.Num() == 0 || Step.ReactantStoichiometry[0] == 1))
			{
				const int32* IdxPtr = SpeciesIndices.Find(Step.ReactantIds[0]);
				if (IdxPtr && *IdxPtr < NumSpecies)
				{
					const int64 N_A = MoleculeCounts[*IdxPtr];
					Propensity = k_f * static_cast<double>(N_A);
				}
			}
			// Bimolecular distinct: A + B -> Products
			else if (Step.ReactantIds.Num() == 2)
			{
				const int32* IdxPtrA = SpeciesIndices.Find(Step.ReactantIds[0]);
				const int32* IdxPtrB = SpeciesIndices.Find(Step.ReactantIds[1]);

				if (IdxPtrA && IdxPtrB && *IdxPtrA < NumSpecies && *IdxPtrB < NumSpecies)
				{
					const int64 N_A = MoleculeCounts[*IdxPtrA];
					const int64 N_B = MoleculeCounts[*IdxPtrB];
					// c_r = k_f / (V * N_A)
					const double c_r = k_f * VolumeInv;
					Propensity = c_r * static_cast<double>(N_A) * static_cast<double>(N_B);
				}
			}
			// Bimolecular identical: 2A -> Products
			else if (Step.ReactantIds.Num() == 1 && Step.ReactantStoichiometry.Num() > 0 && Step.ReactantStoichiometry[0] == 2)
			{
				const int32* IdxPtr = SpeciesIndices.Find(Step.ReactantIds[0]);
				if (IdxPtr && *IdxPtr < NumSpecies)
				{
					const int64 N_A = MoleculeCounts[*IdxPtr];
					if (N_A >= 2)
					{
						const double c_r = (2.0 * k_f) * VolumeInv; // accounts for 1/2 factor
						Propensity = 0.5 * c_r * static_cast<double>(N_A * (N_A - 1));
					}
				}
			}

			Propensities[r] = FMath::Max(0.0, Propensity);
			TotalPropensity += Propensities[r];
		}

		// If no reactions can occur (depleted reactants)
		if (TotalPropensity <= 1.0e-20)
		{
			CurrentTime = DeltaTimeSeconds;
			break;
		}

		// 2. Draw exponential time increment tau = -ln(r1) / a0
		const double r1 = FMath::Max(1.0e-15, static_cast<double>(Rng.FRand()));
		const double Tau = -FMath::Loge(r1) / TotalPropensity;

		if (CurrentTime + Tau > DeltaTimeSeconds)
		{
			// Next collision occurs after DeltaTime boundary
			CurrentTime = DeltaTimeSeconds;
			break;
		}

		// 3. Draw reaction index mu satisfying sum_{j=1}^{mu-1} a_j < r2 * a0 <= sum_{j=1}^{mu} a_j
		const double r2 = static_cast<double>(Rng.FRand()) * TotalPropensity;
		double RunningSum = 0.0;
		int32 SelectedReaction = 0;

		for (int32 r = 0; r < NumReactions; ++r)
		{
			RunningSum += Propensities[r];
			if (RunningSum >= r2)
			{
				SelectedReaction = r;
				break;
			}
		}

		// 4. Fire the selected reaction: consume reactants, produce products
		const FReactionStep& FiredStep = ReactionNetwork[SelectedReaction];

		// Decrement reactants
		for (int32 r = 0; r < FiredStep.ReactantIds.Num(); ++r)
		{
			const int32* IdxPtr = SpeciesIndices.Find(FiredStep.ReactantIds[r]);
			if (IdxPtr && *IdxPtr < NumSpecies)
			{
				const int32 Stoi = (r < FiredStep.ReactantStoichiometry.Num()) ? FiredStep.ReactantStoichiometry[r] : 1;
				MoleculeCounts[*IdxPtr] = FMath::Max(static_cast<int64>(0), MoleculeCounts[*IdxPtr] - Stoi);
			}
		}

		// Increment products
		for (int32 p = 0; p < FiredStep.ProductIds.Num(); ++p)
		{
			const int32* IdxPtr = SpeciesIndices.Find(FiredStep.ProductIds[p]);
			if (IdxPtr && *IdxPtr < NumSpecies)
			{
				const int32 Stoi = (p < FiredStep.ProductStoichiometry.Num()) ? FiredStep.ProductStoichiometry[p] : 1;
				MoleculeCounts[*IdxPtr] += Stoi;
			}
		}

		CurrentTime += Tau;
		Collisions++;
	}

	// 5. Convert discrete molecule counts back to molar concentration & populate result
	for (int32 i = 0; i < NumSpecies; ++i)
	{
		const int64 Count = MoleculeCounts[i];
		const double Concentration = static_cast<double>(Count) / (VolumeLiters * Avogadro);

		Result.FinalMoleculeCounts.Add(SpeciesNames[i], Count);
		Result.FinalConcentrations.Add(SpeciesNames[i], Concentration);
	}

	Result.TimeElapsed = CurrentTime;
	Result.SubstepsExecuted = Collisions;
	return Result;
}
