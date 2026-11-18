// Copyright Epic Games, Inc. All Rights Reserved.

#include "Inventory/InventorySaveInterface.h"

bool FInventoryPersistenceValidator::IsFiniteAndNonNegative(double Value)
{
	return FMath::IsFinite(Value) && Value >= 0.0;
}

bool FInventoryPersistenceValidator::ValidateAndSanitizeLot(FInventoryChemicalLotSaveData& LotData, FString& OutQuarantineReason)
{
	// 1. Non-finite checks (NaN, Inf)
	if (!FMath::IsFinite(LotData.Moles) ||
		!FMath::IsFinite(LotData.MassKg) ||
		!FMath::IsFinite(LotData.VolumeLiters) ||
		!FMath::IsFinite(LotData.TemperatureK) ||
		!FMath::IsFinite(LotData.DensityKgPerL))
	{
		OutQuarantineReason = TEXT("Non-finite numeric value (NaN or Inf) detected in chemical lot");
		LotData.bIsQuarantined = true;
		LotData.QuarantineReason = OutQuarantineReason;
		return false;
	}

	// 2. Negative checks
	if (LotData.Moles < 0.0 || LotData.MassKg < 0.0 || LotData.VolumeLiters < 0.0)
	{
		OutQuarantineReason = TEXT("Negative moles, mass, or volume detected");
		LotData.bIsQuarantined = true;
		LotData.QuarantineReason = OutQuarantineReason;
		return false;
	}

	// 3. Definition ID
	if (LotData.ChemicalId.IsEmpty())
	{
		OutQuarantineReason = TEXT("Missing chemical definition ID");
		LotData.bIsQuarantined = true;
		LotData.QuarantineReason = OutQuarantineReason;
		return false;
	}

	// 4. Zero or negative density check (AC 38)
	if (LotData.DensityKgPerL < 0.0)
	{
		OutQuarantineReason = TEXT("Invalid negative density");
		LotData.bIsQuarantined = true;
		LotData.QuarantineReason = OutQuarantineReason;
		return false;
	}

	// 5. Missing volume deduction / quarantine (AC 36, AC 37)
	if (LotData.VolumeLiters <= 1e-9)
	{
		if (LotData.MassKg > 1e-9 && LotData.DensityKgPerL > 1e-6)
		{
			// Derived volume V = m / rho
			LotData.VolumeLiters = LotData.MassKg / LotData.DensityKgPerL;
		}
		else
		{
			OutQuarantineReason = TEXT("Missing volume with invalid/absent density; quarantined");
			LotData.bIsQuarantined = true;
			LotData.QuarantineReason = OutQuarantineReason;
			return false;
		}
	}

	LotData.bIsQuarantined = false;
	LotData.QuarantineReason.Empty();
	return true;
}

bool FInventoryPersistenceValidator::ValidateAndSanitizeSlot(FInventorySlotSaveData& SlotData, FString& OutQuarantineReason)
{
	// 1. Instance GUID
	if (!SlotData.ItemInstanceId.IsValid())
	{
		OutQuarantineReason = TEXT("Invalid item instance GUID");
		SlotData.bIsQuarantined = true;
		SlotData.QuarantineReason = OutQuarantineReason;
		return false;
	}

	// 2. Definition ID
	if (SlotData.ItemDefinitionId.IsEmpty())
	{
		OutQuarantineReason = TEXT("Missing item definition ID");
		SlotData.bIsQuarantined = true;
		SlotData.QuarantineReason = OutQuarantineReason;
		return false;
	}

	// 3. Numeric validity
	if (!FMath::IsFinite(SlotData.TareMassKg) || SlotData.TareMassKg < 0.0 ||
		!FMath::IsFinite(SlotData.ContainerVolumeCapacityLiters) || SlotData.ContainerVolumeCapacityLiters < 0.0 ||
		!FMath::IsFinite(SlotData.ContainerDisplacementVolumeLiters) || SlotData.ContainerDisplacementVolumeLiters < 0.0 ||
		!FMath::IsFinite(SlotData.ContainerDisplacementMassKg) || SlotData.ContainerDisplacementMassKg < 0.0)
	{
		OutQuarantineReason = TEXT("Non-finite or negative tare/displacement properties");
		SlotData.bIsQuarantined = true;
		SlotData.QuarantineReason = OutQuarantineReason;
		return false;
	}

	// 4. Validate contained chemicals
	for (FInventoryChemicalLotSaveData& Lot : SlotData.ContainedChemicals)
	{
		FString LotReason;
		if (!ValidateAndSanitizeLot(Lot, LotReason))
		{
			OutQuarantineReason = FString::Printf(TEXT("Contained chemical lot corrupted: %s"), *LotReason);
			SlotData.bIsQuarantined = true;
			SlotData.QuarantineReason = OutQuarantineReason;
			return false;
		}
	}

	SlotData.bIsQuarantined = false;
	SlotData.QuarantineReason.Empty();
	return true;
}
