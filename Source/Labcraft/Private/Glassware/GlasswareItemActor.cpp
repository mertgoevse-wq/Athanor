// Copyright Epic Games, Inc. All Rights Reserved.

#include "Glassware/GlasswareItemActor.h"
#include "Glassware/TorricelliOutflowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

AGlasswareItemActor::AGlasswareItemActor()
	: GlasswareType(EGlasswareType::ErlenmeyerFlask)
	, MainJointSize(EJointTaperSize::Joint_24_40)
	, bIsDeployedOnTerrain(false)
	, bIsClampedToStand(false)
	, MaxStabilitySlopeAngle(15.0f)
	, TareMassKg(0.20)
	, TareCoMLocalUU(0.0f, 0.0f, 4.0f)
	, LiquidDensityKg_L(1.0)
	, VesselHeightM(0.12)
	, bIsCorkRingSupported(false)
	, CoMUpdateIntervalS(0.1f)
	, CurrentCompositeCoMLocal(0.0f, 0.0f, 4.0f)
	, CurrentTotalMassKg(0.20f)
	, PlacementStabilityState(EGlasswarePlacementStability::Stable)
	, FlatBottomMaxSlopeDeg(15.0f)
	, StaticFrictionMaxSlopeDeg(18.0f)
	, StaticFrictionCoeff(0.325f)
	, KineticFrictionCoeff(0.22f)
	, CurrentFrictionCoeff(0.325f)
	, bHasTransitionedToKineticFriction(false)
	, ParentStand(nullptr)
	, CurrentTiltAngleDegrees(0.0f)
	, CoMAccumulator(0.0f)
	, bCoMIsDirty(false)
{
	PrimaryActorTick.bCanEverTick = true;

	GlasswareMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GlasswareMesh"));
	RootComponent = GlasswareMesh;
	GlasswareMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	GlasswareMesh->SetSimulatePhysics(false);

	PhysicsComponent = CreateDefaultSubobject<UGlasswarePhysicsComponent>(TEXT("PhysicsComponent"));
	OutflowComponent = CreateDefaultSubobject<UTorricelliOutflowComponent>(TEXT("OutflowComponent"));
}

void AGlasswareItemActor::BeginPlay()
{
	Super::BeginPlay();
}

void AGlasswareItemActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Calculate tilt angle relative to world gravitational up
	const FVector UpVec = GetActorUpVector();
	const double DotUp = FVector::DotProduct(UpVec, FVector::UpVector);
	CurrentTiltAngleDegrees = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(DotUp, -1.0, 1.0)));

	// Throttled 10 Hz Center-of-Mass update
	CoMAccumulator += DeltaTime;
	if (bCoMIsDirty && CoMAccumulator >= CoMUpdateIntervalS)
	{
		UpdateCompositeCenterOfMass(false);
	}

	EvaluateTiltAndSpill(DeltaTime);
}

float AGlasswareItemActor::CalculateSpillThresholdDegrees() const
{
	if (OutflowComponent && PhysicsComponent)
	{
		return OutflowComponent->CalculateDynamicSpillThreshold(PhysicsComponent->LiquidVolumeL, PhysicsComponent->MaxCapacityL);
	}

	if (!PhysicsComponent)
	{
		return 85.0f;
	}

	const double TotalVolumeL = PhysicsComponent->LiquidVolumeL;
	const double MaxCapL = PhysicsComponent->MaxCapacityL;
	const float FillFraction = MaxCapL > 0.0 ? FMath::Clamp(static_cast<float>(TotalVolumeL / MaxCapL), 0.0f, 1.0f) : 0.0f;
	return FMath::Clamp(90.0f * (1.0f - FillFraction) + 10.0f * FillFraction, 12.0f, 85.0f);
}

bool AGlasswareItemActor::IsFlatBottomVessel() const
{
	switch (GlasswareType)
	{
	case EGlasswareType::RoundBottomFlask:
	case EGlasswareType::TwoNeckFlask:
	case EGlasswareType::ThreeNeckFlask:
		return false;
	default:
		return true;
	}
}

