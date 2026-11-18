// Copyright Epic Games, Inc. All Rights Reserved.

#include "Inventory/ChemicalTransferTransaction.h"

double FChemicalTransferTransactionHelper::CalculateAvailableMoles(
	double TotalMoles,
	const TArray<FChemicalTransferReservation>& ActiveReservations,
	const FString& ChemicalId)
{
	if (TotalMoles <= Epsilon)
	{
		return 0.0;
	}

	double ReservedSum = 0.0;
	for (const FChemicalTransferReservation& Res : ActiveReservations)
	{
		if (Res.Status == EChemicalTransferStatus::Pending)
		{
			if (const double* FoundMoles = Res.ReservedMoles.Find(ChemicalId))
			{
				ReservedSum += *FoundMoles;
			}
		}
	}

	return FMath::Max(0.0, TotalMoles - ReservedSum);
}

bool FChemicalTransferTransactionHelper::ValidateDestinationCapacity(
	double CurrentDestVolumeL,
	double MaxDestVolumeL,
	double AdditionalVolumeL,
	double CurrentDestMassKg,
	double MaxDestMassKg,
	double AdditionalMassKg)
{
	constexpr double SafeTol = 1e-6;
	if (AdditionalVolumeL > 0.0 && (CurrentDestVolumeL + AdditionalVolumeL) > (MaxDestVolumeL + SafeTol))
	{
		return false;
	}
	if (AdditionalMassKg > 0.0 && (CurrentDestMassKg + AdditionalMassKg) > (MaxDestMassKg + SafeTol))
	{
		return false;
	}
	return true;
}
