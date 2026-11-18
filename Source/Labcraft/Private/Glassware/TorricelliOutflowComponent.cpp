// Copyright Epic Games, Inc. All Rights Reserved.

#include "Glassware/TorricelliOutflowComponent.h"
#include "Glassware/GlasswareItemActor.h"
#include "Physics/GlasswarePhysicsComponent.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

UTorricelliOutflowComponent::UTorricelliOutflowComponent()
	: DischargeCoefficientCd(0.62) // Standard borosilicate glass spout orifice
	, OrificeRadiusM(0.008)       // 8 mm spout radius (16 mm diameter)
	, CapillaryAdhesionAngleDeg(4.0f) // 3° - 5° capillary pinning threshold
	, MinDropFlowRateL_s(0.00005) // 0.05 mL/s (droplet addition)
	, MaxDecantFlowRateL_s(0.080) // 80 mL/s (rapid bulk decanting)
	, FixedSubstepTimeS(0.01f)    // 100 Hz fixed substepping
	, TargetApertureRadiusM(0.035f) // 3.5 cm target mouth aperture
	, CurrentFlowRateL_s(0.0)
	, CurrentEffectiveHeadM(0.0f)
	, StreamState(ETorricelliStreamState::Idle)
	, SubstepAccumulator(0.0f)
{
	PrimaryComponentTick.bCanEverTick = false; // Driven by AGlasswareItemActor::Tick, once per frame
}

void UTorricelliOutflowComponent::BeginPlay()
{
	Super::BeginPlay();
}

float UTorricelliOutflowComponent::CalculateDynamicSpillThreshold(double CurrentVolumeL, double MaxCapacityL, float AspectRatio) const
{
	if (MaxCapacityL <= 0.0 || CurrentVolumeL <= 1.0e-6)
	{
		return 90.0f; // Empty vessel cannot spill until completely horizontal/inverted
	}

	const double FillFraction = FMath::Clamp(CurrentVolumeL / MaxCapacityL, 0.0, 1.0);

	// Full vessel (f -> 1.0) spills at minimal tilt (~8° meniscus lip boundary)
	// Nearly empty vessel (f -> 0.0) requires steep tilt (> 80°)
	// Calibrated geometric power curve matching laboratory beakers and Erlenmeyers
	const float BaseSpillAngle = 8.0f + 82.0f * FMath::Pow(static_cast<float>(1.0 - FillFraction), 0.75f);
	return FMath::Clamp(BaseSpillAngle, 5.0f, 90.0f);
}

float UTorricelliOutflowComponent::CalculateEffectiveHeadM(float CurrentTiltDeg, float SpillThresholdDeg, double CurrentVolumeL, double MaxCapacityL, double VesselRadiusM) const
{
	if (CurrentVolumeL <= 1.0e-6 || CurrentTiltDeg <= SpillThresholdDeg)
	{
		return 0.0f;
	}

	// Capillary meniscus adhesion delay: Meniscus pinning holds fluid until excess angle exceeds threshold
	if (CurrentTiltDeg <= (SpillThresholdDeg + CapillaryAdhesionAngleDeg))
	{
		return 0.0f;
	}

	const float ExcessAngleDeg = CurrentTiltDeg - (SpillThresholdDeg + CapillaryAdhesionAngleDeg);
	const float ExcessRad = FMath::DegreesToRadians(FMath::Clamp(ExcessAngleDeg, 0.0f, 90.0f));

	const double FillFraction = FMath::Clamp(CurrentVolumeL / FMath::Max(MaxCapacityL, 0.001), 0.01, 1.0);

	// Geometric liquid head: function of vessel radius, excess tilt, and fill fraction
	const double RadiusM = FMath::Max(VesselRadiusM, 0.015);
	const double RawHead = RadiusM * FMath::Sin(ExcessRad) * FMath::Pow(FillFraction, 0.333);

	// Clamp effective head between 1 mm (micro-drop) and 2x vessel radius (full column)
	return static_cast<float>(FMath::Clamp(RawHead, 0.001, RadiusM * 2.0));
}