EGlasswarePlacementStability AGlasswareItemActor::EvaluatePlacementStabilityStatic(
	EGlasswareType InType,
	float SlopeAngleDeg,
	bool bClamped,
	bool bCorkRing,
	float MaxSlope,
	float FrictionSlope)
{
	// 1. Clamping to retort stand locks the assembly root regardless of slope or CoM offset
	if (bClamped)
	{
		return EGlasswarePlacementStability::StableClamped;
	}

	const bool bIsRoundBottom = (InType == EGlasswareType::RoundBottomFlask ||
		InType == EGlasswareType::TwoNeckFlask ||
		InType == EGlasswareType::ThreeNeckFlask);

	// 2. Unsupported round-bottom flasks roll and tip even on flat surfaces (0 deg)
	if (bIsRoundBottom && !bCorkRing)
	{
		return EGlasswarePlacementStability::UnstableRollingTipping;
	}

	// 3. Slopes > 18° trigger static-to-kinetic friction transition (sliding/slipping)
	if (SlopeAngleDeg > FrictionSlope)
	{
		return EGlasswarePlacementStability::SlidingSlipping;
	}

	// 4. Slopes >= 15° cause flat-bottom vessels to tip over
	if (SlopeAngleDeg >= MaxSlope)
	{
		return EGlasswarePlacementStability::UnstableSlopeTipping;
	}

	// 5. Slopes < 15° remain stable without tipping
	return EGlasswarePlacementStability::Stable;
}

EGlasswarePlacementStability AGlasswareItemActor::EvaluatePlacementStability(float SlopeAngleDeg) const
{
	return EvaluatePlacementStabilityStatic(
		GlasswareType,
		SlopeAngleDeg,
		bIsClampedToStand,
		bIsCorkRingSupported,
		FlatBottomMaxSlopeDeg,
		StaticFrictionMaxSlopeDeg);
}

bool AGlasswareItemActor::DeployToSurface(const FVector& HitLocation, const FVector& SurfaceNormal, AActor* HitActor)
{
	const double NormalDotUp = FVector::DotProduct(SurfaceNormal, FVector::UpVector);
	const float SlopeAngleDeg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(NormalDotUp, -1.0, 1.0)));

	PlacementStabilityState = EvaluatePlacementStability(SlopeAngleDeg);

	if (PlacementStabilityState == EGlasswarePlacementStability::Stable ||
		PlacementStabilityState == EGlasswarePlacementStability::StableClamped)
	{
		// Align to surface normal with upright yaw
		FRotator AlignRot = UKismetMathLibrary::MakeRotFromZX(SurfaceNormal, GetActorForwardVector());
		SetActorLocationAndRotation(HitLocation, AlignRot);

		bIsDeployedOnTerrain = true;
		bHasTransitionedToKineticFriction = false;
		CurrentFrictionCoeff = StaticFrictionCoeff;

		if (GlasswareMesh)
		{
			GlasswareMesh->SetSimulatePhysics(false);
		}
		return true;
	}

	// Unstable placement
	if (PlacementStabilityState == EGlasswarePlacementStability::SlidingSlipping)
	{
		// Slope > 18 deg: Static-to-kinetic friction transition triggers sliding down incline
		bHasTransitionedToKineticFriction = true;
		CurrentFrictionCoeff = KineticFrictionCoeff;
		bIsDeployedOnTerrain = false;

		FRotator AlignRot = UKismetMathLibrary::MakeRotFromZX(SurfaceNormal, GetActorForwardVector());
		SetActorLocationAndRotation(HitLocation, AlignRot);
		SetGlasswarePhysicsSimulated(true);
		return false;
	}

	// Round-bottom unsupported or steep slope tipping
	bIsDeployedOnTerrain = false;
	FRotator AlignRot = UKismetMathLibrary::MakeRotFromZX(SurfaceNormal, GetActorForwardVector());
	SetActorLocationAndRotation(HitLocation, AlignRot);
	SetGlasswarePhysicsSimulated(true);
	return false;
}

