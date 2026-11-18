// VERTICAL SLICE - NOT FOR PRODUCTION
// Validation Question: Does a player, starting from nothing, experience the scientific authenticity and discovery of real organic synthesis within 4 minutes, without developer guidance — and can we execute this complete loop at representative Unreal Engine quality?
// Date: 2026-11-18

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LabcraftSynthesisScenario.h"
#include "LabcraftSliceSpectrometerWidget.generated.h"

/**
 * Interactive 2D 1H-NMR Spectrometer Widget (IP-05).
 * Enables ROI zoom, cursor chemical shift readout, integration calculation,
 * and peak selection to verify synthesized product structure.
 */
UCLASS()
class ULabcraftSliceSpectrometerWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    ULabcraftSliceSpectrometerWidget(const FObjectInitializer& ObjectInitializer);

    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spectroscopy")
    void LoadSpectrumData(const TArray<FVSSpectralPeak>& InPeaks);

    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spectroscopy")
    void SetZoomRange(float MinPpm, float MaxPpm);

    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spectroscopy")
    void SelectPeakAtCursor(float CursorNormalizedX);

    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spectroscopy")
    void SelectNextPeak();

    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spectroscopy")
    void SelectPreviousPeak();

    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spectroscopy")
    bool ConfirmSelectedPeak(float& OutPurity);

    // Coordinate conversions (NMR standard: 14 ppm on left to 0 ppm on right)
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spectroscopy")
    float PpmToNormalizedX(float Ppm) const;

    UFUNCTION(BlueprintPure, Category = "Labcraft|Spectroscopy")
    float NormalizedXToPpm(float NormalizedX) const;

    UFUNCTION(BlueprintPure, Category = "Labcraft|Spectroscopy")
    FVSSpectralPeak GetSelectedPeak() const;

    UFUNCTION(BlueprintPure, Category = "Labcraft|Spectroscopy")
    bool HasActiveSelection() const { return SelectedPeakIndex >= 0 && SelectedPeakIndex < CachedPeaks.Num(); }

    UPROPERTY(BlueprintReadOnly, Category = "Labcraft|Spectroscopy")
    float CurrentMinPpm;

    UPROPERTY(BlueprintReadOnly, Category = "Labcraft|Spectroscopy")
    float CurrentMaxPpm;

    UPROPERTY(BlueprintReadOnly, Category = "Labcraft|Spectroscopy")
    int32 SelectedPeakIndex;

    UPROPERTY(BlueprintReadOnly, Category = "Labcraft|Spectroscopy")
    float CursorHoverPpm;

    UPROPERTY(BlueprintReadOnly, Category = "Labcraft|Spectroscopy")
    TArray<FVSSpectralPeak> CachedPeaks;

    UPROPERTY(BlueprintReadOnly, Category = "Labcraft|Spectroscopy")
    FString VerificationStatusMessage;

    UPROPERTY(BlueprintReadOnly, Category = "Labcraft|Spectroscopy")
    bool bVerificationPassed;

protected:
    virtual void NativeConstruct() override;
};