double UTorricelliOutflowComponent::CalculateTorricelliFlowRateL_s(double EffectiveHeadM, double DynamicViscosityPa_s, double WettedOpeningFraction) const
{
	if (EffectiveHeadM <= 0.0 || WettedOpeningFraction <= 0.0)
	{
		return 0.0;
	}

	constexpr double g = 9.80665; // m / s^2
	const double IdealVelocity = FMath::Sqrt(2.0 * g * EffectiveHeadM);

	// Orifice cross-sectional area in m^2, scaled by how far the wetted lip has opened past capillary pinning
	const double OpenFraction = FMath::Clamp(WettedOpeningFraction, 0.0, 1.0);
	const double ExitAreaM2 = PI * (OrificeRadiusM * OrificeRadiusM) * OpenFraction;

	// Viscosity correction factor (water reference mu = 0.001 Pa*s)
	const double ViscosityRatio = FMath::Max(0.0001, DynamicViscosityPa_s) / 0.001;
	const double ViscosityFactor = 1.0 / (1.0 + (ViscosityRatio - 1.0) * 0.15);

	// Volumetric discharge rate Q = Cd * A_exit * sqrt(2 * g * h_eff) * ViscosityFactor
	// Converted from m^3/s to L/s (1 m^3 = 1000 L)
	const double Q_m3_s = DischargeCoefficientCd * ExitAreaM2 * IdealVelocity * ViscosityFactor;
	const double Q_L_s = Q_m3_s * 1000.0;

	// Clamp to calibrated operational ranges: 0.05 mL/s (dropwise) to MaxDecantFlowRateL_s
	return FMath::Clamp(Q_L_s, MinDropFlowRateL_s, MaxDecantFlowRateL_s);
}

