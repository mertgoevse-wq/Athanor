// Copyright Epic Games, Inc. All Rights Reserved.

#include "Physics/GlasswarePhysicsComponent.h"

UGlasswarePhysicsComponent::UGlasswarePhysicsComponent()
	: VesselRadiusMm(30.0)
	, WallThicknessMm(2.0)
	, YoungModulusGpa(64.0)
	, PoissonRatio(0.20)
	, CurrentPeroxideMolar(0.0)
	, LiquidVolumeL(0.0)
	, MaxCapacityL(0.500)
	, VesselRadiusM(0.035)
	, NeckRadiusM(0.015)
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UGlasswarePhysicsComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UGlasswarePhysicsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

FGlasswarePhysicalState UGlasswarePhysicsComponent::GetPhysicalState() const
{
	FGlasswarePhysicalState State;
	State.RadiusMm = VesselRadiusMm;
	State.WallThicknessMm = WallThicknessMm;
	State.YoungModulusGpa = YoungModulusGpa;
	State.PoissonRatio = PoissonRatio;
	State.PeroxideConcentrationMolar = CurrentPeroxideMolar;
	return State;
}

void UGlasswarePhysicsComponent::TriggerMechanicalShock()
{
	double Overpressure = 0.0;
	double DamageRadius = 0.0;

	if (FGlasswarePhysicalState::EvaluatePeroxideDetonation(CurrentPeroxideMolar, true, Overpressure, DamageRadius))
	{
		OnChemicalDetonation.Broadcast(Overpressure, DamageRadius);
	}
}

void UGlasswarePhysicsComponent::CheckPressureDifferential(double ExternalPressureBar, double InternalPressureBar)
{
	const FGlasswarePhysicalState State = GetPhysicalState();
	const double Pcrit = State.CalculateCriticalBucklingPressureBar();
	const double DeltaP = ExternalPressureBar - InternalPressureBar;

	if (DeltaP > Pcrit)
	{
		OnVesselImplosion.Broadcast(DeltaP, Pcrit);
	}
}
