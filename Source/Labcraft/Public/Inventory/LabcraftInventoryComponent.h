// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/ChemicalTransferTransaction.h"
#include "LabcraftInventoryComponent.generated.h"

struct FInventorySaveData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnInventoryEncumbranceChanged, bool, bEncumbered, double, MoveSpeedMultiplier, double, TotalCarriedMassKg);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHazardThresholdCrossed, const FString&, HazardTag, bool, bActive, double, Value);

/**
 * Axis 1: Equipment Location State.
 * Governs where the item physically exists in relation to the player or workstation.
 */
UENUM(BlueprintType)
enum class EEquipmentLocationState : uint8
{
	Stored = 0    UMETA(DisplayName = "Stored"),     // Inside backpack/storage; eligible for transfer
	Equipped = 1  UMETA(DisplayName = "Equipped"),   // Actively held or worn on player hotbar
	Installed = 2 UMETA(DisplayName = "Installed"),  // Mounted into a laboratory apparatus assembly
	InUse = 3     UMETA(DisplayName = "In Use")      // Actively participating in chemical reaction/transport
};

/**
 * Axis 2: Equipment Integrity State.
 * Governs physical structural health and operational clearance.
 */
UENUM(BlueprintType)
enum class EEquipmentIntegrityState : uint8
{
	Operational = 0 UMETA(DisplayName = "Operational"), // Full functionality
	Damaged = 1     UMETA(DisplayName = "Damaged"),     // Impaired; requires bAllowsDamagedOperation
	Broken = 2      UMETA(DisplayName = "Broken")       // Inoperable; strictly rejects equip and use
};

/**
 * Axis 3: Equipment Contamination State.
 * Governs residue and hazard status.
 */
UENUM(BlueprintType)
enum class EEquipmentContaminationState : uint8
{
	Clean = 0        UMETA(DisplayName = "Clean"),       // Sterile or neutral
	Contaminated = 1 UMETA(DisplayName = "Contaminated") // Chemically or biologically fouled; rejects use until cleaned
};

