// Copyright Epic Games, Inc. All Rights Reserved.

#include "Inventory/LabcraftInventoryComponent.h"

ULabcraftInventoryComponent::ULabcraftInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	InitializeCapacity(20, 50.0, 25.0);
}

void ULabcraftInventoryComponent::InitializeCapacity(int32 InMaxSlots, double InMaxMassKg, double InMaxVolumeLiters)
{
	CapacityProfile.MaxEquipmentSlots = FMath::Max(1, InMaxSlots);
	CapacityProfile.MaxMassCapacityKg = FMath::Max(0.1, InMaxMassKg);
	CapacityProfile.MaxVolumeCapacityLiters = FMath::Max(0.1, InMaxVolumeLiters);
	UpdateOverCapacityState();
}

void ULabcraftInventoryComponent::SetCapacityProfile(const FCapacityProfile& NewProfile)
{
	CapacityProfile = NewProfile;
	// AC 6: Reducing a capacity profile below current usage flags inventory as over-capacity
	// without auto-discarding existing items.
	UpdateOverCapacityState();
}

int32 ULabcraftInventoryComponent::GetUsedSlots() const
{
	int32 Used = 0;
	for (const FInventoryEquipmentItem& Item : EquipmentItems)
	{
		Used += FMath::Max(1, Item.SlotCost);
	}
	return Used;
}

int32 ULabcraftInventoryComponent::GetRemainingSlots() const
{
	return FMath::Max(0, GetTotalSlots() - GetUsedSlots());
}

double ULabcraftInventoryComponent::CalculateEquipmentMass() const
{
	double TotalTare = 0.0;
	for (const FInventoryEquipmentItem& Item : EquipmentItems)
	{
		TotalTare += Item.TareMassKg;
	}
	return TotalTare;
}

double ULabcraftInventoryComponent::CalculateContainerDisplacementMass() const
{
	double TotalDisplacement = 0.0;
	for (const FInventoryEquipmentItem& Item : EquipmentItems)
	{
		TotalDisplacement += Item.ContainerDisplacementMassKg;
	}
	return TotalDisplacement;
}

double ULabcraftInventoryComponent::CalculateChemicalMass() const
{
	double TotalChem = 0.0;
	// Chemical payloads inside equipment containers
	for (const FInventoryEquipmentItem& Item : EquipmentItems)
	{
		TotalChem += Item.GetChemicalMassKg();
	}
	// Standalone chemical reagent lots (consume 0 equipment slots)
	for (const FInventoryChemicalLot& Lot : StandaloneChemicals)
	{
		TotalChem += Lot.MassKg;
	}
	return TotalChem;
}

double ULabcraftInventoryComponent::CalculateCarriedMass() const
{
	// AC 5: M_total = M_equip + M_containers + M_chemicals
	return CalculateEquipmentMass() + CalculateContainerDisplacementMass() + CalculateChemicalMass();
}

bool ULabcraftInventoryComponent::IsOverCapacity() const
{
	constexpr double Epsilon = 1e-6;
	const bool bSlotExceeded = GetUsedSlots() > GetTotalSlots();
	const bool bMassExceeded = CalculateCarriedMass() > (CapacityProfile.MaxMassCapacityKg + Epsilon);
	return bSlotExceeded || bMassExceeded || bIsOverCapacity;
}

void ULabcraftInventoryComponent::UpdateOverCapacityState()
{
	constexpr double Epsilon = 1e-6;
	const bool bSlotExceeded = GetUsedSlots() > GetTotalSlots();
	const bool bMassExceeded = CalculateCarriedMass() > (CapacityProfile.MaxMassCapacityKg + Epsilon);
	bIsOverCapacity = bSlotExceeded || bMassExceeded;
}

bool ULabcraftInventoryComponent::CanAcceptItem(const FInventoryEquipmentItem& Item) const
{
	// AC 7: Over-capacity inventory rejects inbound additions
	if (IsOverCapacity())
	{
		return false;
	}

	const int32 RequiredSlots = FMath::Max(1, Item.SlotCost);

	// AC 2 & AC 3: Rejects if insufficient slots; no partial acceptance permitted
	if (GetRemainingSlots() < RequiredSlots)
	{
		return false;
	}

	// Mass capacity check
	constexpr double Epsilon = 1e-6;
	const double NewTotalMass = CalculateCarriedMass() + Item.GetTotalItemMassKg();
	if (NewTotalMass > (CapacityProfile.MaxMassCapacityKg + Epsilon))
	{
		return false;
	}

	return true;
}

