// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ChemicalTransferTransaction.generated.h"

/**
 * Status lifecycle of a two-phase chemical reservation token according to TR-inventory-002 and ADR-0003.
 */
UENUM(BlueprintType)
enum class EChemicalTransferStatus : uint8
{
	Pending = 0    UMETA(DisplayName = "Pending"),    // Moles locked in source; awaiting reaction / transfer confirmation
	Committed = 1  UMETA(DisplayName = "Committed"),  // Consumed moles deducted; remaining returned or routed
	RolledBack = 2 UMETA(DisplayName = "RolledBack"), // Cancelled; 100% of reserved moles restored with zero loss
	Expired = 3    UMETA(DisplayName = "Expired")     // Aborted due to vessel destruction, spill, or timeout
};

/**
 * Policy governing the disposal of excess reaction output or overflow reagent.
 */
UENUM(BlueprintType)
enum class EExcessDisposalPolicy : uint8
{
	NeverDiscard = 0 UMETA(DisplayName = "Never Discard"), // Blocks discard; retains locked in source if target full
	RouteToWaste = 1 UMETA(DisplayName = "Route To Waste"), // Directs volumetric excess to attached waste receptacle
	AllowLoss = 2    UMETA(DisplayName = "Allow Loss")      // Discards non-hazardous reagent to floor/drain with telemetry
};

/**
 * Atomic two-phase reservation token for chemical transfers.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FChemicalTransferReservation
{
	GENERATED_BODY()

	/** Unique transaction identifier */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Transaction")
	FGuid ReservationId;

	/** Source container or inventory instance ID */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transaction")
	FGuid SourceContainerId;

	/** Target destination container or apparatus instance ID */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transaction")
	FGuid TargetContainerId;

	/** Map of ChemicalId -> Reserved molar quantity */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transaction")
	TMap<FString, double> ReservedMoles;

	/** Total mass in kg reserved across all species */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transaction")
	double ReservedMassKg = 0.0;

	/** Total volume in liters reserved across all species */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transaction")
	double ReservedVolumeLiters = 0.0;

	/** Current lifecycle status */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Transaction")
	EChemicalTransferStatus Status = EChemicalTransferStatus::Pending;

	/** Excess output overflow policy */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transaction")
	EExcessDisposalPolicy DisposalPolicy = EExcessDisposalPolicy::NeverDiscard;

	/** Environmental and safety hazard classifications */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transaction|Safety")
	bool bIsHazardous = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transaction|Safety")
	bool bIsRegulated = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transaction|Safety")
	bool bIsQuestBound = false;

	/** Optional identifier of connected waste container for RouteToWaste policy */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transaction|Safety")
	FGuid WasteContainerId;

	FChemicalTransferReservation()
		: ReservationId(FGuid::NewGuid())
		, SourceContainerId(FGuid())
		, TargetContainerId(FGuid())
		, ReservedMassKg(0.0)
		, ReservedVolumeLiters(0.0)
		, Status(EChemicalTransferStatus::Pending)
		, DisposalPolicy(EExcessDisposalPolicy::NeverDiscard)
		, bIsHazardous(false)
		, bIsRegulated(false)
		, bIsQuestBound(false)
	{
	}

	bool IsValid() const
	{
		return ReservationId.IsValid() && (ReservedMoles.Num() > 0 || ReservedMassKg > 0.0 || ReservedVolumeLiters > 0.0);
	}

	bool IsFinalized() const
	{
		return Status == EChemicalTransferStatus::Committed ||
		       Status == EChemicalTransferStatus::RolledBack ||
		       Status == EChemicalTransferStatus::Expired;
	}

	bool CanAutoDiscard() const
	{
		// AC 7: Hazardous, regulated, quest-bound, or NeverDiscard reagents must never be auto-discarded
		if (DisposalPolicy == EExcessDisposalPolicy::NeverDiscard)
		{
			return false;
		}
		if (bIsHazardous || bIsRegulated || bIsQuestBound)
		{
			return false;
		}
		return DisposalPolicy == EExcessDisposalPolicy::AllowLoss;
	}
};

/**
 * Result payload returned from a transfer commit or rollback operation.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FChemicalTransferResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Transaction")
	bool bSuccess = false;

	UPROPERTY(BlueprintReadOnly, Category = "Transaction")
	FGuid ReservationId;

	UPROPERTY(BlueprintReadOnly, Category = "Transaction")
	double TransferredMassKg = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Transaction")
	double TransferredVolumeLiters = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Transaction")
	double ExcessRoutedToWasteVolumeLiters = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Transaction")
	double ExcessDiscardedVolumeLiters = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Transaction")
	FString Message;
};

/**
 * Zero-allocation mathematical validator for chemical transactions and overdraft prevention.
 */
class LABCRAFT_API FChemicalTransferTransactionHelper
{
public:
	static constexpr double Epsilon = 1e-9;

	/**
	 * Calculates unreserved moles available for a given chemical in an inventory or container.
	 * AvailableMoles = TotalMoles - Sum(PendingReservedMoles)
	 */
	static double CalculateAvailableMoles(
		double TotalMoles,
		const TArray<FChemicalTransferReservation>& ActiveReservations,
		const FString& ChemicalId);

	/**
	 * Validates whether requested transfer fits within destination volume and mass limits.
	 */
	static bool ValidateDestinationCapacity(
		double CurrentDestVolumeL,
		double MaxDestVolumeL,
		double AdditionalVolumeL,
		double CurrentDestMassKg,
		double MaxDestMassKg,
		double AdditionalMassKg);
};
