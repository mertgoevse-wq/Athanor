// VERTICAL SLICE - NOT FOR PRODUCTION
// Validation Question: Does a player, starting from nothing, experience the scientific authenticity and discovery of real organic synthesis within 4 minutes, without developer guidance — and can we execute this complete loop at representative Unreal Engine quality?
// Date: 2026-11-18

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "LabcraftSynthesisScenario.generated.h"

UENUM(BlueprintType)
enum class EVSSynthesisStage : uint8
{
    NotStarted          UMETA(DisplayName = "Not Started"),
    AssemblingGlassware UMETA(DisplayName = "1. Assemble Apparatus (ASTM 24/40)"),
    DispensingReagents  UMETA(DisplayName = "2. Dispense Reagents (Salicylic Acid + MeOH)"),
    RegulatingThermal   UMETA(DisplayName = "3. Regulate Heating (Mantle 85°C Reflux)"),
    RunningKinetics     UMETA(DisplayName = "4. Reaction In Progress (100 Hz Substepping)"),
    AnalyzingSpectrum   UMETA(DisplayName = "5. NMR Spectral Verification"),
    Completed           UMETA(DisplayName = "6. Synthesis Complete & Level Up")
};

USTRUCT(BlueprintType)
struct FVSSpectralPeak
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Spectroscopy")
    float ChemicalShiftPpm = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Spectroscopy")
    float IntegralArea = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Spectroscopy")
    FString Multiplicity = TEXT("s");

    UPROPERTY(BlueprintReadOnly, Category = "Spectroscopy")
    FString Assignment = TEXT("");
};

UCLASS(BlueprintType)
class ULabcraftSynthesisScenario : public UObject
{
    GENERATED_BODY()

public:
    ULabcraftSynthesisScenario();

    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    void InitializeScenario();

    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    bool AttemptJointSnap(FName MaleJointId, FName FemaleJointId);

    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    bool TransferReagent(const FString& CompoundName, double MolesRequested, double& OutMolesTransferred);

    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    void SetHeatingMantlePower(float PowerNormalized); // 0.0 to 1.0 -> 20C to 120C

    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    void TickSynthesis(float DeltaTime);

    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    TArray<FVSSpectralPeak> GenerateH1NMRSpectrum() const;

    UFUNCTION(BlueprintCallable, Category = "Labcraft|VerticalSlice")
    bool VerifySpectralPurity(float SelectedPeakPpm, float IntegralTolerance, float& OutMeasuredPurity);

    // State Accessors
    UFUNCTION(BlueprintPure, Category = "Labcraft|VerticalSlice")
    EVSSynthesisStage GetCurrentStage() const { return CurrentStage; }

    UFUNCTION(BlueprintPure, Category = "Labcraft|VerticalSlice")
    float GetCoreTemperatureCelsius() const { return CoreTemperatureC; }

    UFUNCTION(BlueprintPure, Category = "Labcraft|VerticalSlice")
    float GetVaporPressureAtm() const { return VaporPressureAtm; }

    UFUNCTION(BlueprintPure, Category = "Labcraft|VerticalSlice")
    float GetConversionPercentage() const;

    UFUNCTION(BlueprintPure, Category = "Labcraft|VerticalSlice")
    bool IsCondenserAttached() const { return bCondenserAttached; }

    UFUNCTION(BlueprintPure, Category = "Labcraft|VerticalSlice")
    float GetTotalElapsedSeconds() const { return TotalElapsedSeconds; }

private:
    EVSSynthesisStage CurrentStage;

    // Apparatus DAG state (ADR-0002)
    bool bFlaskSeatedOnMantle;
    bool bCondenserAttached;

    // Chemical Inventory & Moles (ADR-0003)
    double MolesSalicylicAcid;
    double MolesMethanol;
    double MolesSulfuricAcid;
    double MolesMethylSalicylate;
    double MolesWater;

    // Thermal boundary network (ADR-0001)
    float TargetMantleTempC;
    float MantleTempC;
    float CoreTemperatureC;
    float VaporPressureAtm;

    // Kinetics parameters: Arrhenius k = A * exp(-Ea / RT)
    const double PreExponentialA = 1.2e7;     // L / (mol * s)
    const double ActivationEnergyJ = 58200.0; // 58.2 kJ/mol
    const double EnthalpyOfReactionJ = -12400.0; // Exothermic -12.4 kJ/mol
    const double GasConstantR = 8.314462618;

    float SubstepAccumulator;
    float TotalElapsedSeconds;
    bool bOverpressureWarned;
};