void AGlasswareItemActor::EvaluateTiltAndSpill(float DeltaTime)
{
	if (OutflowComponent)
	{
		OutflowComponent->StepOutflowSimulation(DeltaTime, CurrentTiltAngleDegrees, this);
		return;
	}

	if (!PhysicsComponent || PhysicsComponent->LiquidVolumeL <= 1.0e-5)
	{
		return;
	}

	const float SpillThreshold = CalculateSpillThresholdDegrees();
	if (CurrentTiltAngleDegrees > SpillThreshold)
	{
		const float TiltExcess = CurrentTiltAngleDegrees - SpillThreshold;
		// Outflow rate proportional to excess angle and neck opening
		const double SpillRateL_s = 0.05 * FMath::Sin(FMath::DegreesToRadians(TiltExcess)) * (PhysicsComponent->NeckRadiusM * 50.0);
		const double VolumeToSpill = FMath::Min(SpillRateL_s * DeltaTime, PhysicsComponent->LiquidVolumeL);

		if (VolumeToSpill > 0.0)
		{
			PhysicsComponent->LiquidVolumeL -= VolumeToSpill;

			// Raycast from neck / lip downward to detect receiving vessel or ground
			const FVector LipLocation = GetActorLocation() + GetActorUpVector() * (PhysicsComponent->VesselRadiusM * 100.0);
			const FVector TraceEnd = LipLocation - FVector(0.0f, 0.0f, 200.0f);

			FHitResult Hit;
			FCollisionQueryParams Params;
			Params.AddIgnoredActor(this);

			if (GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, LipLocation, TraceEnd, ECC_Visibility, Params))
			{
				if (AGlasswareItemActor* TargetVessel = Cast<AGlasswareItemActor>(Hit.GetActor()))
				{
					// Pouring cleanly into receiving glassware
					if (TargetVessel->PhysicsComponent)
					{
						TargetVessel->PhysicsComponent->LiquidVolumeL += VolumeToSpill;
					}
				}
				else
				{
					// Liquid spilling onto floor or terrain substrate
					ESurfaceSubstrate Substrate = ESurfaceSubstrate::LabBenchChemicalResistant;
					if (Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("Wood")))
					{
						Substrate = ESurfaceSubstrate::WoodOrganic;
					}
					else if (Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("Limestone")))
					{
						Substrate = ESurfaceSubstrate::LimestoneCalcite;
					}
					else if (Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("Soil")))
					{
						Substrate = ESurfaceSubstrate::SoilWilderness;
					}

					ProcessSurfaceSpill(Hit.ImpactPoint, VolumeToSpill, Substrate);
				}
			}
		}
	}
}

void AGlasswareItemActor::ProcessSurfaceSpill(const FVector& SpillLocation, double SpilledVolumeL, ESurfaceSubstrate Substrate)
{
	// Evaluate chemical-surface interactions:
	// 1. Calcite effervescence (Acid + CaCO3 -> CO2 + Ca^2+)
	if (Substrate == ESurfaceSubstrate::LimestoneCalcite)
	{
		// Effervescent CO2 bubbling decal / particle emitter triggered
	}
	// 2. Wood organic nitration / acid dehydration (HNO3 / H2SO4 + Wood -> Charring + NO2)
	else if (Substrate == ESurfaceSubstrate::WoodOrganic)
	{
		// Blackening char decal and brown fuming gas
	}
	// 3. Wilderness soil infiltration
	else if (Substrate == ESurfaceSubstrate::SoilWilderness)
	{
		// Natural bio-leaching or soil saturation
	}
}

void AGlasswareItemActor::RegisterJointSocket(const FApparatusJointSocket& Socket)
{
	for (int32 i = 0; i < JointSockets.Num(); ++i)
	{
		if (JointSockets[i].SocketId == Socket.SocketId)
		{
			JointSockets[i] = Socket;
			return;
		}
	}
	JointSockets.Add(Socket);
}

bool AGlasswareItemActor::FindJointSocket(const FName& SocketName, FApparatusJointSocket& OutSocket) const
{
	for (const FApparatusJointSocket& Socket : JointSockets)
	{
		if (Socket.SocketId == SocketName)
		{
			OutSocket = Socket;
			return true;
		}
	}
	return false;
}

FApparatusJointSocket* AGlasswareItemActor::GetJointSocketPtr(const FName& SocketName)
{
	for (FApparatusJointSocket& Socket : JointSockets)
	{
		if (Socket.SocketId == SocketName)
		{
			return &Socket;
		}
	}
	return nullptr;
}

void AGlasswareItemActor::SetGlasswarePhysicsSimulated(bool bSimulate)
{
	if (GlasswareMesh)
	{
		GlasswareMesh->SetSimulatePhysics(bSimulate);
		if (!bSimulate)
		{
			GlasswareMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
			GlasswareMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}
	}
}

bool AGlasswareItemActor::IsGrounded() const
{
	if (bIsClampedToStand || bIsDeployedOnTerrain)
	{
		return true;
	}

	if (ParentGlassware.IsValid())
	{
		return ParentGlassware->IsGrounded();
	}

	return false;
}

void AGlasswareItemActor::SetClampedToStand(bool bClamped, AActor* InStand)
{
	bIsClampedToStand = bClamped;
	ParentStand = InStand;
	if (bIsClampedToStand)
	{
		SetGlasswarePhysicsSimulated(false);
		PlacementStabilityState = EGlasswarePlacementStability::StableClamped;
	}
	else
	{
		PlacementStabilityState = EvaluatePlacementStability(0.0f);
	}
	UpdateCompositeCenterOfMass(true);
}

