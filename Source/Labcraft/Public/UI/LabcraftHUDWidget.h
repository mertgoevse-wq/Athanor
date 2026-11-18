// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LabcraftHUDWidget.generated.h"

class AGlasswareItemActor;
class AApparatusAssemblyActor;
class ULabcraftCharacterAttributes;

/**
 * Chemical component telemetry for HUD breakdown display.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FChemicalComponentTelemetry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	FString ComponentName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	float MolarFraction;

	FChemicalComponentTelemetry()
		: ComponentName(TEXT(""))
		, MolarFraction(0.0f)
	{
	}

	FChemicalComponentTelemetry(const FString& InName, float InFraction)
		: ComponentName(InName)
		, MolarFraction(InFraction)
	{
	}
};

/**
 * Vessel telemetry data including temperature, pressure, fill fraction, pH, and spill alerts.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FVesselTelemetryData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	float TemperatureK;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	float TemperatureC;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	float PressureBar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	float FillFraction; // 0.0 to 1.0

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	float pHScale; // 0.0 to 14.0

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	float CurrentTiltDegrees;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	float SpillThresholdDegrees;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	bool bSpillWarningActive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	bool bSpillCriticalAlert; // Tilt > 90% of threshold

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telemetry")
	TArray<FChemicalComponentTelemetry> TopComponents; // Top 4 components

	FVesselTelemetryData()
		: TemperatureK(293.15f)
		, TemperatureC(20.0f)
		, PressureBar(1.01325f)
		, FillFraction(0.0f)
		, pHScale(7.0f)
		, CurrentTiltDegrees(0.0f)
		, SpillThresholdDegrees(85.0f)
		, bSpillWarningActive(false)
		, bSpillCriticalAlert(false)
	{
	}
};

/**
 * Toast notification for Rune-style skill progression.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FXPNotificationBanner
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	FString SkillName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	float XPAmount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	bool bDidLevelUp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 PreviousLevel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 NewLevel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	FString FormattedBannerText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	float DurationSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	float RemainingSeconds;

	FXPNotificationBanner()
		: SkillName(TEXT(""))
		, XPAmount(0.0f)
		, bDidLevelUp(false)
		, PreviousLevel(1)
		, NewLevel(1)
		, FormattedBannerText(TEXT(""))
		, DurationSeconds(3.5f)
		, RemainingSeconds(3.5f)
	{
	}
};

/**
 * Contextual crosshair prompt for raycast interaction inspection.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FInteractionPromptData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bIsVisible;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FString ActionKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FString ActionDescription;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FString FormattedPrompt;

	FInteractionPromptData()
		: bIsVisible(false)
		, ActionKey(TEXT(""))
		, ActionDescription(TEXT(""))
		, FormattedPrompt(TEXT(""))
	{
	}
};

/**
 * Honor vs Suspicion bi-directional indicator (-100 to +100).
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FReputationIndicatorData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reputation")
	float ScientificHonor; // -100 to +100

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reputation")
	float LocalSuspicion; // 0 to 100

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reputation")
	float NetScore; // -100 to +100 (Honor minus Suspicion normalized)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reputation")
	FLinearColor DynamicColor;

	FReputationIndicatorData()
		: ScientificHonor(0.0f)
		, LocalSuspicion(0.0f)
		, NetScore(0.0f)
		, DynamicColor(FLinearColor(0.2f, 0.8f, 0.2f, 1.0f))
	{
	}
};

/**
 * Player HUD Widget architecture for First-Person and Third-Person Chemistry modes.
 * Displays real-time chemical reaction telemetry, Torricelli spill warnings, and Rune-style skill progression.
 * Designed with pure C++ mathematical logic testable without Slate viewport instantiation.
 */
