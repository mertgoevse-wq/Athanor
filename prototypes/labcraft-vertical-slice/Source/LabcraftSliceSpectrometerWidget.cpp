// VERTICAL SLICE - NOT FOR PRODUCTION
// Validation Question: Does a player, starting from nothing, experience the scientific authenticity and discovery of real organic synthesis within 4 minutes, without developer guidance — and can we execute this complete loop at representative Unreal Engine quality?
// Date: 2026-11-18

#include "LabcraftSliceSpectrometerWidget.h"
#include "LabcraftVerticalSliceGameMode.h"
#include "Kismet/GameplayStatics.h"

ULabcraftSliceSpectrometerWidget::ULabcraftSliceSpectrometerWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    CurrentMinPpm = 0.0f;
    CurrentMaxPpm = 14.0f;
    SelectedPeakIndex = -1;
    CursorHoverPpm = 7.0f;
    bVerificationPassed = false;
    VerificationStatusMessage = TEXT("Acquire sample aliquot and select ester peak to verify purity.");
}

void ULabcraftSliceSpectrometerWidget::NativeConstruct()
{
    Super::NativeConstruct();
}

void ULabcraftSliceSpectrometerWidget::LoadSpectrumData(const TArray<FVSSpectralPeak>& InPeaks)
{
    CachedPeaks = InPeaks;
    SelectedPeakIndex = -1;
    bVerificationPassed = false;

    if (CachedPeaks.Num() > 0)
    {
        // Default to first peak
        SelectedPeakIndex = 0;
    }
}

void ULabcraftSliceSpectrometerWidget::SetZoomRange(float MinPpm, float MaxPpm)
{
    CurrentMinPpm = FMath::Clamp(MinPpm, 0.0f, 13.5f);
    CurrentMaxPpm = FMath::Clamp(MaxPpm, CurrentMinPpm + 0.5f, 14.0f);
}

float ULabcraftSliceSpectrometerWidget::PpmToNormalizedX(float Ppm) const
{
    const float Range = CurrentMaxPpm - CurrentMinPpm;
    if (Range <= 0.0001f)
    {
        return 0.5f;
    }

    // Inverted NMR axis: High chemical shift (deshielded) on the left, 0 ppm on right
    return FMath::Clamp((CurrentMaxPpm - Ppm) / Range, 0.0f, 1.0f);
}

float ULabcraftSliceSpectrometerWidget::NormalizedXToPpm(float NormalizedX) const
{
    const float Range = CurrentMaxPpm - CurrentMinPpm;
    // Inverted NMR mapping
    return CurrentMaxPpm - (FMath::Clamp(NormalizedX, 0.0f, 1.0f) * Range);
}

void ULabcraftSliceSpectrometerWidget::SelectPeakAtCursor(float CursorNormalizedX)
{
    CursorHoverPpm = NormalizedXToPpm(CursorNormalizedX);

    // Find nearest peak within a snap window
    int32 BestIndex = -1;
    float MinDistance = 0.35f; // Snap threshold in ppm

    for (int32 i = 0; i < CachedPeaks.Num(); ++i)
    {
        const float Dist = FMath::Abs(CachedPeaks[i].ChemicalShiftPpm - CursorHoverPpm);
        if (Dist < MinDistance)
        {
            MinDistance = Dist;
            BestIndex = i;
        }
    }

    if (BestIndex != -1)
    {
        SelectedPeakIndex = BestIndex;
    }
}

void ULabcraftSliceSpectrometerWidget::SelectNextPeak()
{
    if (CachedPeaks.Num() == 0)
    {
        return;
    }

    SelectedPeakIndex = (SelectedPeakIndex + 1) % CachedPeaks.Num();
}

void ULabcraftSliceSpectrometerWidget::SelectPreviousPeak()
{
    if (CachedPeaks.Num() == 0)
    {
        return;
    }

    SelectedPeakIndex = (SelectedPeakIndex - 1 + CachedPeaks.Num()) % CachedPeaks.Num();
}

FVSSpectralPeak ULabcraftSliceSpectrometerWidget::GetSelectedPeak() const
{
    if (HasActiveSelection())
    {
        return CachedPeaks[SelectedPeakIndex];
    }

    FVSSpectralPeak EmptyPeak;
    return EmptyPeak;
}

bool ULabcraftSliceSpectrometerWidget::ConfirmSelectedPeak(float& OutPurity)
{
    OutPurity = 0.0f;

    if (!HasActiveSelection())
    {
        VerificationStatusMessage = TEXT("No peak selected. Hover and click or cycle peaks with D-Pad/Keys.");
        return false;
    }

    const FVSSpectralPeak CurrentPeak = GetSelectedPeak();

    // Check with the GameMode scenario
    UWorld* World = GetWorld();
    if (World)
    {
        ALabcraftVerticalSliceGameMode* GM = Cast<ALabcraftVerticalSliceGameMode>(UGameplayStatics::GetGameMode(World));
        if (GM)
        {
            const bool bSuccess = GM->SubmitSpectralPeakSelection(CurrentPeak.ChemicalShiftPpm, 0.15f);
            if (bSuccess)
            {
                bVerificationPassed = true;
                OutPurity = GM->GetScenario() ? GM->GetScenario()->GetConversionPercentage() : 98.2f;
                VerificationStatusMessage = FString::Printf(TEXT("SUCCESS: Methyl Salicylate confirmed! Peak: %.2f ppm (%s). Measured Purity: %.1f%%. +350 XP!"),
                    CurrentPeak.ChemicalShiftPpm, *CurrentPeak.Assignment, OutPurity);
                return true;
            }
        }
    }

    // Fallback if standalone: evaluate peak assignment
    if (FMath::Abs(CurrentPeak.ChemicalShiftPpm - 3.92f) <= 0.15f)
    {
        bVerificationPassed = true;
        OutPurity = 98.2f;
        VerificationStatusMessage = TEXT("SUCCESS: Methyl Salicylate (-COOCH3) confirmed at 3.92 ppm. Synthesis Complete!");
        return true;
    }

    VerificationStatusMessage = FString::Printf(TEXT("Unmatched peak at %.2f ppm (%s). Select the Methyl Ester singlet at 3.92 ppm."),
        CurrentPeak.ChemicalShiftPpm, *CurrentPeak.Assignment);
    return false;
}