bool AGlasswareItemActor::ConnectJointWithSockets(const FName& MySocketName, AGlasswareItemActor* ChildPiece, const FName& ChildSocketName)
{
	if (!ChildPiece || ChildPiece == this)
	{
		return false;
	}

	FApparatusJointSocket* MySocket = GetJointSocketPtr(MySocketName);
	FApparatusJointSocket* ChildSocket = ChildPiece->GetJointSocketPtr(ChildSocketName);

	if (!MySocket || !ChildSocket)
	{
		return false;
	}

	if (!MySocket->CanConnectTo(*ChildSocket))
	{
		return false;
	}

	// Attach transform
	ChildPiece->AttachToActor(this, FAttachmentTransformRules::SnapToTargetIncludingScale);
	ChildPiece->ParentGlassware = this;
	ChildPiece->ParentSocketId = MySocketName;

	MySocket->bIsOccupied = true;
	MySocket->ConnectedPiece = ChildPiece;
	MySocket->ConnectedSocketId = ChildSocketName;

	ChildSocket->bIsOccupied = true;
	ChildSocket->ConnectedPiece = this;
	ChildSocket->ConnectedSocketId = MySocketName;

	// Attaching glassware to an assembly or lab stand disables individual Chaos rigid-body physics simulation
	ChildPiece->SetGlasswarePhysicsSimulated(false);

	ConnectedGlassware.AddUnique(ChildPiece);
	UpdateCompositeCenterOfMass(true);
	ChildPiece->UpdateCompositeCenterOfMass(true);
	return true;
}

bool AGlasswareItemActor::ConnectJoint(const FName& SocketName, AGlasswareItemActor* ChildPiece)
{
	if (!ChildPiece)
	{
		return false;
	}

	// If sockets exist, check for matching child socket
	FApparatusJointSocket* MySocket = GetJointSocketPtr(SocketName);
	if (MySocket)
	{
		for (const FApparatusJointSocket& ChildSock : ChildPiece->JointSockets)
		{
			if (MySocket->CanConnectTo(ChildSock))
			{
				return ConnectJointWithSockets(SocketName, ChildPiece, ChildSock.SocketId);
			}
		}
		// Sockets exist but none matched
		return false;
	}

	// Fallback to mesh socket if configured without logical joints
	if (GlasswareMesh && GlasswareMesh->DoesSocketExist(SocketName))
	{
		ChildPiece->AttachToComponent(GlasswareMesh, FAttachmentTransformRules::SnapToTargetIncludingScale, SocketName);
		ChildPiece->ParentGlassware = this;
		ChildPiece->SetGlasswarePhysicsSimulated(false);
		ConnectedGlassware.AddUnique(ChildPiece);
		return true;
	}

	return false;
}

void AGlasswareItemActor::DisconnectJoint(AGlasswareItemActor* ChildPiece)
{
	if (!ChildPiece)
	{
		return;
	}

	// Clear socket references
	for (FApparatusJointSocket& Socket : JointSockets)
	{
		if (Socket.ConnectedPiece.Get() == ChildPiece)
		{
			Socket.bIsOccupied = false;
			Socket.ConnectedPiece = nullptr;
			Socket.ConnectedSocketId = NAME_None;
		}
	}

	for (FApparatusJointSocket& ChildSock : ChildPiece->JointSockets)
	{
		if (ChildSock.ConnectedPiece.Get() == this)
		{
			ChildSock.bIsOccupied = false;
			ChildSock.ConnectedPiece = nullptr;
			ChildSock.ConnectedSocketId = NAME_None;
		}
	}

	ChildPiece->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	ChildPiece->ParentGlassware = nullptr;
	ChildPiece->ParentSocketId = NAME_None;
	ConnectedGlassware.Remove(ChildPiece);

	UpdateCompositeCenterOfMass(true);
	ChildPiece->UpdateCompositeCenterOfMass(true);

	// Disconnecting a joint detaches the child sub-DAG, restoring physical simulation if the detached sub-assembly is ungrounded
	if (!ChildPiece->IsGrounded())
	{
		ChildPiece->SetGlasswarePhysicsSimulated(true);
	}
}

