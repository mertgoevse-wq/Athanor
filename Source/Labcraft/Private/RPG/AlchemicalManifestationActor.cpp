// Copyright Epic Games, Inc. All Rights Reserved.

#include "RPG/AlchemicalManifestationActor.h"
#include "Components/SphereComponent.h"
#include "NiagaraComponent.h"
#include "Glassware/GlasswareItemActor.h"
#include "Kismet/GameplayStatics.h"

AAlchemicalManifestationActor::AAlchemicalManifestationActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	AuraSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AuraSphere"));
	AuraSphere->SetupAttachment(RootComponent);
	AuraSphere->SetSphereRadius(250.0f);
	AuraSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	AuraSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	AuraSphere->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);

	AuraVFXComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("AuraVFXComponent"));
	AuraVFXComponent->SetupAttachment(RootComponent);

	ManifestationType = EAlchemicalManifestation::None;
	AuraRadiusCm = 250.0f;
	AuraIntensity = 100.0f; // Watts or catalytic factor
	FollowOffset = FVector(-60.0f, 40.0f, 80.0f); // Floating behind and over right shoulder
	TargetFollowActor = nullptr;
	RunningTime = 0.0f;
}

void AAlchemicalManifestationActor::BeginPlay()
{
	Super::BeginPlay();
	if (AuraSphere)
	{
		AuraSphere->SetSphereRadius(AuraRadiusCm);
	}
}

void AAlchemicalManifestationActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	RunningTime += DeltaTime;

	// Follow target actor with spring-damper interpolation
	if (TargetFollowActor)
	{
		const FVector TargetLocation = TargetFollowActor->GetActorLocation() +
			TargetFollowActor->GetActorRotation().RotateVector(FollowOffset);

		// Add vertical harmonic bobbing
		const float BobbingZ = CalculateHoverBobbingOffset(RunningTime);
		const FVector DesiredLocation = TargetLocation + FVector(0.0f, 0.0f, BobbingZ);

		const FVector CurrentLocation = GetActorLocation();
		const FVector NewLocation = FMath::VInterpTo(CurrentLocation, DesiredLocation, DeltaTime, 4.0f);
		SetActorLocation(NewLocation);

		const FRotator TargetRotation = (TargetFollowActor->GetActorLocation() - GetActorLocation()).Rotation();
		const FRotator SmoothRotation = FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, TargetRotation.Yaw, 0.0f), DeltaTime, 5.0f);
		SetActorRotation(SmoothRotation);
	}

	ApplyAuraEffectsToNearbyVessels(DeltaTime);
}

void AAlchemicalManifestationActor::InitializeManifestation(EAlchemicalManifestation InType, AActor* InFollowTarget)
{
	ManifestationType = InType;
	TargetFollowActor = InFollowTarget;

	switch (InType)
	{
	case EAlchemicalManifestation::PyrosolPhoenix:
		AuraRadiusCm = 300.0f;
		AuraIntensity = 450.0f; // Provides ~450W equivalent radiant thermal power
		break;

	case EAlchemicalManifestation::VitriolicDrake:
		AuraRadiusCm = 250.0f;
		AuraIntensity = 1.5f; // Multiplies acid dissolution rates by 1.5x
		break;

	case EAlchemicalManifestation::ChrysopeiaChimera:
		AuraRadiusCm = 350.0f;
		AuraIntensity = 2.0f; // Catalyzes noble metal precipitation and crystallization yields
		break;

	default:
		AuraRadiusCm = 100.0f;
		AuraIntensity = 0.0f;
		break;
	}

	if (AuraSphere)
	{
		AuraSphere->SetSphereRadius(AuraRadiusCm);
	}
}

void AAlchemicalManifestationActor::ApplyAuraEffectsToNearbyVessels(float DeltaTime)
{
	if (ManifestationType == EAlchemicalManifestation::None || AuraIntensity <= 0.0f)
	{
		return;
	}

	TArray<AActor*> OverlappingActors;
	if (AuraSphere)
	{
		AuraSphere->GetOverlappingActors(OverlappingActors, AGlasswareItemActor::StaticClass());
	}

	for (AActor* Actor : OverlappingActors)
	{
		AGlasswareItemActor* Glassware = Cast<AGlasswareItemActor>(Actor);
		if (!Glassware || !Glassware->PhysicsComponent)
		{
			continue;
		}

		if (ManifestationType == EAlchemicalManifestation::PyrosolPhoenix)
		{
			// Inject thermal energy into vessel contents (mimicking gentle flame heating)
			// Heat capacity approx 4.184 J / (g * K) for aqueous solutions
			const double LiquidMassGrams = Glassware->PhysicsComponent->LiquidVolumeL * 1000.0;
			if (LiquidMassGrams > 5.0)
			{
				const double DeltaJoules = static_cast<double>(AuraIntensity) * DeltaTime; // W * s = J
				const double DeltaTempKelvin = DeltaJoules / (LiquidMassGrams * 4.184);
				Glassware->PhysicsComponent->ContentsTemperatureCelsius += static_cast<float>(DeltaTempKelvin);
				Glassware->PhysicsComponent->ContentsTemperatureCelsius = FMath::Clamp(
					Glassware->PhysicsComponent->ContentsTemperatureCelsius, -20.0f, 450.0f);
			}
		}
	}
}

float AAlchemicalManifestationActor::CalculateHoverBobbingOffset(float TimeSeconds) const
{
	// Harmonic motion: amplitude = 12 cm, frequency = 0.75 Hz
	constexpr float AmplitudeCm = 12.0f;
	constexpr float FrequencyHz = 0.75f;
	constexpr float TwoPi = 6.28318530718f;

	return AmplitudeCm * FMath::Sin(TwoPi * FrequencyHz * TimeSeconds);
}
