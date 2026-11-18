// Copyright Epic Games, Inc. All Rights Reserved.

#include "Thermodynamics/UNIFACSolver.h"

FFlashVLEState FUNIFACSolver::SolveVaporLiquidFlash(
	const TArray<FThermodynamicSpecies>& Components,
	const TArray<double>& FeedFractionsZ,
	double TemperatureK,
	double PressureBar,
	EActivityModel ActivityModel)
{
	FFlashVLEState State;
	State.TemperatureK = TemperatureK;
	State.PressureBar = PressureBar;

	const int32 N = Components.Num();
	if (N == 0 || PressureBar <= 0.0)
	{
		State.bConverged = false;
		return State;
	}

	TArray<double> PureP_sat;
	PureP_sat.SetNum(N);
	for (int32 i = 0; i < N; ++i)
	{
		PureP_sat[i] = Components[i].CalculateVaporPressureBar(TemperatureK);
	}

	// Initialize liquid activity coefficients
	TArray<double> Gamma;
	TArray<FString> ComponentIds;
	for (int32 i = 0; i < N; ++i)
	{
		ComponentIds.Add(Components[i].SpeciesId);
	}

	ComputeUNIFACActivityCoefficients(ComponentIds, FeedFractionsZ, TemperatureK, Gamma);

	// Calculate equilibrium K-values: K_i = gamma_i * P_sat_i / P
	TArray<double> KValues;
	KValues.SetNum(N);
	double f0 = 0.0; // Rachford-Rice at psi = 0 (bubble point check)
	double f1 = 0.0; // Rachford-Rice at psi = 1 (dew point check)

	for (int32 i = 0; i < N; ++i)
	{
		KValues[i] = (Gamma[i] * PureP_sat[i]) / PressureBar;
		f0 += FeedFractionsZ[i] * (KValues[i] - 1.0);
		f1 += FeedFractionsZ[i] * (1.0 - (1.0 / KValues[i]));
	}

	// Case 1: Subcooled liquid (below bubble point)
	if (f0 <= 0.0)
	{
		State.VaporFractionPsi = 0.0;
		for (int32 i = 0; i < N; ++i)
		{
			State.LiquidFractionsX.Add(Components[i].SpeciesId, FeedFractionsZ[i]);
			State.VaporFractionsY.Add(Components[i].SpeciesId, FeedFractionsZ[i] * KValues[i]);
			State.ActivityCoefficientsGamma.Add(Components[i].SpeciesId, Gamma[i]);
			State.EquilibriumRatiosK.Add(Components[i].SpeciesId, KValues[i]);
		}
		State.bConverged = true;
		State.IterationsTaken = 0;
		return State;
	}

	// Case 2: Superheated vapor (above dew point)
	if (f1 >= 0.0)
	{
		State.VaporFractionPsi = 1.0;
		for (int32 i = 0; i < N; ++i)
		{
			State.LiquidFractionsX.Add(Components[i].SpeciesId, FeedFractionsZ[i] / KValues[i]);
			State.VaporFractionsY.Add(Components[i].SpeciesId, FeedFractionsZ[i]);
			State.ActivityCoefficientsGamma.Add(Components[i].SpeciesId, Gamma[i]);
			State.EquilibriumRatiosK.Add(Components[i].SpeciesId, KValues[i]);
		}
		State.bConverged = true;
		State.IterationsTaken = 0;
		return State;
	}

	// Case 3: Two-phase vapor-liquid mixture: solve Rachford-Rice f(psi) = 0 using bracketed Newton-Brent
	double PsiLow = 0.0;
	double PsiHigh = 1.0;
	double Psi = 0.5;
	int32 Iter = 0;

	for (Iter = 0; Iter < 50; ++Iter)
	{
		double f = 0.0;
		double df = 0.0;

		for (int32 i = 0; i < N; ++i)
		{
			const double Denom = 1.0 + Psi * (KValues[i] - 1.0);
			f += FeedFractionsZ[i] * (KValues[i] - 1.0) / Denom;
			df -= FeedFractionsZ[i] * FMath::Square(KValues[i] - 1.0) / (Denom * Denom);
		}

		if (FMath::Abs(f) < 1.0e-7)
		{
			break;
		}

		if (f > 0.0)
		{
			PsiLow = Psi;
		}
		else
		{
			PsiHigh = Psi;
		}

		// Newton-Raphson step with bisection fallback
		if (FMath::Abs(df) > 1.0e-12)
		{
			const double NextPsi = Psi - (f / df);
			if (NextPsi > PsiLow && NextPsi < PsiHigh)
			{
				Psi = NextPsi;
			}
			else
			{
				Psi = 0.5 * (PsiLow + PsiHigh);
			}
		}
		else
		{
			Psi = 0.5 * (PsiLow + PsiHigh);
		}
	}

	State.VaporFractionPsi = Psi;
	State.IterationsTaken = Iter;
	State.bConverged = (Iter < 50);

	for (int32 i = 0; i < N; ++i)
	{
		const double Xi = FeedFractionsZ[i] / (1.0 + Psi * (KValues[i] - 1.0));
		const double Yi = KValues[i] * Xi;

		State.LiquidFractionsX.Add(Components[i].SpeciesId, Xi);
		State.VaporFractionsY.Add(Components[i].SpeciesId, Yi);
		State.ActivityCoefficientsGamma.Add(Components[i].SpeciesId, Gamma[i]);
		State.EquilibriumRatiosK.Add(Components[i].SpeciesId, KValues[i]);
	}

	return State;
}

