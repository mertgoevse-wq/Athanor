// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Glassware/GlasswareItemActor.h"
#include "TorricelliOutflowComponent.generated.h"

class AGlasswareItemActor;

/**
 * Current physical state of fluid stream pouring from a glassware orifice.
 */
UENUM(BlueprintType)
enum class ETorricelliStreamState : uint8
{
	Idle UMETA(DisplayName = "Idle / Upright"),
	CapillaryAdhesionPinned UMETA(DisplayName = "Capillary Meniscus Pinned (No Flow)"),
	Dripping UMETA(DisplayName = "Slow Droplet Outflow"),
	Pouring UMETA(DisplayName = "Continuous Laminar Pouring"),
	Decanting UMETA(DisplayName = "Rapid Bulk Decanting")
};

/**
 * Two-phase chemical transfer reservation ensuring conservation of mass and volume.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FTwoPhaseChemicalReservation
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outflow|Reservation")
	bool bIsActive;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outflow|Reservation")
	double ReservedVolumeL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outflow|Reservation")
	TWeakObjectPtr<AGlasswareItemActor> SourceVessel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outflow|Reservation")
	TWeakObjectPtr<AGlasswareItemActor> TargetVessel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outflow|Reservation")
	FVector ImpactLocation;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outflow|Reservation")
	ESurfaceSubstrate TargetSubstrate;

	FTwoPhaseChemicalReservation()
		: bIsActive(false)
		, ReservedVolumeL(0.0)
		, SourceVessel(nullptr)
		, TargetVessel(nullptr)
		, ImpactLocation(FVector::ZeroVector)
		, TargetSubstrate(ESurfaceSubstrate::LabBenchChemicalResistant)
	{
	}
};

// Multicast delegate fired when liquid stream exits orifice, driving Niagara VFX and audio synthesis
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnFluidOutflowStream, float, FlowRateL_s, FVector, StreamOrigin, FVector, StreamDirection, float, EffectiveHeadM, bool, bTargetingVessel);

/**
 * Calculates real-time Torricelli fluid discharge, analog pour tilt scaling,
 * capillary adhesion delay, and two-phase atomic liquid transfer.
 * Governed by ADR-0002 and TR-glassware-002.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class LABCRAFT_API UTorricelliOutflowComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTorricelliOutflowComponent();

	virtual void BeginPlay() override;
	// No TickComponent: AGlasswareItemActor::Tick drives StepOutflowSimulation exactly once per frame.

	/** Discharge coefficient Cd for borosilicate spouts (typically ~0.62) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Constants")
	double DischargeCoefficientCd;

	/** Radius of the vessel exit orifice / pouring spout in meters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Constants")
	double OrificeRadiusM;

	/** Excess tilt angle (degrees) required to overcome capillary meniscus adhesion */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Capillary")
	float CapillaryAdhesionAngleDeg;

	/** Minimum flow rate considered single-drop outflow (0.05 mL/s = 0.00005 L/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Limits")
	double MinDropFlowRateL_s;

	/** Maximum bulk decanting rate (e.g. 0.08 L/s = 80 mL/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Limits")
	double MaxDecantFlowRateL_s;

	/** Fixed substepping delta time for frame-rate independent fluid transfer (0.01 s = 100 Hz) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Simulation")
	float FixedSubstepTimeS;

	/** Radius of target vessel aperture cone acceptance in meters (e.g. 0.035 m = 3.5 cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Targeting")
	float TargetApertureRadiusM;

	/** Excess tilt past the adhesion window (deg) over which the wetted lip opens from 0 to the full orifice. Gives a reachable drip regime. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Limits")
	float FullOpeningExcessAngleDeg = 20.0f;

	/** Flow below this (L/s) is reported as Dripping (default 1 mL/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Limits")
	double DrippingFlowThresholdL_s = 0.001;

	/** Flow below this (L/s) is reported as Pouring, above as Decanting (default 30 mL/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Limits")
	double PouringFlowThresholdL_s = 0.030;

	/** Spout lip offset along vessel up-axis, in Unreal units (cm) per metre of vessel radius. Placeholder until vessel height data exists. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Targeting")
	float SpoutLipOffsetUUPerRadiusM = 80.0f;

	/** Receiving-vessel mouth offset along its up-axis, in Unreal units (cm) per metre of its radius. Placeholder until vessel height data exists. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Targeting")
	float MouthOffsetUUPerRadiusM = 90.0f;

	/** Initial downward stream speed in Unreal units (cm) per second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Targeting")
	float StreamDownSpeedUU_s = 200.0f;

	/** Forward stream speed in Unreal units (cm) per second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Targeting")
	float StreamForwardSpeedUU_s = 50.0f;

	/** Length of the stream trace in Unreal units (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torricelli|Targeting")
	float StreamTraceLengthUU = 150.0f;

	/** Current real-time outflow rate in Liters per second */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torricelli|Telemetry")
	double CurrentFlowRateL_s;

	/** Current effective fluid head above pour lip in meters */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torricelli|Telemetry")
	float CurrentEffectiveHeadM;

	/** Current streaming state */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torricelli|Telemetry")
	ETorricelliStreamState StreamState;

	/** Active two-phase reservation */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torricelli|Reservation")
	FTwoPhaseChemicalReservation ActiveReservation;

	/** Stream broadcast delegate */
	UPROPERTY(BlueprintAssignable, Category = "Torricelli|Events")
	FOnFluidOutflowStream OnFluidOutflowStream;

	/**
	 * Calculates the dynamic spill angle threshold based on fill fraction and vessel geometry.
	 * Full vessel spills at small tilt (~10°); nearly empty vessel requires steep tilt (> 80°).
	 */
	UFUNCTION(BlueprintPure, Category = "Torricelli|Calculation")
	float CalculateDynamicSpillThreshold(double CurrentVolumeL, double MaxCapacityL, float AspectRatio = 1.5f) const;

	/**
	 * Computes the effective liquid head (h_eff) in meters above the spout lip.
	 */
	UFUNCTION(BlueprintPure, Category = "Torricelli|Calculation")
	float CalculateEffectiveHeadM(float CurrentTiltDeg, float SpillThresholdDeg, double CurrentVolumeL, double MaxCapacityL, double VesselRadiusM) const;

	/**
	 * Evaluates Torricelli outflow rate Q = Cd * A_exit * sqrt(2 * g * h_eff) in L/s.
	 */
	UFUNCTION(BlueprintPure, Category = "Torricelli|Calculation")
	double CalculateTorricelliFlowRateL_s(double EffectiveHeadM, double DynamicViscosityPa_s = 0.001, double WettedOpeningFraction = 1.0) const;

	/**
	 * Steps the continuous fluid outflow simulation using fixed substepping.
	 */
	UFUNCTION(BlueprintCallable, Category = "Torricelli|Simulation")
	void StepOutflowSimulation(float DeltaTime, float CurrentTiltDeg, AGlasswareItemActor* SourceVessel);

	/**
	 * Phase 1 of atomic chemical transfer: Reserves volume to prevent race conditions.
	 */
	UFUNCTION(BlueprintCallable, Category = "Torricelli|Transfer")
	bool ReserveChemicalTransfer(double VolumeL, AGlasswareItemActor* SourceVessel, AGlasswareItemActor* TargetVessel, const FVector& HitLoc, ESurfaceSubstrate Substrate);

	/**
	 * Phase 2 of atomic chemical transfer: Commits reserved volume into receiving vessel or substrate.
	 */
	UFUNCTION(BlueprintCallable, Category = "Torricelli|Transfer")
	bool CommitChemicalTransfer();

	/**
	 * Cancels active reservation in the event of stream interruption or vessel shatter.
	 */
	UFUNCTION(BlueprintCallable, Category = "Torricelli|Transfer")
	void CancelChemicalTransfer();

	/**
	 * Tests stream trajectory against receiving vessel aperture cone or benchtop surface.
	 */
	bool CheckStreamTargetIntersection(
		const FVector& StreamOrigin,
		const FVector& StreamVelocity,
		AGlasswareItemActor* SourceVessel,
		AGlasswareItemActor*& OutTargetVessel,
		FVector& OutHitLocation,
		ESurfaceSubstrate& OutSubstrate);

private:
	float SubstepAccumulator;
};
