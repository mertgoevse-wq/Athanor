// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Glassware/GlasswareItemActor.h"
#include "Thermodynamics/UNIFACSolver.h"
#include "ApparatusAssemblyActor.generated.h"

/**
 * Standard multi-component laboratory apparatus setups.
 */
UENUM(BlueprintType)
enum class EApparatusType : uint8
{
	SimpleDistillation UMETA(DisplayName = "Simple Distillation Setup"),
	FractionalDistillation UMETA(DisplayName = "Fractional Distillation with Vigreux Column"),
	RefluxApparatus UMETA(DisplayName = "Reflux with Allihn Condenser"),
	SteamDistillation UMETA(DisplayName = "Botanical Steam Distillation Setup"),
	SoxhletExtraction UMETA(DisplayName = "Continuous Soxhlet Solid-Liquid Extractor"),
	VacuumSublimation UMETA(DisplayName = "Vacuum Cold-Finger Sublimation Rig"),
	ClandestineMobileRig UMETA(DisplayName = "Deployable Mobile Field Laboratory Kit"),
	BeamlineParticleSeparator UMETA(DisplayName = "High-Vacuum Particle Beamline Separator")
};

/**
 * Validated status of a glassware assembly.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FAssemblyValidationState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Assembly")
	bool bIsComplete;

	UPROPERTY(BlueprintReadOnly, Category = "Assembly")
	bool bHasOverpressureVent;

	UPROPERTY(BlueprintReadOnly, Category = "Assembly")
	bool bHasSufficientCooling;

	UPROPERTY(BlueprintReadOnly, Category = "Assembly")
	bool bIsClosedPneumaticLoop;

	UPROPERTY(BlueprintReadOnly, Category = "Assembly")
	bool bHasCycle;

	UPROPERTY(BlueprintReadOnly, Category = "Assembly")
	FString DiagnosticMessage;

	FAssemblyValidationState()
		: bIsComplete(false)
		, bHasOverpressureVent(true)
		, bHasSufficientCooling(false)
		, bIsClosedPneumaticLoop(false)
		, bHasCycle(false)
		, DiagnosticMessage(TEXT("Unvalidated"))
	{
	}
};

/**
 * Actor coordinating multiple interconnected glassware pieces as a functional chemical rig.
 */
UCLASS()
class LABCRAFT_API AApparatusAssemblyActor : public AActor
{
	GENERATED_BODY()

public:
	AApparatusAssemblyActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly|Configuration")
	EApparatusType ApparatusType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly|Glassware")
	TObjectPtr<AGlasswareItemActor> BoilingVessel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly|Glassware")
	TObjectPtr<AGlasswareItemActor> CondenserUnit;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly|Glassware")
	TObjectPtr<AGlasswareItemActor> ReceivingVessel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly|Thermal")
	bool bHeatingActive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly|Thermal")
	double HeatingPowerWatts;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly|Cooling")
	bool bCoolingWaterFlowing;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly|Cooling")
	double CoolingWaterTempK;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Assembly|DAG")
	TArray<TObjectPtr<AGlasswareItemActor>> AssemblyNodes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly|DAG")
	TObjectPtr<AGlasswareItemActor> RootPiece;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Assembly|DAG")
	bool bAssemblyGrounded;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Assembly|DAG")
	bool bIsClosedPneumaticLoop;

	/**
	 * Attaches a child glassware piece to a parent piece within this assembly DAG.
	 * Enforces ASTM size/gender matching, disables Chaos physics on the attached piece,
	 * and validates absence of open cyclic loops via 3-color DFS.
	 */
	UFUNCTION(BlueprintCallable, Category = "Assembly|DAG")
	bool AttachPiece(AGlasswareItemActor* ParentPiece, const FName& ParentSocket, AGlasswareItemActor* ChildPiece, const FName& ChildSocket, bool bAllowPneumaticLoop = true);

	/**
	 * Detaches a glassware piece and its child sub-DAG from this assembly.
	 * Restores physics simulation on ungrounded components.
	 */
	UFUNCTION(BlueprintCallable, Category = "Assembly|DAG")
	bool DetachPiece(AGlasswareItemActor* PieceToDetach);

	/**
	 * Adds an existing glassware actor as an independent node in the assembly.
	 */
	UFUNCTION(BlueprintCallable, Category = "Assembly|DAG")
	void AddAssemblyNode(AGlasswareItemActor* Piece);

	/**
	 * Removes a glassware node from the assembly.
	 */
	UFUNCTION(BlueprintCallable, Category = "Assembly|DAG")
	void RemoveAssemblyNode(AGlasswareItemActor* Piece);

	/**
	 * Executes 3-color Depth-First Search to detect cycles in the glassware assembly graph.
	 * Node colors: 0 = White (unvisited), 1 = Grey (active recursion stack), 2 = Black (visited).
	 * Returns true if a cycle/back-edge is found.
	 */
	UFUNCTION(BlueprintPure, Category = "Assembly|DAG")
	bool DetectCyclesDFS(TArray<AGlasswareItemActor*>& OutCycleNodes) const;

	/**
	 * Checks if the assembly is grounded by stand clamps or terrain placement.
	 */
	UFUNCTION(BlueprintPure, Category = "Assembly|DAG")
	bool IsAssemblyGrounded() const;

	/**
	 * Propagates grounded state to all assembly nodes, disabling Chaos physics simulation when grounded.
	 */
	UFUNCTION(BlueprintCallable, Category = "Assembly|DAG")
	void UpdateAssemblyPhysicsState();

	/**
	 * Validates pneumatic and liquid connections across all assembly components.
	 */
	UFUNCTION(BlueprintCallable, Category = "Assembly|Validation")
	FAssemblyValidationState ValidateAssemblyCircuit();

	/**
	 * Simulates mass and heat transfer across distillation/reflux columns.
	 */
	UFUNCTION(BlueprintCallable, Category = "Assembly|Simulation")
	void StepApparatusTransport(float DeltaTime);

	/**
	 * Triggers rapid field pack-up into player inventory or deployment from kit.
	 */
	UFUNCTION(BlueprintCallable, Category = "Assembly|Deployment")
	bool PackAssemblyToInventory();

	/**
	 * Callback triggered when any glassware node in this assembly shatters or ruptures.
	 */
	UFUNCTION()
	void HandleNodeFractured(AGlasswareItemActor* FracturedPiece, const FVector& Location, const FString& Reason);

	UFUNCTION(BlueprintPure, Category = "Assembly|State")
	const FAssemblyValidationState& GetLastValidationState() const { return ValidationState; }

protected:
	UPROPERTY()
	FAssemblyValidationState ValidationState;

	double InternalPressureBar;
	double AccumulatedDistillateL;
};