UCLASS()
class LABCRAFT_API ULabcraftHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	ULabcraftHUDWidget(const FObjectInitializer& ObjectInitializer);

	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// Telemetry updates
	UFUNCTION(BlueprintCallable, Category = "HUD|Telemetry")
	void UpdateTelemetryFromGlassware(const AGlasswareItemActor* GlasswareActor);

	UFUNCTION(BlueprintCallable, Category = "HUD|Telemetry")
	void UpdateTelemetryFromAssembly(const AApparatusAssemblyActor* AssemblyActor);

	UFUNCTION(BlueprintCallable, Category = "HUD|RPG")
	void UpdateRPGAttributes(const ULabcraftCharacterAttributes* Attributes);

	UFUNCTION(BlueprintCallable, Category = "HUD|Telemetry")
	void SetManualTelemetry(float TempK, float PressureBar, float FillFraction, float pH, float TiltDeg, float SpillThresholdDeg);

	UFUNCTION(BlueprintCallable, Category = "HUD|Telemetry")
	void SetChemicalComponents(const TArray<FChemicalComponentTelemetry>& InComponents);

	// Contextual Crosshair and Interaction Prompt
	UFUNCTION(BlueprintCallable, Category = "HUD|Interaction")
	void SetInteractionPrompt(const FString& KeyBinding, const FString& ActionText);

	UFUNCTION(BlueprintCallable, Category = "HUD|Interaction")
	void ClearInteractionPrompt();

	// Rune-Style XP Progression Banners
	UFUNCTION(BlueprintCallable, Category = "HUD|Progression")
	void QueueXPNotification(const FString& SkillName, float AmountXP, bool bDidLevelUp, int32 PrevLevel, int32 NewLevel, float DurationSeconds = 3.5f);

	UFUNCTION(BlueprintCallable, Category = "HUD|Progression")
	void AdvanceXPQueue(float DeltaSeconds);

	// Pure C++ Pure Calculation / Formatting Helpers (Headless automation friendly)
	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static float ConvertKelvinToCelsius(float TempK);

	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static float ConvertCelsiusToKelvin(float TempC);

	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static float NormalizeTemperature(float TempK, float MinK = 273.15f, float MaxK = 673.15f);

	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static float NormalizePressure(float PressureBar, float MinBar = 0.0f, float MaxBar = 10.0f);

	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static float NormalizeFillFraction(float VolumeL, float MaxCapacityL);

	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static bool CalculateSpillWarning(float CurrentTiltDeg, float SpillThresholdDeg, bool& bOutCriticalAlert);

	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static FString FormatXPBanner(const FString& SkillName, float AmountXP, bool bDidLevelUp, int32 PrevLevel, int32 NewLevel);

	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static FString FormatComponentFraction(const FString& ComponentName, float MolarFraction);

	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static TArray<FChemicalComponentTelemetry> ExtractTopComponents(const TArray<FChemicalComponentTelemetry>& InComponents, int32 MaxCount = 4);

	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static float CalculateReputationNetScore(float Honor, float Suspicion);

	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static FLinearColor CalculateReputationColor(float NetScore);

	UFUNCTION(BlueprintPure, Category = "HUD|Calculations")
	static FString FormatInteractionPrompt(const FString& KeyBinding, const FString& ActionText);

	// Getters for Blueprint/CommonUI binding and unit testing
	UFUNCTION(BlueprintPure, Category = "HUD|State")
	const FVesselTelemetryData& GetTelemetryData() const { return TelemetryData; }

	UFUNCTION(BlueprintPure, Category = "HUD|State")
	const FXPNotificationBanner& GetActiveXPBanner() const { return ActiveXPBanner; }

	UFUNCTION(BlueprintPure, Category = "HUD|State")
	bool HasActiveXPBanner() const { return bHasActiveBanner; }

	UFUNCTION(BlueprintPure, Category = "HUD|State")
	int32 GetQueuedXPBannerCount() const { return XPNotificationQueue.Num(); }

	UFUNCTION(BlueprintPure, Category = "HUD|State")
	const FInteractionPromptData& GetInteractionPromptData() const { return InteractionPromptData; }

	UFUNCTION(BlueprintPure, Category = "HUD|State")
	const FReputationIndicatorData& GetReputationData() const { return ReputationData; }

protected:
	UPROPERTY(BlueprintReadOnly, Category = "HUD|State")
	FVesselTelemetryData TelemetryData;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|State")
	FInteractionPromptData InteractionPromptData;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|State")
	FReputationIndicatorData ReputationData;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|State")
	FXPNotificationBanner ActiveXPBanner;

	UPROPERTY(BlueprintReadOnly, Category = "HUD|State")
	bool bHasActiveBanner;

	UPROPERTY()
	TArray<FXPNotificationBanner> XPNotificationQueue;
};