/**
 * Measured chemical reagent lot.
 * Consumes zero discrete equipment slots but contributes continuous mass and volume.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FInventoryChemicalLot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	FString ChemicalId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	FString ChemicalName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	double Moles = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	double MassKg = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	double VolumeLiters = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	double TemperatureK = 293.15; // 20 C default ambient
};

/**
 * Discrete equipment item occupying integer slots in the inventory grid.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FInventoryEquipmentItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	FGuid ItemInstanceId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	FString ItemDefinitionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	int32 SlotCost = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	double TareMassKg = 0.5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	double ContainerDisplacementMassKg = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	double ContainerVolumeCapacityLiters = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	double ContainerDisplacementVolumeLiters = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|State")
	EEquipmentLocationState LocationState = EEquipmentLocationState::Stored;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|State")
	EEquipmentIntegrityState IntegrityState = EEquipmentIntegrityState::Operational;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|State")
	EEquipmentContaminationState ContaminationState = EEquipmentContaminationState::Clean;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|State")
	bool bAllowsDamagedOperation = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Payload")
	TArray<FInventoryChemicalLot> ContainedChemicals;

	FInventoryEquipmentItem()
		: ItemInstanceId(FGuid::NewGuid())
		, ItemDefinitionId(TEXT("ITEM_GENERIC"))
		, DisplayName(TEXT("Generic Equipment"))
		, SlotCost(1)
		, TareMassKg(0.5)
		, ContainerDisplacementMassKg(0.0)
		, ContainerVolumeCapacityLiters(0.0)
		, ContainerDisplacementVolumeLiters(0.0)
		, LocationState(EEquipmentLocationState::Stored)
		, IntegrityState(EEquipmentIntegrityState::Operational)
		, ContaminationState(EEquipmentContaminationState::Clean)
		, bAllowsDamagedOperation(false)
	{
	}

	double GetChemicalMassKg() const
	{
		double Mass = 0.0;
		for (const FInventoryChemicalLot& Lot : ContainedChemicals)
		{
			Mass += Lot.MassKg;
		}
		return Mass;
	}

	double GetTotalItemMassKg() const
	{
		return TareMassKg + ContainerDisplacementMassKg + GetChemicalMassKg();
	}

	double GetChemicalVolumeLiters() const
	{
		double Volume = 0.0;
		for (const FInventoryChemicalLot& Lot : ContainedChemicals)
		{
			Volume += Lot.VolumeLiters;
		}
		return Volume;
	}

	double GetTotalOccupiedVolumeLiters() const
	{
		return ContainerDisplacementVolumeLiters + GetChemicalVolumeLiters();
	}
};

/**
 * Capacity profile defining structural limits for an inventory owner.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FCapacityProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capacity")
	FString ProfileId = TEXT("DEFAULT_PROFILE");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capacity")
	int32 MaxEquipmentSlots = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capacity")
	double MaxMassCapacityKg = 50.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capacity")
	double MaxVolumeCapacityLiters = 25.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capacity")
	TArray<FString> AllowedItemTags;
};

/**
 * Dual-resource inventory component reconciling discrete equipment slot grids
 * with continuous chemical mass/volume accounting according to ADR-0003.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LABCRAFT_API ULabcraftInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULabcraftInventoryComponent();

	/** Initializes or scales capacity parameters */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Capacity")
	void InitializeCapacity(int32 InMaxSlots, double InMaxMassKg = 50.0, double InMaxVolumeLiters = 25.0);

	/** Sets full capacity profile */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Capacity")
	void SetCapacityProfile(const FCapacityProfile& NewProfile);

	UFUNCTION(BlueprintPure, Category = "Inventory|Capacity")
	const FCapacityProfile& GetCapacityProfile() const { return CapacityProfile; }

	/** Slot queries */
	UFUNCTION(BlueprintPure, Category = "Inventory|Slots")
	int32 GetTotalSlots() const { return CapacityProfile.MaxEquipmentSlots; }

	UFUNCTION(BlueprintPure, Category = "Inventory|Slots")
	int32 GetUsedSlots() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Slots")
	int32 GetRemainingSlots() const;

	/** Mass accounting: M_total = M_equip + M_containers + M_chemicals */
	UFUNCTION(BlueprintPure, Category = "Inventory|Mass")
	double CalculateEquipmentMass() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Mass")
	double CalculateContainerDisplacementMass() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Mass")
	double CalculateChemicalMass() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Mass")
	double CalculateCarriedMass() const;

	/** Volume accounting: V_total = V_chem + V_containers */
	UFUNCTION(BlueprintPure, Category = "Inventory|Volume")
	double CalculateChemicalVolume() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Volume")
	double CalculateContainerDisplacementVolume() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Volume")
	double CalculateTotalOccupiedVolume() const;

	/** Checks if additional chemical volume can be accepted within capacity limits */
	UFUNCTION(BlueprintPure, Category = "Inventory|Volume")
	bool CanAcceptVolume(double AdditionalVolumeLiters) const;

	/** Checks capacity overflow per dimension */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Capacity")
	void CheckCapacityOverflows(int32& OutSlotOverflow, double& OutMassOverflowKg, double& OutVolumeOverflowLiters) const;

	/** Over-capacity state evaluation */
	UFUNCTION(BlueprintPure, Category = "Inventory|Capacity")
	bool IsOverCapacity() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Capacity")
	void UpdateOverCapacityState();

	/** Pre-placement validation: tests slot, mass, and over-capacity gates */
	UFUNCTION(BlueprintPure, Category = "Inventory|Validation")
	bool CanAcceptItem(const FInventoryEquipmentItem& Item) const;

	/** Attempts atomic addition of an equipment item. Fails atomically if capacity exceeded. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool TryAddEquipmentItem(const FInventoryEquipmentItem& Item);

	/** Attempts removal of an equipment item. Rejects if item is currently InUse. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool TryRemoveEquipmentItem(const FGuid& ItemInstanceId, FInventoryEquipmentItem& OutRemovedItem);

	/** Stored chemical reagent lots consume zero discrete equipment slots */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Reagents")
	bool AddChemicalReagent(const FInventoryChemicalLot& ChemicalLot);

	/** State machine transitions for Equipment Location */
	UFUNCTION(BlueprintCallable, Category = "Inventory|State")
	bool TransitionEquipmentLocation(const FGuid& ItemInstanceId, EEquipmentLocationState NewState);

	/** State machine transitions for Equipment Integrity */
	UFUNCTION(BlueprintCallable, Category = "Inventory|State")
	bool TransitionEquipmentIntegrity(const FGuid& ItemInstanceId, EEquipmentIntegrityState NewState);

	/** State machine transitions for Equipment Contamination */
	UFUNCTION(BlueprintCallable, Category = "Inventory|State")
	bool TransitionEquipmentContamination(const FGuid& ItemInstanceId, EEquipmentContaminationState NewState);

	/** Item query helpers */
	const FInventoryEquipmentItem* FindItem(const FGuid& ItemInstanceId) const;
	FInventoryEquipmentItem* FindItemMutable(const FGuid& ItemInstanceId);

	const TArray<FInventoryEquipmentItem>& GetEquipmentItems() const { return EquipmentItems; }
	const TArray<FInventoryChemicalLot>& GetStandaloneChemicals() const { return StandaloneChemicals; }

	// --- Story 003: Two-Phase Reagent Transfer Transaction Protocol (ADR-0003) ---

	/**
	 * Phase 1: Reserves chemical moles from source inventory/containers under a unique transaction token.
	 * Returns false if requested moles exceed available (unreserved) inventory or if destination cannot accept.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Transactions")
	bool ReserveChemicalTransfer(UPARAM(ref) FChemicalTransferReservation& Reservation);

	/**
	 * Phase 2a: Commits an active reservation, deducting consumed fraction from source and transferring to target.
	 * Handles waste routing and uncontained excess according to the reservation's disposal policy.
	 * Strictly idempotent: subsequent calls with the same reservation ID succeed without re-deducting.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Transactions")
	bool CommitChemicalTransfer(
		const FGuid& ReservationId,
		double ConsumedFraction,
		FChemicalTransferResult& OutResult,
		ULabcraftInventoryComponent* DestinationInventory = nullptr);

	/**
	 * Phase 2b: Cancels or rolls back an active reservation, restoring 100% of unconsumed moles to source with zero loss.
	 * Strictly idempotent: repeated calls with the same reservation ID return true without side effects.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Transactions")
	bool RollbackChemicalTransfer(const FGuid& ReservationId, FChemicalTransferResult& OutResult);

	/** Queries available unreserved moles for a chemical species (TotalMoles - Sum(PendingReservedMoles)) */
	UFUNCTION(BlueprintPure, Category = "Inventory|Transactions")
	double GetUnreservedChemicalMoles(const FString& ChemicalId) const;

	/** Queries available unreserved mass for a chemical species */
	UFUNCTION(BlueprintPure, Category = "Inventory|Transactions")
	double GetUnreservedChemicalMassKg(const FString& ChemicalId) const;

	/** Looks up an active reservation by GUID */
	const FChemicalTransferReservation* FindActiveReservation(const FGuid& ReservationId) const;

	/** Checks if a reservation is active (Pending) */
	UFUNCTION(BlueprintPure, Category = "Inventory|Transactions")
	bool IsReservationActive(const FGuid& ReservationId) const;

	/** Direct access to active reservations list */
	const TMap<FGuid, FChemicalTransferReservation>& GetActiveReservations() const { return ActiveReservations; }

	// --- Story 004: Encumbrance, Persistence & Decoupled GAS Hazard Triggers ---

	/** Broadcast when encumbrance state or movement speed multiplier changes */
	UPROPERTY(BlueprintAssignable, Category = "Inventory|Encumbrance")
	FOnInventoryEncumbranceChanged OnEncumbranceChanged;

	/** Broadcast when a chemical hazard threshold is crossed (edge-triggered, no per-frame polling) */
	UPROPERTY(BlueprintAssignable, Category = "Inventory|GAS")
	FOnHazardThresholdCrossed OnHazardThresholdCrossed;

	/** Sets player equipment tier (1 to 4) */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Encumbrance")
	void SetEquipmentTier(int32 InTier);

	UFUNCTION(BlueprintPure, Category = "Inventory|Encumbrance")
	int32 GetEquipmentTier() const { return EquipmentTier; }

	/** Calculates maximum carrying mass limit before encumbrance penalties: BaseCarry + (Tier - 1) * Increment */
	UFUNCTION(BlueprintPure, Category = "Inventory|Encumbrance")
	double GetCarryMassLimitKg() const;

	/** Returns effective player movement speed multiplier (1.0 for normal, 0.65 for encumbered, 0.25 for overburdened) */
	UFUNCTION(BlueprintPure, Category = "Inventory|Encumbrance")
	double GetEffectiveMoveSpeedMultiplier() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Encumbrance")
	bool IsEncumbered() const { return bIsEncumbered; }

	UFUNCTION(BlueprintPure, Category = "Inventory|Encumbrance")
	bool IsOverburdened() const { return bIsOverburdened; }

	/** Evaluates current carried mass against carry limits and updates encumbrance state */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Encumbrance")
	void UpdateEncumbranceState();

	/** Decoupled threshold evaluation for GAS status effects (emits events only on boundary crossing) */
	UFUNCTION(BlueprintCallable, Category = "Inventory|GAS")
	void EvaluateHazardThreshold(const FString& ChemicalId, double Value, double Threshold, const FString& GameplayTag);

	/** Clears a specific hazard tag */
	UFUNCTION(BlueprintCallable, Category = "Inventory|GAS")
	void ClearHazardTag(const FString& GameplayTag);

	/** Persistence: Creates root save data archive */
	FInventorySaveData CreateSaveData() const;

	/** Persistence: Restores inventory from save data archive with deterministic tie-breaking and quarantine */
	bool LoadFromSaveData(const FInventorySaveData& SaveData);

	/** Access to quarantined equipment records */
	const TArray<FInventoryEquipmentItem>& GetQuarantinedEquipment() const { return QuarantinedEquipment; }

	/** Access to quarantined chemical lots */
	const TArray<FInventoryChemicalLot>& GetQuarantinedChemicals() const { return QuarantinedChemicals; }

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	FCapacityProfile CapacityProfile;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<FInventoryEquipmentItem> EquipmentItems;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<FInventoryChemicalLot> StandaloneChemicals;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|Transactions")
	TMap<FGuid, FChemicalTransferReservation> ActiveReservations;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|Transactions")
	TMap<FGuid, EChemicalTransferStatus> FinalizedTransactions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Encumbrance")
	double BaseCarryMassKg = 25.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Encumbrance")
	double TierMassIncrementKg = 15.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Encumbrance")
	double EncumbranceMovePenaltyPercent = 35.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Encumbrance")
	double OverburdenedMovePenaltyPercent = 75.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|Encumbrance")
	int32 EquipmentTier = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|Encumbrance")
	bool bIsEncumbered = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|Encumbrance")
	bool bIsOverburdened = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|GAS")
	TSet<FString> ActiveHazardTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|Persistence")
	TArray<FInventoryEquipmentItem> QuarantinedEquipment;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|Persistence")
	TArray<FInventoryChemicalLot> QuarantinedChemicals;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	bool bIsOverCapacity = false;
};