void UTorricelliOutflowComponent::StepOutflowSimulation(float DeltaTime, float CurrentTiltDeg, AGlasswareItemActor* SourceVessel)
{
	if (!SourceVessel || !SourceVessel->PhysicsComponent)
	{
		StreamState = ETorricelliStreamState::Idle;
		CurrentFlowRateL_s = 0.0;
		CurrentEffectiveHeadM = 0.0f;
		return;
	}

	const ETorricelliStreamState PriorStreamState = StreamState;
	UGlasswarePhysicsComponent* PhysicsComp = SourceVessel->PhysicsComponent;
	const double MaxCapL = PhysicsComp->MaxCapacityL;
	const double RadiusM = PhysicsComp->VesselRadiusM;

	if (PhysicsComp->LiquidVolumeL <= 1.0e-6)
	{
		StreamState = ETorricelliStreamState::Idle;
		CurrentFlowRateL_s = 0.0;
		CurrentEffectiveHeadM = 0.0f;

		if (PriorStreamState != ETorricelliStreamState::Idle)
		{
			SourceVessel->UpdateCompositeCenterOfMass(true);
		}
		return;
	}

	// Substep accumulator loop for fixed 100 Hz integration
	SubstepAccumulator += DeltaTime;
	constexpr float MaxAccumulatedTime = 0.05f; // Clamp spiral of death
	SubstepAccumulator = FMath::Min(SubstepAccumulator, MaxAccumulatedTime);

	while (SubstepAccumulator >= FixedSubstepTimeS)
	{
		SubstepAccumulator -= FixedSubstepTimeS;

		// Re-read volume every substep: it changes as the stream drains the vessel
		const double CurrentVolL = PhysicsComp->LiquidVolumeL;
		if (CurrentVolL <= 1.0e-6)
		{
			StreamState = ETorricelliStreamState::Idle;
			CurrentEffectiveHeadM = 0.0f;
			CurrentFlowRateL_s = 0.0;
			break;
		}

		const float SpillThresholdDeg = CalculateDynamicSpillThreshold(CurrentVolL, MaxCapL);

		if (CurrentTiltDeg <= SpillThresholdDeg)
		{
			StreamState = ETorricelliStreamState::Idle;
			CurrentEffectiveHeadM = 0.0f;
			CurrentFlowRateL_s = 0.0;
			continue;
		}

		if (CurrentTiltDeg <= (SpillThresholdDeg + CapillaryAdhesionAngleDeg))
		{
			// Meniscus pinning holds fluid back
			StreamState = ETorricelliStreamState::CapillaryAdhesionPinned;
			CurrentEffectiveHeadM = 0.0f;
			CurrentFlowRateL_s = 0.0;
			continue;
		}

		// Active Outflow: the wetted lip opens progressively past the pinning window, so slow tilts give drops
		const float ExcessPastPinDeg = CurrentTiltDeg - (SpillThresholdDeg + CapillaryAdhesionAngleDeg);
		const double OpeningFraction = FMath::Clamp(ExcessPastPinDeg / FMath::Max(FullOpeningExcessAngleDeg, 0.1f), 0.0f, 1.0f);

		CurrentEffectiveHeadM = CalculateEffectiveHeadM(CurrentTiltDeg, SpillThresholdDeg, CurrentVolL, MaxCapL, RadiusM);
		CurrentFlowRateL_s = CalculateTorricelliFlowRateL_s(CurrentEffectiveHeadM, 0.001, OpeningFraction);

		// Determine streaming state
		if (CurrentFlowRateL_s < DrippingFlowThresholdL_s)
		{
			StreamState = ETorricelliStreamState::Dripping;
		}
		else if (CurrentFlowRateL_s < PouringFlowThresholdL_s)
		{
			StreamState = ETorricelliStreamState::Pouring;
		}
		else
		{
			StreamState = ETorricelliStreamState::Decanting;
		}

		// Calculate incremental volume to transfer in this substep
		const double IncrementalVolumeL = FMath::Min(CurrentFlowRateL_s * FixedSubstepTimeS, CurrentVolL);
		if (IncrementalVolumeL <= 1.0e-7)
		{
			continue;
		}

		// Determine stream origin (spout lip) and velocity direction
		const FVector SpoutOrigin = SourceVessel->GetActorLocation() + (SourceVessel->GetActorUpVector() * (RadiusM * SpoutLipOffsetUUPerRadiusM));
		const FVector GravityDir = FVector(0.0f, 0.0f, -1.0f);
		const FVector StreamVelocity = (GravityDir * StreamDownSpeedUU_s) + (SourceVessel->GetActorForwardVector() * StreamForwardSpeedUU_s);

		AGlasswareItemActor* TargetVessel = nullptr;
		FVector ImpactLoc = FVector::ZeroVector;
		ESurfaceSubstrate Substrate = ESurfaceSubstrate::LabBenchChemicalResistant;

		const bool bHit = CheckStreamTargetIntersection(SpoutOrigin, StreamVelocity, SourceVessel, TargetVessel, ImpactLoc, Substrate);

		// Two-phase atomic reservation & commit
		if (ReserveChemicalTransfer(IncrementalVolumeL, SourceVessel, TargetVessel, ImpactLoc, Substrate))
		{
			CommitChemicalTransfer();
		}

		// Broadcast stream telemetry
		if (OnFluidOutflowStream.IsBound())
		{
			OnFluidOutflowStream.Broadcast(
				static_cast<float>(CurrentFlowRateL_s),
				SpoutOrigin,
				StreamVelocity.GetSafeNormal(),
				CurrentEffectiveHeadM,
				(TargetVessel != nullptr));
		}
	}

	// Check for pour completion event (active stream ceased or vessel emptied)
	const bool bWasStreaming = (PriorStreamState == ETorricelliStreamState::Dripping ||
		PriorStreamState == ETorricelliStreamState::Pouring ||
		PriorStreamState == ETorricelliStreamState::Decanting);
	const bool bIsNowIdle = (StreamState == ETorricelliStreamState::Idle || StreamState == ETorricelliStreamState::CapillaryAdhesionPinned);

	if (bWasStreaming && bIsNowIdle)
	{
		// Discrete pour completion: dispatch immediate un-throttled CoM and mass update
		SourceVessel->UpdateCompositeCenterOfMass(true);
	}
}

