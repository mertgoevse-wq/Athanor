// Copyright Epic Games, Inc. All Rights Reserved.

#include "Inventory/LabcraftInventoryComponent.h"
#include "Inventory/ChemicalDensityHelper.h"
#include "Inventory/InventorySaveInterface.h"

ULabcraftInventoryComponent::ULabcraftInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	InitializeCapacity(20, 50.0, 25.0);
	EquipmentTier = 1;
	UpdateEncumbranceState();
}

void ULabcraftInventoryComponent::InitializeCapacity(int32 InMaxSlots, double InMaxMassKg, double InMaxVolumeLiters)
{
	CapacityProfile.MaxEquipmentSlots = FMath::Max(1, InMaxSlots);
	CapacityProfile.MaxMassCapacityKg = FMath::Max(0.1, InMaxMassKg);
	CapacityProfile.MaxVolumeCapacityLiters = FMath::Max(0.1, InMaxVolumeLiters);
	UpdateOverCapacityState();
	UpdateEncumbranceState();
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

double ULabcraftInventoryComponent::CalculateChemicalVolume() const
{
	double TotalVol = 0.0;
	for (const FInventoryEquipmentItem& Item : EquipmentItems)
	{
		TotalVol += Item.GetChemicalVolumeLiters();
	}
	for (const FInventoryChemicalLot& Lot : StandaloneChemicals)
	{
		TotalVol += Lot.VolumeLiters;
	}
	return TotalVol;
}

double ULabcraftInventoryComponent::CalculateContainerDisplacementVolume() const
{
	double TotalDisp = 0.0;
	for (const FInventoryEquipmentItem& Item : EquipmentItems)
	{
		TotalDisp += Item.ContainerDisplacementVolumeLiters;
	}
	return TotalDisp;
}

double ULabcraftInventoryComponent::CalculateTotalOccupiedVolume() const
{
	return CalculateChemicalVolume() + CalculateContainerDisplacementVolume();
}

bool ULabcraftInventoryComponent::CanAcceptVolume(double AdditionalVolumeLiters) const
{
	if (AdditionalVolumeLiters < 0.0)
	{
		return false;
	}
	constexpr double Epsilon = 1e-6;
	const double ProjectedVolume = CalculateTotalOccupiedVolume() + AdditionalVolumeLiters;
	return ProjectedVolume <= (CapacityProfile.MaxVolumeCapacityLiters + Epsilon);
}

void ULabcraftInventoryComponent::CheckCapacityOverflows(
	int32& OutSlotOverflow,
	double& OutMassOverflowKg,
	double& OutVolumeOverflowLiters) const
{
	OutSlotOverflow = FMath::Max(0, GetUsedSlots() - GetTotalSlots());
	OutMassOverflowKg = FMath::Max(0.0, CalculateCarriedMass() - CapacityProfile.MaxMassCapacityKg);
	OutVolumeOverflowLiters = FMath::Max(0.0, CalculateTotalOccupiedVolume() - CapacityProfile.MaxVolumeCapacityLiters);
}

bool ULabcraftInventoryComponent::IsOverCapacity() const
{
	constexpr double Epsilon = 1e-6;
	const bool bSlotExceeded = GetUsedSlots() > GetTotalSlots();
	const bool bMassExceeded = CalculateCarriedMass() > (CapacityProfile.MaxMassCapacityKg + Epsilon);
	const bool bVolumeExceeded = CalculateTotalOccupiedVolume() > (CapacityProfile.MaxVolumeCapacityLiters + Epsilon);
	return bSlotExceeded || bMassExceeded || bVolumeExceeded || bIsOverCapacity;
}

void ULabcraftInventoryComponent::UpdateOverCapacityState()
{
	constexpr double Epsilon = 1e-6;
	const bool bSlotExceeded = GetUsedSlots() > GetTotalSlots();
	const bool bMassExceeded = CalculateCarriedMass() > (CapacityProfile.MaxMassCapacityKg + Epsilon);
	const bool bVolumeExceeded = CalculateTotalOccupiedVolume() > (CapacityProfile.MaxVolumeCapacityLiters + Epsilon);
	bIsOverCapacity = bSlotExceeded || bMassExceeded || bVolumeExceeded;
}

bool ULabcraftInventoryComponent::CanAcceptItem(const FInventoryEquipmentItem& Item) const
{
	// AC 7: Over-capacity inventory rejects inbound additions
	if (IsOverCapacity())
	{
		return false;
	}

	// AC 40 / Edge Case 35: Non-finite verification
	if (!FMath::IsFinite(Item.TareMassKg) || !FMath::IsFinite(Item.ContainerVolumeCapacityLiters) ||
		!FMath::IsFinite(Item.ContainerDisplacementMassKg) || !FMath::IsFinite(Item.ContainerDisplacementVolumeLiters))
	{
		return false;
	}
	for (const FInventoryChemicalLot& Lot : Item.ContainedChemicals)
	{
		if (!FMath::IsFinite(Lot.Moles) || !FMath::IsFinite(Lot.MassKg) ||
			!FMath::IsFinite(Lot.VolumeLiters) || !FMath::IsFinite(Lot.TemperatureK))
		{
			return false;
		}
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

	// Volume capacity check
	const double NewTotalVolume = CalculateTotalOccupiedVolume() + Item.GetTotalOccupiedVolumeLiters();
	if (NewTotalVolume > (CapacityProfile.MaxVolumeCapacityLiters + Epsilon))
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
	UpdateEncumbranceState();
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
			UpdateEncumbranceState();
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

	// AC 40 / Edge Case 35: Reject non-finite numbers (NaN, infinity)
	if (!FMath::IsFinite(ChemicalLot.Moles) || !FMath::IsFinite(ChemicalLot.MassKg) ||
		!FMath::IsFinite(ChemicalLot.VolumeLiters) || !FMath::IsFinite(ChemicalLot.TemperatureK))
	{
		return false;
	}

	if (ChemicalLot.MassKg < 0.0 || ChemicalLot.VolumeLiters < 0.0)
	{
		return false;
	}

	constexpr double Epsilon = 1e-6;
	if (CalculateCarriedMass() + ChemicalLot.MassKg > (CapacityProfile.MaxMassCapacityKg + Epsilon))
	{
		return false;
	}

	if (CalculateTotalOccupiedVolume() + ChemicalLot.VolumeLiters > (CapacityProfile.MaxVolumeCapacityLiters + Epsilon))
	{
		return false;
	}

	StandaloneChemicals.Add(ChemicalLot);
	UpdateOverCapacityState();
	UpdateEncumbranceState();
	return true;
}
	}

	constexpr double Epsilon = 1e-6;
	if (CalculateCarriedMass() + ChemicalLot.MassKg > (CapacityProfile.MaxMassCapacityKg + Epsilon))
	{
		return false;
	}

	if (CalculateTotalOccupiedVolume() + ChemicalLot.VolumeLiters > (CapacityProfile.MaxVolumeCapacityLiters + Epsilon))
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

// --- Story 003: Two-Phase Reagent Transfer Transaction Protocol (ADR-0003) ---

double ULabcraftInventoryComponent::GetUnreservedChemicalMoles(const FString& ChemicalId) const
{
	double TotalMoles = 0.0;
	for (const FInventoryChemicalLot& Lot : StandaloneChemicals)
	{
		if (Lot.ChemicalId == ChemicalId)
		{
			TotalMoles += Lot.Moles;
		}
	}
	for (const FInventoryEquipmentItem& Item : EquipmentItems)
	{
		for (const FInventoryChemicalLot& Lot : Item.ContainedChemicals)
		{
			if (Lot.ChemicalId == ChemicalId)
			{
				TotalMoles += Lot.Moles;
			}
		}
	}

	double PendingReserved = 0.0;
	for (const auto& Kvp : ActiveReservations)
	{
		if (Kvp.Value.Status == EChemicalTransferStatus::Pending)
		{
			if (const double* FoundMoles = Kvp.Value.ReservedMoles.Find(ChemicalId))
			{
				PendingReserved += *FoundMoles;
			}
		}
	}

	return FMath::Max(0.0, TotalMoles - PendingReserved);
}

double ULabcraftInventoryComponent::GetUnreservedChemicalMassKg(const FString& ChemicalId) const
{
	double TotalMass = 0.0;
	double TotalMoles = 0.0;
	for (const FInventoryChemicalLot& Lot : StandaloneChemicals)
	{
		if (Lot.ChemicalId == ChemicalId)
		{
			TotalMass += Lot.MassKg;
			TotalMoles += Lot.Moles;
		}
	}
	for (const FInventoryEquipmentItem& Item : EquipmentItems)
	{
		for (const FInventoryChemicalLot& Lot : Item.ContainedChemicals)
		{
			if (Lot.ChemicalId == ChemicalId)
			{
				TotalMass += Lot.MassKg;
				TotalMoles += Lot.Moles;
			}
		}
	}

	if (TotalMoles <= 1e-9)
	{
		return 0.0;
	}

	const double UnreservedMoles = GetUnreservedChemicalMoles(ChemicalId);
	return TotalMass * (UnreservedMoles / TotalMoles);
}

const FChemicalTransferReservation* ULabcraftInventoryComponent::FindActiveReservation(const FGuid& ReservationId) const
{
	return ActiveReservations.Find(ReservationId);
}

bool ULabcraftInventoryComponent::IsReservationActive(const FGuid& ReservationId) const
{
	if (const FChemicalTransferReservation* Res = ActiveReservations.Find(ReservationId))
	{
		return Res->Status == EChemicalTransferStatus::Pending;
	}
	return false;
}

bool ULabcraftInventoryComponent::ReserveChemicalTransfer(UPARAM(ref) FChemicalTransferReservation& Reservation)
{
	if (!Reservation.ReservationId.IsValid())
	{
		Reservation.ReservationId = FGuid::NewGuid();
	}

	// Idempotency check: already finalized
	if (FinalizedTransactions.Contains(Reservation.ReservationId))
	{
		return false;
	}

	// Already active reservation with same token returns true idempotently
	if (ActiveReservations.Contains(Reservation.ReservationId))
	{
		Reservation = ActiveReservations[Reservation.ReservationId];
		return true;
	}

	if (Reservation.ReservedMoles.Num() == 0)
	{
		return false;
	}

	// AC 40 / Edge Case 35: Reject non-finite numbers (NaN, infinity)
	if (!FMath::IsFinite(Reservation.ReservedMassKg) || !FMath::IsFinite(Reservation.ReservedVolumeLiters))
	{
		return false;
	}
	for (const auto& Kvp : Reservation.ReservedMoles)
	{
		if (!FMath::IsFinite(Kvp.Value) || Kvp.Value < 0.0)
		{
			return false;
		}
	}

	// 1. Validate Source Molar Availability (AC 1, AC 2)
	if (Reservation.SourceContainerId.IsValid())
	{
		const FInventoryEquipmentItem* SourceItem = FindItem(Reservation.SourceContainerId);
		if (!SourceItem)
		{
			return false;
		}

		for (const auto& Kvp : Reservation.ReservedMoles)
		{
			const FString& ChemId = Kvp.Key;
			const double RequestedMoles = Kvp.Value;
			if (RequestedMoles <= 0.0)
			{
				continue;
			}

			double ContainerMoles = 0.0;
			for (const FInventoryChemicalLot& Lot : SourceItem->ContainedChemicals)
			{
				if (Lot.ChemicalId == ChemId)
				{
					ContainerMoles += Lot.Moles;
				}
			}

			// Sum active pending reservations on this specific container
			double PendingContainerReserved = 0.0;
			for (const auto& ResKvp : ActiveReservations)
			{
				if (ResKvp.Value.Status == EChemicalTransferStatus::Pending &&
					ResKvp.Value.SourceContainerId == Reservation.SourceContainerId)
				{
					if (const double* Found = ResKvp.Value.ReservedMoles.Find(ChemId))
					{
						PendingContainerReserved += *Found;
					}
				}
			}

			if ((ContainerMoles - PendingContainerReserved) < (RequestedMoles - 1e-9))
			{
				// Overdraft detected: reject reservation atomically (AC 2)
				return false;
			}
		}
	}
	else
	{
		// Standalone / component-level source
		for (const auto& Kvp : Reservation.ReservedMoles)
		{
			const FString& ChemId = Kvp.Key;
			const double RequestedMoles = Kvp.Value;
			if (RequestedMoles <= 0.0)
			{
				continue;
			}

			const double Available = GetUnreservedChemicalMoles(ChemId);
			if (Available < (RequestedMoles - 1e-9))
			{
				return false;
			}
		}
	}

	// Populate mass and volume metrics if not explicitly set
	if (Reservation.ReservedMassKg <= 0.0 || Reservation.ReservedVolumeLiters <= 0.0)
	{
		double CalcMass = 0.0;
		double CalcVol = 0.0;

		auto ExtractMetrics = [&](const TArray<FInventoryChemicalLot>& Lots)
		{
			for (const auto& Kvp : Reservation.ReservedMoles)
			{
				const FString& ChemId = Kvp.Key;
				const double ReqM = Kvp.Value;
				for (const FInventoryChemicalLot& Lot : Lots)
				{
					if (Lot.ChemicalId == ChemId && Lot.Moles > 1e-9)
					{
						const double Frac = FMath::Clamp(ReqM / Lot.Moles, 0.0, 1.0);
						CalcMass += Lot.MassKg * Frac;
						CalcVol += Lot.VolumeLiters * Frac;
					}
				}
			}
		};

		if (Reservation.SourceContainerId.IsValid())
		{
			if (const FInventoryEquipmentItem* Src = FindItem(Reservation.SourceContainerId))
			{
				ExtractMetrics(Src->ContainedChemicals);
			}
		}
		else
		{
			ExtractMetrics(StandaloneChemicals);
		}

		if (Reservation.ReservedMassKg <= 0.0)
		{
			Reservation.ReservedMassKg = CalcMass;
		}
		if (Reservation.ReservedVolumeLiters <= 0.0)
		{
			Reservation.ReservedVolumeLiters = CalcVol;
		}
	}

	// 2. Validate Target Volume / Capacity (AC 1, AC 7)
	if (Reservation.TargetContainerId.IsValid())
	{
		const FInventoryEquipmentItem* TargetItem = FindItem(Reservation.TargetContainerId);
		if (TargetItem)
		{
			const double CurrentVol = TargetItem->GetChemicalVolumeLiters();
			const double MaxVol = TargetItem->ContainerVolumeCapacityLiters;
			const double AvailVol = FMath::Max(0.0, MaxVol - CurrentVol);

			double PendingTargetIncomingVol = 0.0;
			for (const auto& ResKvp : ActiveReservations)
			{
				if (ResKvp.Value.Status == EChemicalTransferStatus::Pending &&
					ResKvp.Value.TargetContainerId == Reservation.TargetContainerId)
				{
					PendingTargetIncomingVol += ResKvp.Value.ReservedVolumeLiters;
				}
			}

			if ((Reservation.ReservedVolumeLiters + PendingTargetIncomingVol) > (AvailVol + 1e-6))
			{
				// Target capacity exceeded.
				// If NeverDiscard or hazardous/regulated/quest-bound: block reservation immediately (AC 7)
				if (Reservation.DisposalPolicy == EExcessDisposalPolicy::NeverDiscard ||
					Reservation.bIsHazardous || Reservation.bIsRegulated || Reservation.bIsQuestBound)
				{
					return false;
				}
			}
		}
	}

	Reservation.Status = EChemicalTransferStatus::Pending;
	ActiveReservations.Add(Reservation.ReservationId, Reservation);
	return true;
}

bool ULabcraftInventoryComponent::CommitChemicalTransfer(
	const FGuid& ReservationId,
	double ConsumedFraction,
	FChemicalTransferResult& OutResult,
	ULabcraftInventoryComponent* DestinationInventory)
{
	OutResult.ReservationId = ReservationId;
	OutResult.bSuccess = false;
	OutResult.TransferredMassKg = 0.0;
	OutResult.TransferredVolumeLiters = 0.0;
	OutResult.ExcessRoutedToWasteVolumeLiters = 0.0;
	OutResult.ExcessDiscardedVolumeLiters = 0.0;

	// Check Idempotency (AC 3)
	if (const EChemicalTransferStatus* FinalStatus = FinalizedTransactions.Find(ReservationId))
	{
		if (*FinalStatus == EChemicalTransferStatus::Committed)
		{
			OutResult.bSuccess = true;
			OutResult.Message = TEXT("Idempotent commit: transaction was already committed");
			return true;
		}
		OutResult.Message = TEXT("Transaction was previously finalized in non-committed state");
		return false;
	}

	FChemicalTransferReservation* ResPtr = ActiveReservations.Find(ReservationId);
	if (!ResPtr)
	{
		OutResult.Message = TEXT("Reservation not found in active reservations");
		return false;
	}

	if (ResPtr->Status != EChemicalTransferStatus::Pending)
	{
		OutResult.Message = TEXT("Reservation is not in Pending state");
		return false;
	}

	FChemicalTransferReservation Reservation = *ResPtr;
	ConsumedFraction = FMath::Clamp(ConsumedFraction, 0.0, 1.0);

	ULabcraftInventoryComponent* DestComp = DestinationInventory ? DestinationInventory : this;

	// Destination capacity check & overflow handling (AC 5, AC 6, AC 7)
	double AcceptedVol = Reservation.ReservedVolumeLiters * ConsumedFraction;
	double OverflowVol = 0.0;

	if (Reservation.TargetContainerId.IsValid())
	{
		FInventoryEquipmentItem* TargetItem = DestComp->FindItemMutable(Reservation.TargetContainerId);
		if (TargetItem)
		{
			const double CurrentVol = TargetItem->GetChemicalVolumeLiters();
			const double MaxVol = TargetItem->ContainerVolumeCapacityLiters;
			const double AvailVol = FMath::Max(0.0, MaxVol - CurrentVol);

			if (AcceptedVol > (AvailVol + 1e-6))
			{
				OverflowVol = AcceptedVol - AvailVol;
				AcceptedVol = AvailVol;

				// AC 7: Hazardous, regulated, quest-bound, or NeverDiscard reagents must never be auto-discarded
				if (Reservation.DisposalPolicy == EExcessDisposalPolicy::NeverDiscard ||
					Reservation.bIsHazardous || Reservation.bIsRegulated || Reservation.bIsQuestBound)
				{
					if (Reservation.DisposalPolicy == EExcessDisposalPolicy::RouteToWaste && Reservation.WasteContainerId.IsValid())
					{
						OutResult.ExcessRoutedToWasteVolumeLiters = OverflowVol;
					}
					else
					{
						OutResult.Message = TEXT("Target container overflow blocked by safety / NeverDiscard policy");
						return false;
					}
				}
				else if (Reservation.DisposalPolicy == EExcessDisposalPolicy::RouteToWaste)
				{
					// AC 5: Route to waste without corrupting accepted inventory
					OutResult.ExcessRoutedToWasteVolumeLiters = OverflowVol;
				}
				else if (Reservation.DisposalPolicy == EExcessDisposalPolicy::AllowLoss && Reservation.CanAutoDiscard())
				{
					// AC 6: Uncontained non-hazardous excess discarded and reported
					OutResult.ExcessDiscardedVolumeLiters = OverflowVol;
				}
				else
				{
					OutResult.Message = TEXT("Target container overflow has no valid disposal route");
					return false;
				}
			}
		}
	}

	// 1. Deduct consumed fraction from Source (AC 3)
	auto DeductFromLots = [&](TArray<FInventoryChemicalLot>& Lots)
	{
		for (const auto& Kvp : Reservation.ReservedMoles)
		{
			const FString& ChemId = Kvp.Key;
			double MolesToDeduct = Kvp.Value * ConsumedFraction;

			for (FInventoryChemicalLot& Lot : Lots)
			{
				if (Lot.ChemicalId == ChemId && Lot.Moles > 1e-9 && MolesToDeduct > 1e-9)
				{
					const double DeductM = FMath::Min(Lot.Moles, MolesToDeduct);
					const double DeductFrac = DeductM / Lot.Moles;
					const double DeductMass = Lot.MassKg * DeductFrac;
					const double DeductVol = Lot.VolumeLiters * DeductFrac;

					Lot.Moles -= DeductM;
					Lot.MassKg -= DeductMass;
					Lot.VolumeLiters -= DeductVol;
					MolesToDeduct -= DeductM;
				}
			}
		}
		Lots.RemoveAll([](const FInventoryChemicalLot& Lot) { return Lot.Moles <= 1e-9; });
	};

	if (Reservation.SourceContainerId.IsValid())
	{
		FInventoryEquipmentItem* SourceItem = FindItemMutable(Reservation.SourceContainerId);
		if (!SourceItem)
		{
			OutResult.Message = TEXT("Source container missing during commit");
			return false;
		}
		DeductFromLots(SourceItem->ContainedChemicals);
	}
	else
	{
		DeductFromLots(StandaloneChemicals);
	}

	// 2. Deposit accepted fraction to Target (AC 3, AC 5)
	if (Reservation.TargetContainerId.IsValid())
	{
		FInventoryEquipmentItem* TargetItem = DestComp->FindItemMutable(Reservation.TargetContainerId);
		if (TargetItem && AcceptedVol > 1e-9)
		{
			const double AcceptanceRatio = (Reservation.ReservedVolumeLiters * ConsumedFraction > 1e-9)
				? (AcceptedVol / (Reservation.ReservedVolumeLiters * ConsumedFraction))
				: 1.0;

			for (const auto& Kvp : Reservation.ReservedMoles)
			{
				const FString& ChemId = Kvp.Key;
				const double MolesToDeposit = Kvp.Value * ConsumedFraction * AcceptanceRatio;
				if (MolesToDeposit <= 1e-9)
				{
					continue;
				}

				FInventoryChemicalLot NewLot;
				NewLot.ChemicalId = ChemId;
				NewLot.ChemicalName = ChemId;
				NewLot.Moles = MolesToDeposit;
				NewLot.MassKg = (Reservation.ReservedMassKg * ConsumedFraction * AcceptanceRatio) / Reservation.ReservedMoles.Num();
				NewLot.VolumeLiters = AcceptedVol / Reservation.ReservedMoles.Num();
				NewLot.TemperatureK = 293.15;

				TargetItem->ContainedChemicals.Add(NewLot);
			}
		}
	}
	else if (DestComp)
	{
		for (const auto& Kvp : Reservation.ReservedMoles)
		{
			const FString& ChemId = Kvp.Key;
			const double MolesToDeposit = Kvp.Value * ConsumedFraction;
			if (MolesToDeposit <= 1e-9)
			{
				continue;
			}

			FInventoryChemicalLot NewLot;
			NewLot.ChemicalId = ChemId;
			NewLot.ChemicalName = ChemId;
			NewLot.Moles = MolesToDeposit;
			NewLot.MassKg = (Reservation.ReservedMassKg * ConsumedFraction) / Reservation.ReservedMoles.Num();
			NewLot.VolumeLiters = (Reservation.ReservedVolumeLiters * ConsumedFraction) / Reservation.ReservedMoles.Num();
			NewLot.TemperatureK = 293.15;

			DestComp->AddChemicalReagent(NewLot);
		}
	}

	OutResult.TransferredMassKg = Reservation.ReservedMassKg * ConsumedFraction;
	OutResult.TransferredVolumeLiters = AcceptedVol;
	OutResult.bSuccess = true;
	OutResult.Message = TEXT("Chemical transfer committed successfully");

	ActiveReservations.Remove(ReservationId);
	FinalizedTransactions.Add(ReservationId, EChemicalTransferStatus::Committed);

	UpdateOverCapacityState();
	UpdateEncumbranceState();
	if (DestComp != this)
	{
		DestComp->UpdateOverCapacityState();
		DestComp->UpdateEncumbranceState();
	}

	return true;
}

bool ULabcraftInventoryComponent::RollbackChemicalTransfer(const FGuid& ReservationId, FChemicalTransferResult& OutResult)
{
	OutResult.ReservationId = ReservationId;
	OutResult.bSuccess = false;
	OutResult.TransferredMassKg = 0.0;
	OutResult.TransferredVolumeLiters = 0.0;
	OutResult.ExcessRoutedToWasteVolumeLiters = 0.0;
	OutResult.ExcessDiscardedVolumeLiters = 0.0;

	// Check Idempotency (AC 4)
	if (const EChemicalTransferStatus* FinalStatus = FinalizedTransactions.Find(ReservationId))
	{
		if (*FinalStatus == EChemicalTransferStatus::RolledBack)
		{
			OutResult.bSuccess = true;
			OutResult.Message = TEXT("Idempotent rollback: transaction was already rolled back");
			return true;
		}
		OutResult.Message = TEXT("Transaction was previously finalized in non-rolledback state");
		return false;
	}

	FChemicalTransferReservation* ResPtr = ActiveReservations.Find(ReservationId);
	if (!ResPtr)
	{
		OutResult.Message = TEXT("Reservation not found in active reservations");
		return false;
	}

	// Releasing reservation token unlocks 100% of reserved moles back to source with zero molar loss (AC 4)
	ActiveReservations.Remove(ReservationId);
	FinalizedTransactions.Add(ReservationId, EChemicalTransferStatus::RolledBack);

	OutResult.bSuccess = true;
	OutResult.Message = TEXT("Reservation rolled back successfully with zero molar loss");
	return true;
}

// --- Story 004: Encumbrance, Persistence & Decoupled GAS Hazard Triggers ---

void ULabcraftInventoryComponent::SetEquipmentTier(int32 InTier)
{
	EquipmentTier = FMath::Clamp(InTier, 1, 4);
	UpdateEncumbranceState();
}

double ULabcraftInventoryComponent::GetCarryMassLimitKg() const
{
	return BaseCarryMassKg + (FMath::Max(1, EquipmentTier) - 1) * TierMassIncrementKg;
}

double ULabcraftInventoryComponent::GetEffectiveMoveSpeedMultiplier() const
{
	if (bIsOverburdened)
	{
		return FMath::Clamp(1.0 - (OverburdenedMovePenaltyPercent / 100.0), 0.0, 1.0);
	}
	if (bIsEncumbered)
	{
		return FMath::Clamp(1.0 - (EncumbranceMovePenaltyPercent / 100.0), 0.0, 1.0);
	}
	return 1.0;
}

void ULabcraftInventoryComponent::UpdateEncumbranceState()
{
	const double TotalMass = CalculateCarriedMass();
	const double CarryLimit = GetCarryMassLimitKg();
	const double OverburdenLimit = CarryLimit * 1.5;

	constexpr double SafeTol = 1e-6;
	const bool bNewEncumbered = (TotalMass > (CarryLimit + SafeTol));
	const bool bNewOverburdened = (TotalMass > (OverburdenLimit + SafeTol));

	if (bNewEncumbered != bIsEncumbered || bNewOverburdened != bIsOverburdened)
	{
		bIsEncumbered = bNewEncumbered;
		bIsOverburdened = bNewOverburdened;
		OnEncumbranceChanged.Broadcast(bIsEncumbered, GetEffectiveMoveSpeedMultiplier(), TotalMass);
	}
}

void ULabcraftInventoryComponent::EvaluateHazardThreshold(
	const FString& ChemicalId,
	double Value,
	double Threshold,
	const FString& GameplayTag)
{
	if (!FMath::IsFinite(Value) || !FMath::IsFinite(Threshold))
	{
		return;
	}

	if (Value >= Threshold)
	{
		if (!ActiveHazardTags.Contains(GameplayTag))
		{
			ActiveHazardTags.Add(GameplayTag);
			OnHazardThresholdCrossed.Broadcast(GameplayTag, true, Value);
		}
	}
	else
	{
		if (ActiveHazardTags.Contains(GameplayTag))
		{
			ActiveHazardTags.Remove(GameplayTag);
			OnHazardThresholdCrossed.Broadcast(GameplayTag, false, Value);
		}
	}
}

void ULabcraftInventoryComponent::ClearHazardTag(const FString& GameplayTag)
{
	if (ActiveHazardTags.Contains(GameplayTag))
	{
		ActiveHazardTags.Remove(GameplayTag);
		OnHazardThresholdCrossed.Broadcast(GameplayTag, false, 0.0);
	}
}

FInventorySaveData ULabcraftInventoryComponent::CreateSaveData() const
{
	FInventorySaveData OutData;
	OutData.SchemaVersion = 1;
	OutData.SaveTimestamp = FDateTime::UtcNow().ToUnixTimestamp();
	OutData.CapacityProfile = CapacityProfile;

	for (const FInventoryEquipmentItem& Item : EquipmentItems)
	{
		FInventorySlotSaveData SlotData;
		SlotData.ItemInstanceId = Item.ItemInstanceId;
		SlotData.ItemDefinitionId = Item.ItemDefinitionId;
		SlotData.DisplayName = Item.DisplayName;
		SlotData.SlotCost = Item.SlotCost;
		SlotData.TareMassKg = Item.TareMassKg;
		SlotData.ContainerDisplacementMassKg = Item.ContainerDisplacementMassKg;
		SlotData.ContainerVolumeCapacityLiters = Item.ContainerVolumeCapacityLiters;
		SlotData.ContainerDisplacementVolumeLiters = Item.ContainerDisplacementVolumeLiters;
		SlotData.LocationState = Item.LocationState;
		SlotData.IntegrityState = Item.IntegrityState;
		SlotData.ContaminationState = Item.ContaminationState;
		SlotData.bAllowsDamagedOperation = Item.bAllowsDamagedOperation;

		for (const FInventoryChemicalLot& Lot : Item.ContainedChemicals)
		{
			FInventoryChemicalLotSaveData LotData;
			LotData.ChemicalId = Lot.ChemicalId;
			LotData.ChemicalName = Lot.ChemicalName;
			LotData.Moles = Lot.Moles;
			LotData.MassKg = Lot.MassKg;
			LotData.VolumeLiters = Lot.VolumeLiters;
			LotData.TemperatureK = Lot.TemperatureK;
			LotData.DensityKgPerL = (Lot.VolumeLiters > 1e-9) ? (Lot.MassKg / Lot.VolumeLiters) : 0.0;
			SlotData.ContainedChemicals.Add(LotData);
		}

		OutData.EquipmentItems.Add(SlotData);
	}

	for (const FInventoryChemicalLot& Lot : StandaloneChemicals)
	{
		FInventoryChemicalLotSaveData LotData;
		LotData.ChemicalId = Lot.ChemicalId;
		LotData.ChemicalName = Lot.ChemicalName;
		LotData.Moles = Lot.Moles;
		LotData.MassKg = Lot.MassKg;
		LotData.VolumeLiters = Lot.VolumeLiters;
		LotData.TemperatureK = Lot.TemperatureK;
		LotData.DensityKgPerL = (Lot.VolumeLiters > 1e-9) ? (Lot.MassKg / Lot.VolumeLiters) : 0.0;
		OutData.StandaloneChemicals.Add(LotData);
	}

	for (const auto& Kvp : ActiveReservations)
	{
		const FChemicalTransferReservation& Res = Kvp.Value;
		FInventoryReservationSaveData ResData;
		ResData.ReservationId = Res.ReservationId;
		ResData.SourceContainerId = Res.SourceContainerId;
		ResData.TargetContainerId = Res.TargetContainerId;
		ResData.ReservedMoles = Res.ReservedMoles;
		ResData.ReservedMassKg = Res.ReservedMassKg;
		ResData.ReservedVolumeLiters = Res.ReservedVolumeLiters;
		ResData.Status = Res.Status;
		ResData.DisposalPolicy = Res.DisposalPolicy;
		ResData.bIsHazardous = Res.bIsHazardous;
		ResData.bIsRegulated = Res.bIsRegulated;
		ResData.bIsQuestBound = Res.bIsQuestBound;
		ResData.WasteContainerId = Res.WasteContainerId;
		OutData.ActiveReservations.Add(ResData);
	}

	OutData.FinalizedTransactions = FinalizedTransactions;

	for (const FInventoryEquipmentItem& QItem : QuarantinedEquipment)
	{
		FInventorySlotSaveData QSlot;
		QSlot.ItemInstanceId = QItem.ItemInstanceId;
		QSlot.ItemDefinitionId = QItem.ItemDefinitionId;
		QSlot.DisplayName = QItem.DisplayName;
		QSlot.bIsQuarantined = true;
		OutData.QuarantinedEquipment.Add(QSlot);
	}

	for (const FInventoryChemicalLot& QChem : QuarantinedChemicals)
	{
		FInventoryChemicalLotSaveData QLot;
		QLot.ChemicalId = QChem.ChemicalId;
		QLot.ChemicalName = QChem.ChemicalName;
		QLot.Moles = QChem.Moles;
		QLot.bIsQuarantined = true;
		OutData.QuarantinedChemicals.Add(QLot);
	}

	return OutData;
}

bool ULabcraftInventoryComponent::LoadFromSaveData(const FInventorySaveData& SaveData)
{
	EquipmentItems.Empty();
	StandaloneChemicals.Empty();
	ActiveReservations.Empty();
	FinalizedTransactions.Empty();
	QuarantinedEquipment.Empty();
	QuarantinedChemicals.Empty();

	CapacityProfile = SaveData.CapacityProfile;

	// Restore equipment
	for (const FInventorySlotSaveData& SlotData : SaveData.EquipmentItems)
	{
		FInventorySlotSaveData CopySlot = SlotData;
		FString QuarantineReason;
		if (!FInventoryPersistenceValidator::ValidateAndSanitizeSlot(CopySlot, QuarantineReason) || CopySlot.bIsQuarantined)
		{
			FInventoryEquipmentItem QItem;
			QItem.ItemInstanceId = CopySlot.ItemInstanceId.IsValid() ? CopySlot.ItemInstanceId : FGuid::NewGuid();
			QItem.ItemDefinitionId = CopySlot.ItemDefinitionId;
			QItem.DisplayName = CopySlot.DisplayName;
			QuarantinedEquipment.Add(QItem);
			continue;
		}

		FInventoryEquipmentItem ValidItem;
		ValidItem.ItemInstanceId = CopySlot.ItemInstanceId;
		ValidItem.ItemDefinitionId = CopySlot.ItemDefinitionId;
		ValidItem.DisplayName = CopySlot.DisplayName;
		ValidItem.SlotCost = CopySlot.SlotCost;
		ValidItem.TareMassKg = CopySlot.TareMassKg;
		ValidItem.ContainerDisplacementMassKg = CopySlot.ContainerDisplacementMassKg;
		ValidItem.ContainerVolumeCapacityLiters = CopySlot.ContainerVolumeCapacityLiters;
		ValidItem.ContainerDisplacementVolumeLiters = CopySlot.ContainerDisplacementVolumeLiters;
		ValidItem.LocationState = CopySlot.LocationState;
		ValidItem.IntegrityState = CopySlot.IntegrityState;
		ValidItem.ContaminationState = CopySlot.ContaminationState;
		ValidItem.bAllowsDamagedOperation = CopySlot.bAllowsDamagedOperation;

		for (const FInventoryChemicalLotSaveData& LotData : CopySlot.ContainedChemicals)
		{
			FInventoryChemicalLot Lot;
			Lot.ChemicalId = LotData.ChemicalId;
			Lot.ChemicalName = LotData.ChemicalName;
			Lot.Moles = LotData.Moles;
			Lot.MassKg = LotData.MassKg;
			Lot.VolumeLiters = LotData.VolumeLiters;
			Lot.TemperatureK = LotData.TemperatureK;
			ValidItem.ContainedChemicals.Add(Lot);
		}

		EquipmentItems.Add(ValidItem);
	}

	// AC 45: Deterministic tie-breaking on item ID
	EquipmentItems.Sort([](const FInventoryEquipmentItem& A, const FInventoryEquipmentItem& B)
	{
		return A.ItemInstanceId < B.ItemInstanceId;
	});

	// Restore standalone chemicals
	for (const FInventoryChemicalLotSaveData& LotData : SaveData.StandaloneChemicals)
	{
		FInventoryChemicalLotSaveData CopyLot = LotData;
		FString QuarantineReason;
		if (!FInventoryPersistenceValidator::ValidateAndSanitizeLot(CopyLot, QuarantineReason) || CopyLot.bIsQuarantined)
		{
			FInventoryChemicalLot QLot;
			QLot.ChemicalId = CopyLot.ChemicalId;
			QLot.ChemicalName = CopyLot.ChemicalName;
			QLot.Moles = CopyLot.Moles;
			QuarantinedChemicals.Add(QLot);
			continue;
		}

		FInventoryChemicalLot ValidLot;
		ValidLot.ChemicalId = CopyLot.ChemicalId;
		ValidLot.ChemicalName = CopyLot.ChemicalName;
		ValidLot.Moles = CopyLot.Moles;
		ValidLot.MassKg = CopyLot.MassKg;
		ValidLot.VolumeLiters = CopyLot.VolumeLiters;
		ValidLot.TemperatureK = CopyLot.TemperatureK;
		StandaloneChemicals.Add(ValidLot);
	}

	StandaloneChemicals.Sort([](const FInventoryChemicalLot& A, const FInventoryChemicalLot& B)
	{
		return A.ChemicalId < B.ChemicalId;
	});

	// Restore reservations
	for (const FInventoryReservationSaveData& ResData : SaveData.ActiveReservations)
	{
		if (ResData.ReservationId.IsValid())
		{
			FChemicalTransferReservation Res;
			Res.ReservationId = ResData.ReservationId;
			Res.SourceContainerId = ResData.SourceContainerId;
			Res.TargetContainerId = ResData.TargetContainerId;
			Res.ReservedMoles = ResData.ReservedMoles;
			Res.ReservedMassKg = ResData.ReservedMassKg;
			Res.ReservedVolumeLiters = ResData.ReservedVolumeLiters;
			Res.Status = ResData.Status;
			Res.DisposalPolicy = ResData.DisposalPolicy;
			Res.bIsHazardous = ResData.bIsHazardous;
			Res.bIsRegulated = ResData.bIsRegulated;
			Res.bIsQuestBound = ResData.bIsQuestBound;
			Res.WasteContainerId = ResData.WasteContainerId;

			ActiveReservations.Add(Res.ReservationId, Res);
		}
	}

	FinalizedTransactions = SaveData.FinalizedTransactions;

	// Restore quarantined records from save
	for (const FInventorySlotSaveData& QSlot : SaveData.QuarantinedEquipment)
	{
		FInventoryEquipmentItem QItem;
		QItem.ItemInstanceId = QSlot.ItemInstanceId.IsValid() ? QSlot.ItemInstanceId : FGuid::NewGuid();
		QItem.ItemDefinitionId = QSlot.ItemDefinitionId;
		QItem.DisplayName = QSlot.DisplayName;
		QuarantinedEquipment.Add(QItem);
	}

	for (const FInventoryChemicalLotSaveData& QLot : SaveData.QuarantinedChemicals)
	{
		FInventoryChemicalLot QChem;
		QChem.ChemicalId = QLot.ChemicalId;
		QChem.ChemicalName = QLot.ChemicalName;
		QChem.Moles = QLot.Moles;
		QuarantinedChemicals.Add(QChem);
	}

	UpdateOverCapacityState();
	UpdateEncumbranceState();

	return true;
}
