// VERTICAL SLICE - NOT FOR PRODUCTION
// Validation Question: Does a player, starting from nothing, experience the scientific authenticity and discovery of real organic synthesis within 4 minutes, without developer guidance — and can we execute this complete loop at representative Unreal Engine quality?
// Date: 2026-11-18

#include "LabcraftVerticalSliceGameMode.h"

ALabcraftVerticalSliceGameMode::ALabcraftVerticalSliceGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.0f; // Tick every frame for smooth input & presentation

    ActiveScenario = nullptr;
    LastRecordedStage = EVSSynthesisStage::NotStarted;
    CurrentAwardedXP = 0;
    bSliceCompleted = false;
}

void ALabcraftVerticalSliceGameMode::BeginPlay()
{
    Super::BeginPlay();

    // Create and initialize the synthesis scenario UObject instance
    ActiveScenario = NewObject<ULabcraftSynthesisScenario>(this, TEXT("ActiveSynthesisScenario"));
    if (ActiveScenario)
    {
        ActiveScenario->InitializeScenario();
        LastRecordedStage = ActiveScenario->GetCurrentStage();
    }
}

void ALabcraftVerticalSliceGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!ActiveScenario)
    {
        return;
    }

    // Step the 100 Hz chemical kinetics and thermal boundary network
    ActiveScenario->TickSynthesis(DeltaSeconds);

    // Detect and broadcast stage transitions
    const EVSSynthesisStage CurrentStage = ActiveScenario->GetCurrentStage();
    if (CurrentStage != LastRecordedStage)
    {
        HandleStageTransition(LastRecordedStage, CurrentStage);
        LastRecordedStage = CurrentStage;
    }
}

bool ALabcraftVerticalSliceGameMode::ConnectGlasswareJoint(FName MaleJointId, FName FemaleJointId)
{
    if (!ActiveScenario)
    {
        return false;
    }

    return ActiveScenario->AttemptJointSnap(MaleJointId, FemaleJointId);
}

bool ALabcraftVerticalSliceGameMode::PourReagent(const FString& CompoundName, double MolesAmount)
{
    if (!ActiveScenario)
    {
        return false;
    }

    double MolesTransferred = 0.0;
    return ActiveScenario->TransferReagent(CompoundName, MolesAmount, MolesTransferred);
}

void ALabcraftVerticalSliceGameMode::AdjustMantlePower(float NormalizedPower)
{
    if (ActiveScenario)
    {
        ActiveScenario->SetHeatingMantlePower(NormalizedPower);
    }
}

bool ALabcraftVerticalSliceGameMode::SubmitSpectralPeakSelection(float SelectedPpm, float Tolerance)
{
    if (!ActiveScenario)
    {
        return false;
    }

    float MeasuredPurity = 0.0f;
    const bool bSuccess = ActiveScenario->VerifySpectralPurity(SelectedPpm, Tolerance, MeasuredPurity);

    if (bSuccess && !bSliceCompleted)
    {
        bSliceCompleted = true;

        // Award discipline milestone XP (+350 XP for completing esterification synthesis)
        CurrentAwardedXP += 350;

        // Level progression: Novice -> Adept Organic Chemist (Level 2)
        OnLevelUp.Broadcast(TEXT("Organic Chemistry"), 2, TEXT("Adept Organic Chemist"));
    }

    return bSuccess;
}

void ALabcraftVerticalSliceGameMode::HandleStageTransition(EVSSynthesisStage OldStage, EVSSynthesisStage NewStage)
{
    OnStageChanged.Broadcast(OldStage, NewStage);
}
