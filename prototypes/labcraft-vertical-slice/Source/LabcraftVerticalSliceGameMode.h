// VERTICAL SLICE - NOT FOR PRODUCTION
// Validation Question: Does a player, starting from nothing, experience the scientific authenticity and discovery of real organic synthesis within 4 minutes, without developer guidance — and can we execute this complete loop at representative Unreal Engine quality?
// Date: 2026-11-18

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "LabcraftSynthesisScenario.h"
#include "LabcraftVerticalSliceGameMode.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnVSSynthesisStageChanged, EVSSynthesisStage, PreviousStage, EVSSynthesisStage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnVSXPLevelUp, FString, Discipline, int32, NewLevel, FString, Title);

/**
 * GameMode orchestrating the Labcraft Vertical Slice organic synthesis scenario.
 * Governs apparatus state, thermal regulation, NMR spectroscopy canvas, and XP level progression.
 */
UCLASS()
class ALabcraftVerticalSliceGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ALabcraftVerticalSliceGameMode();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    ULabcraftSynthesisScenario* GetScenario() const { return ActiveScenario; }

    // Player action inputs routed from Controller / Pawn
    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    bool ConnectGlasswareJoint(FName MaleJointId, FName FemaleJointId);

    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    bool PourReagent(const FString& CompoundName, double MolesAmount);

    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    void AdjustMantlePower(float NormalizedPower);

    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    bool SubmitSpectralPeakSelection(float SelectedPpm, float Tolerance);

    // Progression & Telemetry
    UPROPERTY(BlueprintAssignable, Category = "Labcraft|VerticalSlice|Events")
    FOnVSSynthesisStageChanged OnStageChanged;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|VerticalSlice|Events")
    FOnVSXPLevelUp OnLevelUp;

    UFUNCTION(BlueprintPure, Category = "Labcraft|VerticalSlice")
    int32 GetAwardedXP() const { return CurrentAwardedXP; }

    UFUNCTION(BlueprintPure, Category = "Labcraft|VerticalSlice")
    bool IsSliceCompleted() const { return bSliceCompleted; }

private:
    UPROPERTY()
    TObjectPtr<ULabcraftSynthesisScenario> ActiveScenario;

    EVSSynthesisStage LastRecordedStage;
    int32 CurrentAwardedXP;
    bool bSliceCompleted;

    void HandleStageTransition(EVSSynthesisStage OldStage, EVSSynthesisStage NewStage);
};
