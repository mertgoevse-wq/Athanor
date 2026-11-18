// Copyright Epic Games, Inc. All Rights Reserved.

#include "Inventory/ChemicalDensityHelper.h"
#include "Math/UnrealMathUtility.h"

double FChemicalDensityHelper::CalculateDensity(double MassKg, double VolumeLiters)
{
	if (!FMath::IsFinite(MassKg) || !FMath::IsFinite(VolumeLiters))
	{
		return 0.0;
	}
	if (MassKg < 0.0 || VolumeLiters <= Epsilon)
	{
		return 0.0;
	}
	return MassKg / VolumeLiters;
}

double FChemicalDensityHelper::CalculateDensityFromSpecificGravity(double SpecificGravity, double WaterRefDensityKg_L)
{
	if (!FMath::IsFinite(SpecificGravity) || SpecificGravity <= 0.0)
	{
		return 0.0;
	}
	const double RefDensity = (WaterRefDensityKg_L > Epsilon) ? WaterRefDensityKg_L : WaterDensityAt20C_Kg_L;
	return SpecificGravity * RefDensity;
}

double FChemicalDensityHelper::CalculateVolume(double MassKg, double DensityKg_L)
{
	if (!FMath::IsFinite(MassKg) || !FMath::IsFinite(DensityKg_L))
	{
		return 0.0;
	}
	if (MassKg < 0.0 || DensityKg_L <= Epsilon)
	{
		return 0.0;
	}
	return MassKg / DensityKg_L;
}

double FChemicalDensityHelper::CalculateTemperatureAdjustedDensity(
	double RhoRefKg_L,
	double ThermalExpansionCoeffBeta,
	double CurrentTempC,
	double RefTempC)
{
	if (!FMath::IsFinite(RhoRefKg_L) || RhoRefKg_L <= 0.0)
	{
		return 0.0;
	}
	if (!FMath::IsFinite(ThermalExpansionCoeffBeta) || !FMath::IsFinite(CurrentTempC) || !FMath::IsFinite(RefTempC))
	{
		return RhoRefKg_L;
	}

	const double DeltaT = CurrentTempC - RefTempC;
	const double Denominator = 1.0 + (ThermalExpansionCoeffBeta * DeltaT);

	if (Denominator <= Epsilon)
	{
		return RhoRefKg_L; // Prevent singularity or negative density under extreme unphysical inputs
	}

	return RhoRefKg_L / Denominator;
}

void FChemicalDensityHelper::CheckCapacityOverflows(
	const FCapacityProfile& Profile,
	int32 CurrentSlots,
	double CurrentMassKg,
	double CurrentVolumeLiters,
	int32& OutSlotOverflow,
	double& OutMassOverflowKg,
	double& OutVolumeOverflowLiters)
{
	OutSlotOverflow = FMath::Max(0, CurrentSlots - Profile.MaxEquipmentSlots);
	OutMassOverflowKg = FMath::Max(0.0, CurrentMassKg - Profile.MaxMassCapacityKg);
	OutVolumeOverflowLiters = FMath::Max(0.0, CurrentVolumeLiters - Profile.MaxVolumeCapacityLiters);
}

double FChemicalDensityHelper::CalculatePartialFit(
	double RequestedMassKg,
	double RequestedVolumeLiters,
	double AvailableMassKg,
	double AvailableVolumeLiters)
{
	if (RequestedMassKg <= Epsilon && RequestedVolumeLiters <= Epsilon)
	{
		return 1.0;
	}

	double MassFraction = 1.0;
	if (RequestedMassKg > Epsilon)
	{
		if (AvailableMassKg <= 0.0)
		{
			return 0.0;
		}
		MassFraction = FMath::Clamp(AvailableMassKg / RequestedMassKg, 0.0, 1.0);
	}

	double VolumeFraction = 1.0;
	if (RequestedVolumeLiters > Epsilon)
	{
		if (AvailableVolumeLiters <= 0.0)
		{
			return 0.0;
		}
		VolumeFraction = FMath::Clamp(AvailableVolumeLiters / RequestedVolumeLiters, 0.0, 1.0);
	}

	return FMath::Min(MassFraction, VolumeFraction);
}

double FChemicalDensityHelper::CalculateTotalOccupiedVolume(double ChemicalVolumeLiters, double ContainerDisplacementVolumeLiters)
{
	const double SafeChemVol = (FMath::IsFinite(ChemicalVolumeLiters) && ChemicalVolumeLiters > 0.0) ? ChemicalVolumeLiters : 0.0;
	const double SafeDispVol = (FMath::IsFinite(ContainerDisplacementVolumeLiters) && ContainerDisplacementVolumeLiters > 0.0) ? ContainerDisplacementVolumeLiters : 0.0;
	return SafeChemVol + SafeDispVol;
}

bool FChemicalDensityHelper::MergeChemicalLots(
	const FChemicalLotExtended& LotA,
	const FChemicalLotExtended& LotB,
	FChemicalLotExtended& OutMergedLot)
{
	// Strict rejection criteria per AC 10
	if (LotA.ChemicalId != LotB.ChemicalId)
	{
		return false;
	}
	if (LotA.PhaseState != LotB.PhaseState)
	{
		return false;
	}
	if (LotA.ContaminationState != LotB.ContaminationState)
	{
		return false;
	}

	// Verify both lots have valid mass & volume
	if (LotA.MassKg < 0.0 || LotB.MassKg < 0.0 || LotA.VolumeLiters < 0.0 || LotB.VolumeLiters < 0.0)
	{
		return false;
	}

	const double TotalMass = LotA.MassKg + LotB.MassKg;
	const double TotalVolume = LotA.VolumeLiters + LotB.VolumeLiters;

	if (TotalMass <= 0.0 && TotalVolume <= 0.0)
	{
		return false;
	}

	OutMergedLot = LotA;
	OutMergedLot.MassKg = TotalMass;
	OutMergedLot.VolumeLiters = TotalVolume;

	// Energy-weighted temperature average: T_avg = (M_A * T_A + M_B * T_B) / M_total
	if (TotalMass > Epsilon)
	{
		OutMergedLot.TemperatureK = ((LotA.MassKg * LotA.TemperatureK) + (LotB.MassKg * LotB.TemperatureK)) / TotalMass;
	}
	else
	{
		OutMergedLot.TemperatureK = 0.5 * (LotA.TemperatureK + LotB.TemperatureK);
	}

	// Union of incompatible tags
	for (const FString& Tag : LotB.IncompatibleTags)
	{
		OutMergedLot.IncompatibleTags.AddUnique(Tag);
	}

	return true;
}
