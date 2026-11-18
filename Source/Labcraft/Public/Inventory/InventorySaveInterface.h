// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Inventory/ChemicalTransferTransaction.h"
#include "Inventory/LabcraftInventoryComponent.h"
#include "InventorySaveInterface.generated.h"

/**
 * Serialized chemical lot record with verification and quarantine metadata.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FInventoryChemicalLotSaveData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	FString ChemicalId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	FString ChemicalName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	double Moles = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	double MassKg = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	double VolumeLiters = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	double TemperatureK = 293.15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	double DensityKgPerL = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData|Quarantine")
	bool bIsQuarantined = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData|Quarantine")
	FString QuarantineReason;
};

/**
 * Serialized discrete equipment item record.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FInventorySlotSaveData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	FGuid ItemInstanceId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	FString ItemDefinitionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	int32 SlotCost = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	double TareMassKg = 0.5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	double ContainerDisplacementMassKg = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	double ContainerVolumeCapacityLiters = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	double ContainerDisplacementVolumeLiters = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	EEquipmentLocationState LocationState = EEquipmentLocationState::Stored;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	EEquipmentIntegrityState IntegrityState = EEquipmentIntegrityState::Operational;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	EEquipmentContaminationState ContaminationState = EEquipmentContaminationState::Clean;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	bool bAllowsDamagedOperation = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	TArray<FInventoryChemicalLotSaveData> ContainedChemicals;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData|Quarantine")
	bool bIsQuarantined = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData|Quarantine")
	FString QuarantineReason;
};

/**
 * Serialized two-phase transaction token state.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FInventoryReservationSaveData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	FGuid ReservationId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	FGuid SourceContainerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	FGuid TargetContainerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	TMap<FString, double> ReservedMoles;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	double ReservedMassKg = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	double ReservedVolumeLiters = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	EChemicalTransferStatus Status = EChemicalTransferStatus::Pending;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	EExcessDisposalPolicy DisposalPolicy = EExcessDisposalPolicy::NeverDiscard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	bool bIsHazardous = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	bool bIsRegulated = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	bool bIsQuestBound = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	FGuid WasteContainerId;
};

/**
 * Complete root save archive for the dual-resource inventory component.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FInventorySaveData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	int32 SchemaVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	int64 SaveTimestamp = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	FCapacityProfile CapacityProfile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	TArray<FInventorySlotSaveData> EquipmentItems;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	TArray<FInventoryChemicalLotSaveData> StandaloneChemicals;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	TArray<FInventoryReservationSaveData> ActiveReservations;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	TMap<FGuid, EChemicalTransferStatus> FinalizedTransactions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	TArray<FInventorySlotSaveData> QuarantinedEquipment;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SaveData")
	TArray<FInventoryChemicalLotSaveData> QuarantinedChemicals;
};

/**
 * Static validator and serializer for persistence records.
 */
class LABCRAFT_API FInventoryPersistenceValidator
{
public:
	/** Checks if a double is valid (not NaN, not Inf, non-negative where required) */
	static bool IsFiniteAndNonNegative(double Value);

	/** Validates chemical lot save record, deriving missing volume when mass & density exist or flagging quarantine */
	static bool ValidateAndSanitizeLot(UPARAM(ref) FInventoryChemicalLotSaveData& LotData, FString& OutQuarantineReason);

	/** Validates equipment slot save record */
	static bool ValidateAndSanitizeSlot(UPARAM(ref) FInventorySlotSaveData& SlotData, FString& OutQuarantineReason);
};
