// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Glassware/GlasswareItemActor.h"
#include "SurfaceSpillActor.generated.h"

class UDecalComponent;
class UNiagaraComponent;

/**
 * Evaluated environmental and substrate reaction outcomes for a chemical spill.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FSubstrateReactionResult
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spill|Reaction")
	bool bIsEffervescing;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spill|Reaction")
	bool bIsCharring;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spill|Reaction")
	bool bHasVaporFireRisk;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spill|Reaction")
	bool bCausesTissueCorrosion;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spill|Reaction")
	bool bIsNeutralized;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spill|Reaction")
	FString EvolvedGasName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spill|Reaction")
	double ReactionRateMol_s;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spill|Reaction")
	FString DiagnosticDescription;

	FSubstrateReactionResult()
		: bIsEffervescing(false)
		, bIsCharring(false)
		, bHasVaporFireRisk(false)
		, bCausesTissueCorrosion(false)
		, bIsNeutralized(false)
		, EvolvedGasName(TEXT("None"))
		, ReactionRateMol_s(0.0)
		, DiagnosticDescription(TEXT("Inert contact"))
	{
	}
};

/**
 * Environmental chemical spill pool actor deposited on terrain or laboratory benches
 * when glassware is fractured, poured over capacity, or catastrophic overpressure occurs.
 */
UCLASS()
class LABCRAFT_API ASurfaceSpillActor : public AActor
{
	GENERATED_BODY()

public:
	ASurfaceSpillActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spill|Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spill|Components")
	TObjectPtr<UDecalComponent> SpillDecal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Data")
	FSpillChemicalData ChemicalData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Data")
	ESurfaceSubstrate ContactSubstrate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spill|Reaction")
	FSubstrateReactionResult ReactionResult;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Geometry")
	float PuddleRadiusCm;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Lifecycle")
	float EvaporationRateL_s;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Lifecycle")
	float RemainingLifetimeS;

	/** Initializes spill volume, substrate, and triggers chemical reactivity evaluation */
	UFUNCTION(BlueprintCallable, Category = "Spill|Reaction")
	void InitializeSpill(const FVector& Location, ESurfaceSubstrate Substrate, const FSpillChemicalData& InChemicalData);

	/** Evaluates chemical reactivity between the spilled inventory and the contact substrate */
	UFUNCTION(BlueprintCallable, Category = "Spill|Reaction")
	void EvaluateReactivity();

	/** Static pure function for deterministic evaluation and headless automation testing */
	UFUNCTION(BlueprintPure, Category = "Spill|Reaction")
	static FSubstrateReactionResult EvaluateSubstrateReactionStatic(ESurfaceSubstrate Substrate, const FSpillChemicalData& InChemicalData);

	/** Spawns a physical ASurfaceSpillActor in the world */
	static ASurfaceSpillActor* SpawnSpillActor(UWorld* World, const FVector& Location, ESurfaceSubstrate Substrate, const FSpillChemicalData& InChemicalData);
};