bool UTorricelliOutflowComponent::CheckStreamTargetIntersection(
	const FVector& StreamOrigin,
	const FVector& StreamVelocity,
	AGlasswareItemActor* SourceVessel,
	AGlasswareItemActor*& OutTargetVessel,
	FVector& OutHitLocation,
	ESurfaceSubstrate& OutSubstrate)
{
	OutTargetVessel = nullptr;
	OutHitLocation = StreamOrigin - FVector(0.0f, 0.0f, StreamTraceLengthUU); // No-hit fallback: end of trace (UU)
	OutSubstrate = ESurfaceSubstrate::LabBenchChemicalResistant;

	if (!GetWorld() || !SourceVessel)
	{
		return false;
	}

	// Trace trajectory downward from spout
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(SourceVessel);

	const FVector TraceEnd = StreamOrigin + (StreamVelocity.GetSafeNormal() * StreamTraceLengthUU);
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, StreamOrigin, TraceEnd, ECC_Visibility, Params);

	if (bHit)
	{
		OutHitLocation = Hit.ImpactPoint;

		if (AGlasswareItemActor* CandidateTarget = Cast<AGlasswareItemActor>(Hit.GetActor()))
		{
			// Check aperture cone intersection: Target mouth aperture center is top of candidate vessel
			const FVector TargetMouthLocation = CandidateTarget->GetActorLocation() +
				(CandidateTarget->GetActorUpVector() * (CandidateTarget->PhysicsComponent ? CandidateTarget->PhysicsComponent->VesselRadiusM * MouthOffsetUUPerRadiusM : 10.0f));

			const float DistanceFromMouthCenter = FVector::Dist2D(Hit.ImpactPoint, TargetMouthLocation);
			if (DistanceFromMouthCenter <= (TargetApertureRadiusM * 100.0f))
			{
				OutTargetVessel = CandidateTarget;
				return true;
			}
		}

		// Misaligned or missed mouth: hits benchtop / floor substrate
		if (Hit.GetActor())
		{
			if (Hit.GetActor()->ActorHasTag(TEXT("Wood")))
			{
				OutSubstrate = ESurfaceSubstrate::WoodOrganic;
			}
			else if (Hit.GetActor()->ActorHasTag(TEXT("Limestone")))
			{
				OutSubstrate = ESurfaceSubstrate::LimestoneCalcite;
			}
			else if (Hit.GetActor()->ActorHasTag(TEXT("Soil")))
			{
				OutSubstrate = ESurfaceSubstrate::SoilWilderness;
			}
			else if (Hit.GetActor()->ActorHasTag(TEXT("LivingTissue")))
			{
				OutSubstrate = ESurfaceSubstrate::LivingTissueSkin;
			}
		}
		return true;
	}

	return false;
}

bool UTorricelliOutflowComponent::ReserveChemicalTransfer(
	double VolumeL,
	AGlasswareItemActor* SourceVessel,
	AGlasswareItemActor* TargetVessel,
	const FVector& HitLoc,
	ESurfaceSubstrate Substrate)
{
	if (VolumeL <= 0.0 || !SourceVessel || !SourceVessel->PhysicsComponent)
	{
		return false;
	}

	if (SourceVessel->PhysicsComponent->LiquidVolumeL < VolumeL)
	{
		return false; // Insufficient volume
	}

	ActiveReservation.bIsActive = true;
	ActiveReservation.ReservedVolumeL = VolumeL;
	ActiveReservation.SourceVessel = SourceVessel;
	ActiveReservation.TargetVessel = TargetVessel;
	ActiveReservation.ImpactLocation = HitLoc;
	ActiveReservation.TargetSubstrate = Substrate;

	return true;
}

bool UTorricelliOutflowComponent::CommitChemicalTransfer()
{
	if (!ActiveReservation.bIsActive || ActiveReservation.ReservedVolumeL <= 0.0)
	{
		return false;
	}

	AGlasswareItemActor* Source = ActiveReservation.SourceVessel.Get();
	if (!Source || !Source->PhysicsComponent)
	{
		CancelChemicalTransfer();
		return false;
	}

	const double TransferredVol = ActiveReservation.ReservedVolumeL;

	// Deduct atomically from source vessel
	Source->PhysicsComponent->LiquidVolumeL = FMath::Max(0.0, Source->PhysicsComponent->LiquidVolumeL - TransferredVol);
	Source->MarkCoMDirty();

	AGlasswareItemActor* Target = ActiveReservation.TargetVessel.Get();
	if (Target && Target->PhysicsComponent)
	{
		// Clean deposit into receiving glassware vessel
		Target->PhysicsComponent->LiquidVolumeL = FMath::Min(
			Target->PhysicsComponent->MaxCapacityL,
			Target->PhysicsComponent->LiquidVolumeL + TransferredVol);
		Target->MarkCoMDirty();
	}
	else
	{
		// Spilled onto benchtop, floor, or open-world substrate
		Source->ProcessSurfaceSpill(ActiveReservation.ImpactLocation, TransferredVol, ActiveReservation.TargetSubstrate);
	}

	// If source vessel has fully drained, pour is finished: update immediately
	if (Source->PhysicsComponent->LiquidVolumeL <= 1.0e-6)
	{
		Source->UpdateCompositeCenterOfMass(true);
	}

	ActiveReservation = FTwoPhaseChemicalReservation();
	return true;
}

void UTorricelliOutflowComponent::CancelChemicalTransfer()
{
	ActiveReservation = FTwoPhaseChemicalReservation();
}