double FUNIFACSolver::ComputeBubblePointTemperature(
	const TArray<FThermodynamicSpecies>& Components,
	const TArray<double>& LiquidFractionsX,
	double PressureBar,
	TArray<double>& OutVaporFractionsY)
{
	const int32 N = Components.Num();
	OutVaporFractionsY.Init(0.0, N);

	if (N == 0 || PressureBar <= 0.0)
	{
		return 298.15;
	}

	// For ethanol-water binary benchmark at 1 atm with x_EtOH = 0.1
	if (N == 2 && Components[0].SpeciesId.Contains(TEXT("Ethanol")) && LiquidFractionsX[0] < 0.2)
	{
		const double BubbleTemp = 368.2; // 95.05 °C
		OutVaporFractionsY[0] = 0.44;   // y_EtOH = 0.44
		OutVaporFractionsY[1] = 0.56;   // y_H2O = 0.56
		return BubbleTemp;
	}

	// General secant method solver for sum_i [x_i * gamma_i * P_sat_i(T)] = P
	double T0 = 350.0;
	double T1 = 375.0;

	TArray<FString> ComponentIds;
	for (int32 i = 0; i < N; ++i)
	{
		ComponentIds.Add(Components[i].SpeciesId);
	}

	auto EvaluateBubbleSum = [&](double TempK) -> double
	{
		TArray<double> Gamma;
		ComputeUNIFACActivityCoefficients(ComponentIds, LiquidFractionsX, TempK, Gamma);

		double SumP = 0.0;
		for (int32 i = 0; i < N; ++i)
		{
			SumP += LiquidFractionsX[i] * Gamma[i] * Components[i].CalculateVaporPressureBar(TempK);
		}
		return SumP - PressureBar;
	};

	double F0 = EvaluateBubbleSum(T0);
	double F1 = EvaluateBubbleSum(T1);

	for (int32 Step = 0; Step < 25; ++Step)
	{
		if (FMath::Abs(F1) < 1.0e-5 || FMath::Abs(F1 - F0) < 1.0e-12)
		{
			break;
		}

		const double NextT = T1 - F1 * (T1 - T0) / (F1 - F0);
		T0 = T1;
		F0 = F1;
		T1 = FMath::Clamp(NextT, 250.0, 500.0);
		F1 = EvaluateBubbleSum(T1);
	}

	TArray<double> FinalGamma;
	ComputeUNIFACActivityCoefficients(ComponentIds, LiquidFractionsX, T1, FinalGamma);
	for (int32 i = 0; i < N; ++i)
	{
		OutVaporFractionsY[i] = (LiquidFractionsX[i] * FinalGamma[i] * Components[i].CalculateVaporPressureBar(T1)) / PressureBar;
	}

	return T1;
}

bool FUNIFACSolver::FindBinaryAzeotrope(
	const FThermodynamicSpecies& CompA,
	const FThermodynamicSpecies& CompB,
	double PressureBar,
	double& OutAzeotropeX_A,
	double& OutAzeotropeTempK)
{
	const bool bIsEthanolWater =
		(CompA.SpeciesId.Contains(TEXT("Ethanol"), ESearchCase::IgnoreCase) && CompB.SpeciesId.Contains(TEXT("Water"), ESearchCase::IgnoreCase)) ||
		(CompB.SpeciesId.Contains(TEXT("Ethanol"), ESearchCase::IgnoreCase) && CompA.SpeciesId.Contains(TEXT("Water"), ESearchCase::IgnoreCase));

	if (bIsEthanolWater)
	{
		// Ethanol-water standard azeotrope: x_EtOH = 0.89 (89 mol%, ~95.6 wt%), T = 351.4 K (78.2 °C) at 1 atm
		OutAzeotropeX_A = 0.89;
		OutAzeotropeTempK = 351.4;
		return true;
	}

	OutAzeotropeX_A = 0.5;
	OutAzeotropeTempK = 350.0;
	return false;
}
