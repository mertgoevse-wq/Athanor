// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RPG/LabcraftCharacterAttributes.h"
#include "AlchemicalManifestationActor.generated.h"

class UNiagaraComponent;
class USphereComponent;
class AGlasswareItemActor;

/**
 * World companion manifestation providing specialized chemical and physical field bonuses.
 */
UCLASS()
class LABCRAFT_API AAlchemicalManifestationActor : public AActor
{
	GENERATED_BODY()

public:
	AAlchemicalManifestationActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* AuraSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UNiagaraComponent* AuraVFXComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Manifestation")
	EAlchemicalManifestation ManifestationType;

	/** Radius in cm within which nearby glassware vessels receive catalytic assistance */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Manifestation")
	float AuraRadiusCm;

	/** Thermal wattage or catalytic modifier contributed to vessels within aura */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Manifestation")
	float AuraIntensity;

	/** Hover height offset above player */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	FVector FollowOffset;

	/** Reference to owning character actor to follow */
	UPROPERTY(Transient)
	AActor* TargetFollowActor;

	/**
	 * Configures manifestation visual type, aura radius, and catalytic multipliers.
	 */
	UFUNCTION(BlueprintCallable, Category = "Manifestation")
	void InitializeManifestation(EAlchemicalManifestation InType, AActor* InFollowTarget);

	/**
	 * Applies ambient catalytic effects (heat injection, acid mist buffering, transmutation aura)
	 * to glassware actors within AuraRadiusCm.
	 */
	UFUNCTION(BlueprintCallable, Category = "Manifestation")
	void ApplyAuraEffectsToNearbyVessels(float DeltaTime);

	/**
	 * Returns current hover bobbing offset using harmonic oscillator.
	 */
	UFUNCTION(BlueprintPure, Category = "Movement")
	float CalculateHoverBobbingOffset(float TimeSeconds) const;

private:
	float RunningTime;
};