bool ULabcraftInventoryComponent::TryAddEquipmentItem(const FInventoryEquipmentItem& Item)
{
	if (!CanAcceptItem(Item))
	{
		return false;
	}

	EquipmentItems.Add(Item);
	UpdateOverCapacityState();
	return true;
}

bool ULabcraftInventoryComponent::TryRemoveEquipmentItem(const FGuid& ItemInstanceId, FInventoryEquipmentItem& OutRemovedItem)
{
	for (int32 Index = 0; Index < EquipmentItems.Num(); ++Index)
	{
		if (EquipmentItems[Index].ItemInstanceId == ItemInstanceId)
		{
			// AC 9: Equipment in InUse state rejects transfer, stacking, repair, or discard attempts.
			if (EquipmentItems[Index].LocationState == EEquipmentLocationState::InUse)
			{
				return false;
			}

			OutRemovedItem = EquipmentItems[Index];
			EquipmentItems.RemoveAt(Index);
			UpdateOverCapacityState();
			return true;
		}
	}
	return false;
}

bool ULabcraftInventoryComponent::AddChemicalReagent(const FInventoryChemicalLot& ChemicalLot)
{
	// AC 4: Stored chemical reagents contribute zero equipment slot consumption
	if (IsOverCapacity())
	{
		return false;
	}

	constexpr double Epsilon = 1e-6;
	if (CalculateCarriedMass() + ChemicalLot.MassKg > (CapacityProfile.MaxMassCapacityKg + Epsilon))
	{
		return false;
	}

	StandaloneChemicals.Add(ChemicalLot);
	UpdateOverCapacityState();
	return true;
}

bool ULabcraftInventoryComponent::TransitionEquipmentLocation(const FGuid& ItemInstanceId, EEquipmentLocationState NewState)
{
	FInventoryEquipmentItem* Item = FindItemMutable(ItemInstanceId);
	if (!Item)
	{
		return false;
	}

	// AC 9: Equipment already InUse cannot be transferred (Stored) directly without ending use first
	if (Item->LocationState == EEquipmentLocationState::InUse)
	{
		if (NewState == EEquipmentLocationState::Stored)
		{
			return false;
		}
	}

	// AC 8: State rules enforcement
	// Broken equipment cannot be equipped, installed, or used
	if (Item->IntegrityState == EEquipmentIntegrityState::Broken)
	{
		if (NewState == EEquipmentLocationState::Equipped ||
			NewState == EEquipmentLocationState::Installed ||
			NewState == EEquipmentLocationState::InUse)
		{
			return false;
		}
	}

	// Entering InUse requires passing all operational gates
	if (NewState == EEquipmentLocationState::InUse)
	{
		// Contaminated equipment rejects use until cleaned
		if (Item->ContaminationState == EEquipmentContaminationState::Contaminated)
		{
			return false;
		}

		// Damaged equipment requires explicit permission
		if (Item->IntegrityState == EEquipmentIntegrityState::Damaged && !Item->bAllowsDamagedOperation)
		{
			return false;
		}
	}

	Item->LocationState = NewState;
	return true;
}

bool ULabcraftInventoryComponent::TransitionEquipmentIntegrity(const FGuid& ItemInstanceId, EEquipmentIntegrityState NewState)
{
	FInventoryEquipmentItem* Item = FindItemMutable(ItemInstanceId);
	if (!Item)
	{
		return false;
	}

	// AC 9: Equipment in InUse state rejects repair
	if (Item->LocationState == EEquipmentLocationState::InUse)
	{
		return false;
	}

	Item->IntegrityState = NewState;
	return true;
}

bool ULabcraftInventoryComponent::TransitionEquipmentContamination(const FGuid& ItemInstanceId, EEquipmentContaminationState NewState)
{
	FInventoryEquipmentItem* Item = FindItemMutable(ItemInstanceId);
	if (!Item)
	{
		return false;
	}

	Item->ContaminationState = NewState;
	return true;
}

const FInventoryEquipmentItem* ULabcraftInventoryComponent::FindItem(const FGuid& ItemInstanceId) const
{
	for (const FInventoryEquipmentItem& Item : EquipmentItems)
	{
		if (Item.ItemInstanceId == ItemInstanceId)
		{
			return &Item;
		}
	}
	return nullptr;
}

FInventoryEquipmentItem* ULabcraftInventoryComponent::FindItemMutable(const FGuid& ItemInstanceId)
{
	for (FInventoryEquipmentItem& Item : EquipmentItems)
	{
		if (Item.ItemInstanceId == ItemInstanceId)
		{
			return &Item;
		}
	}
	return nullptr;
}