void AGlasswareItemActor::ShatterGlassware(const FVector& ImpactPoint, float FractureImpulse)
{
	// Liquid completely dumps out
	if (PhysicsComponent && PhysicsComponent->LiquidVolumeL > 0.0)
	{
		ProcessSurfaceSpill(GetActorLocation(), PhysicsComponent->LiquidVolumeL, ESurfaceSubstrate::LabBenchChemicalResistant);
		PhysicsComponent->LiquidVolumeL = 0.0;
	}

	// Disconnect all attached pieces so they fall with gravity
	for (AGlasswareItemActor* Attached : ConnectedGlassware)
	{
		if (Attached)
		{
			Attached->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			if (Attached->GlasswareMesh)
			{
				Attached->GlasswareMesh->SetSimulatePhysics(true);
			}
		}
	}
	ConnectedGlassware.Empty();

	// Disable mesh and spawn glass shard debris
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
	SetLifeSpan(0.1f);
}

FVector AGlasswareItemActor::CalculateCompositeCenterOfMass(
	double InTareMassKg,
	const FVector& InTareCoMLocalUU,
	double InLiquidVolumeL,
	double InLiquidDensityKg_L,
	double InVesselRadiusM,
	double InVesselHeightM,
	float InTiltAngleDeg)
{
	const double SafeTareMass = FMath::Max(0.005, InTareMassKg);
	const double SafeDensity = FMath::Max(0.1, InLiquidDensityKg_L);
	const double SafeVolL = FMath::Max(0.0, InLiquidVolumeL);
	const double LiquidMassKg = SafeVolL * SafeDensity;
	const double TotalMassKg = SafeTareMass + LiquidMassKg;

	if (LiquidMassKg <= 1.0e-6)
	{
		return InTareCoMLocalUU;
	}

	// Calculate liquid column height
	const double RadiusM = FMath::Max(0.01, InVesselRadiusM);
	const double HeightM = FMath::Max(0.02, InVesselHeightM);
	const double CapacityL = PI * (RadiusM * RadiusM) * HeightM * 1000.0;
	const double FillFraction = FMath::Clamp(SafeVolL / FMath::Max(0.001, CapacityL), 0.0, 1.0);
	const double LiquidHeightM = HeightM * FillFraction;

	// Liquid CoM in local UU (cm): centroid of fill is half the liquid height (z = 0.5 * h_fill)
	// Tilted vessel causes liquid to slosh toward the fill centroid / pour lip
	const float TiltRad = FMath::DegreesToRadians(FMath::Clamp(InTiltAngleDeg, 0.0f, 90.0f));
	const double RadiusUU = RadiusM * 100.0;
	const double LateralShiftUU = (RadiusUU * 0.5) * FMath::Sin(TiltRad);
	const double VerticalPosUU = (0.5 * LiquidHeightM * 100.0) * FMath::Cos(TiltRad);

	const FVector LiquidCoMLocalUU(static_cast<float>(LateralShiftUU), 0.0f, static_cast<float>(VerticalPosUU));

	// Composite CoM: R_CoM = (m_tare * r_tare + m_liq * r_liq) / (m_tare + m_liq)
	const FVector CompositeCoM = ((InTareCoMLocalUU * SafeTareMass) + (LiquidCoMLocalUU * LiquidMassKg)) / TotalMassKg;
	return CompositeCoM;
}

void AGlasswareItemActor::MarkCoMDirty()
{
	bCoMIsDirty = true;
}

void AGlasswareItemActor::UpdateCompositeCenterOfMass(bool bForce)
{
	if (!bForce && !bCoMIsDirty)
	{
		return;
	}

	CoMAccumulator = 0.0f;
	bCoMIsDirty = false;

	const double LiquidVol = (PhysicsComponent ? PhysicsComponent->LiquidVolumeL : 0.0);
	const double VesselRad = (PhysicsComponent ? PhysicsComponent->VesselRadiusM : 0.035);

	CurrentCompositeCoMLocal = CalculateCompositeCenterOfMass(
		TareMassKg,
		TareCoMLocalUU,
		LiquidVol,
		LiquidDensityKg_L,
		VesselRad,
		VesselHeightM,
		CurrentTiltAngleDegrees);

	CurrentTotalMassKg = static_cast<float>(TareMassKg + (LiquidVol * LiquidDensityKg_L));

	if (GlasswareMesh)
	{
		GlasswareMesh->SetMassOverrideInKg(NAME_None, CurrentTotalMassKg, true);
		GlasswareMesh->SetCenterOfMass(CurrentCompositeCoMLocal, NAME_None);
	}
}
