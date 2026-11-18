// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/LabcraftHUDWidget.h"
#include "Glassware/GlasswareItemActor.h"
#include "Glassware/ApparatusAssemblyActor.h"
#include "RPG/LabcraftCharacterAttributes.h"

ULabcraftHUDWidget::ULabcraftHUDWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, bHasActiveBanner(false)
{
}

void ULabcraftHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bHasActiveBanner = false;
	XPNotificationQueue.Empty();
}

void ULabcraftHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	AdvanceXPQueue(InDeltaTime);
}

void ULabcraftHUDWidget::UpdateTelemetryFromGlassware(const AGlasswareItemActor* GlasswareActor)
{
	if (!GlasswareActor)
	{
		return;
	}

	const FVector UpVector = GlasswareActor->GetActorUpVector();
	const double DotUp = FVector::DotProduct(UpVector, FVector::UpVector);
	const float TiltAngleDeg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(DotUp, -1.0, 1.0)));
	const float SpillThresh = GlasswareActor->CalculateSpillThresholdDegrees();

	SetManualTelemetry(293.15f, 1.01325f, 0.5f, 7.0f, TiltAngleDeg, SpillThresh);
}

void ULabcraftHUDWidget::UpdateTelemetryFromAssembly(const AApparatusAssemblyActor* AssemblyActor)
{
	if (!AssemblyActor)
	{
		return;
	}

	const float TempK = AssemblyActor->bHeatingActive ? 373.15f : 293.15f;
	constexpr float Pressure = 1.01325f;

	if (AssemblyActor->BoilingVessel)
	{
		const FVector UpVector = AssemblyActor->BoilingVessel->GetActorUpVector();
		const double DotUp = FVector::DotProduct(UpVector, FVector::UpVector);
		const float TiltAngleDeg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(DotUp, -1.0, 1.0)));
		const float SpillThresh = AssemblyActor->BoilingVessel->CalculateSpillThresholdDegrees();
		SetManualTelemetry(TempK, Pressure, 0.5f, 7.0f, TiltAngleDeg, SpillThresh);
	}
	else
	{
		SetManualTelemetry(TempK, Pressure, 0.0f, 7.0f, 0.0f, 90.0f);
	}
}

void ULabcraftHUDWidget::UpdateRPGAttributes(const ULabcraftCharacterAttributes* Attributes)
{
	if (!Attributes)
	{
		return;
	}

	ReputationData.ScientificHonor = Attributes->ScientificHonor;
	ReputationData.LocalSuspicion = Attributes->LocalSuspicion;
	ReputationData.NetScore = CalculateReputationNetScore(Attributes->ScientificHonor, Attributes->LocalSuspicion);
	ReputationData.DynamicColor = CalculateReputationColor(ReputationData.NetScore);
}

void ULabcraftHUDWidget::SetManualTelemetry(float TempK, float PressureBar, float FillFraction, float pH, float TiltDeg, float SpillThresholdDeg)
{
	TelemetryData.TemperatureK = TempK;
	TelemetryData.TemperatureC = ConvertKelvinToCelsius(TempK);
	TelemetryData.PressureBar = PressureBar;
	TelemetryData.FillFraction = FMath::Clamp(FillFraction, 0.0f, 1.0f);
	TelemetryData.pHScale = FMath::Clamp(pH, 0.0f, 14.0f);
	TelemetryData.CurrentTiltDegrees = TiltDeg;
	TelemetryData.SpillThresholdDegrees = SpillThresholdDeg;

	bool bCrit = false;
	TelemetryData.bSpillWarningActive = CalculateSpillWarning(TiltDeg, SpillThresholdDeg, bCrit);
	TelemetryData.bSpillCriticalAlert = bCrit;
}

void ULabcraftHUDWidget::SetChemicalComponents(const TArray<FChemicalComponentTelemetry>& InComponents)
{
	TelemetryData.TopComponents = ExtractTopComponents(InComponents, 4);
}

void ULabcraftHUDWidget::SetInteractionPrompt(const FString& KeyBinding, const FString& ActionText)
{
	InteractionPromptData.bIsVisible = true;
	InteractionPromptData.ActionKey = KeyBinding;
	InteractionPromptData.ActionDescription = ActionText;
	InteractionPromptData.FormattedPrompt = FormatInteractionPrompt(KeyBinding, ActionText);
}

void ULabcraftHUDWidget::ClearInteractionPrompt()
{
	InteractionPromptData.bIsVisible = false;
	InteractionPromptData.ActionKey = TEXT("");
	InteractionPromptData.ActionDescription = TEXT("");
	InteractionPromptData.FormattedPrompt = TEXT("");
}

void ULabcraftHUDWidget::QueueXPNotification(const FString& SkillName, float AmountXP, bool bDidLevelUp, int32 PrevLevel, int32 NewLevel, float DurationSeconds)
{
	FXPNotificationBanner Banner;
	Banner.SkillName = SkillName;
	Banner.XPAmount = AmountXP;
	Banner.bDidLevelUp = bDidLevelUp;
	Banner.PreviousLevel = PrevLevel;
	Banner.NewLevel = NewLevel;
	Banner.FormattedBannerText = FormatXPBanner(SkillName, AmountXP, bDidLevelUp, PrevLevel, NewLevel);
	Banner.DurationSeconds = DurationSeconds;
	Banner.RemainingSeconds = DurationSeconds;

	if (!bHasActiveBanner)
	{
		ActiveXPBanner = Banner;
		bHasActiveBanner = true;
	}
	else
	{
		XPNotificationQueue.Add(Banner);
	}
}

void ULabcraftHUDWidget::AdvanceXPQueue(float DeltaSeconds)
{
	if (!bHasActiveBanner)
	{
		return;
	}

	ActiveXPBanner.RemainingSeconds -= DeltaSeconds;
	if (ActiveXPBanner.RemainingSeconds <= 0.0f)
	{
		if (XPNotificationQueue.Num() > 0)
		{
			ActiveXPBanner = XPNotificationQueue[0];
			XPNotificationQueue.RemoveAt(0);
			bHasActiveBanner = true;
		}
		else
		{
			bHasActiveBanner = false;
		}
	}
}

float ULabcraftHUDWidget::ConvertKelvinToCelsius(float TempK)
{
	return TempK - 273.15f;
}

float ULabcraftHUDWidget::ConvertCelsiusToKelvin(float TempC)
{
	return TempC + 273.15f;
}

float ULabcraftHUDWidget::NormalizeTemperature(float TempK, float MinK, float MaxK)
{
	if (MaxK <= MinK) return 0.0f;
	return FMath::Clamp((TempK - MinK) / (MaxK - MinK), 0.0f, 1.0f);
}

float ULabcraftHUDWidget::NormalizePressure(float PressureBar, float MinBar, float MaxBar)
{
	if (MaxBar <= MinBar) return 0.0f;
	return FMath::Clamp((PressureBar - MinBar) / (MaxBar - MinBar), 0.0f, 1.0f);
}

float ULabcraftHUDWidget::NormalizeFillFraction(float VolumeL, float MaxCapacityL)
{
	if (MaxCapacityL <= 0.0f) return 0.0f;
	return FMath::Clamp(VolumeL / MaxCapacityL, 0.0f, 1.0f);
}

bool ULabcraftHUDWidget::CalculateSpillWarning(float CurrentTiltDeg, float SpillThresholdDeg, bool& bOutCriticalAlert)
{
	bOutCriticalAlert = false;
	if (SpillThresholdDeg <= 0.0f)
	{
		return false;
	}

	const float Ratio = CurrentTiltDeg / SpillThresholdDeg;
	if (Ratio >= 0.90f)
	{
		bOutCriticalAlert = true;
		return true;
	}
	else if (Ratio >= 0.75f)
	{
		return true;
	}

	return false;
}

FString ULabcraftHUDWidget::FormatXPBanner(const FString& SkillName, float AmountXP, bool bDidLevelUp, int32 PrevLevel, int32 NewLevel)
{
	if (bDidLevelUp)
	{
		return FString::Printf(TEXT("+%.0f XP [Level Up: %d -> %d]"), AmountXP, PrevLevel, NewLevel);
	}
	return FString::Printf(TEXT("+%.0f XP [%s]"), AmountXP, *SkillName);
}

FString ULabcraftHUDWidget::FormatComponentFraction(const FString& ComponentName, float MolarFraction)
{
	const float Percent = MolarFraction * 100.0f;
	return FString::Printf(TEXT("%s: %.1f%%"), *ComponentName, Percent);
}

TArray<FChemicalComponentTelemetry> ULabcraftHUDWidget::ExtractTopComponents(const TArray<FChemicalComponentTelemetry>& InComponents, int32 MaxCount)
{
	TArray<FChemicalComponentTelemetry> Sorted = InComponents;
	Sorted.Sort([](const FChemicalComponentTelemetry& A, const FChemicalComponentTelemetry& B) {
		return A.MolarFraction > B.MolarFraction;
	});

	if (Sorted.Num() > MaxCount)
	{
		Sorted.SetNum(MaxCount);
	}
	return Sorted;
}

float ULabcraftHUDWidget::CalculateReputationNetScore(float Honor, float Suspicion)
{
	// Honor is -100 to +100, Suspicion is 0 to 100
	return FMath::Clamp(Honor - Suspicion, -100.0f, 100.0f);
}

FLinearColor ULabcraftHUDWidget::CalculateReputationColor(float NetScore)
{
	if (NetScore >= 20.0f)
	{
		// Green - Respected Academic
		return FLinearColor(0.15f, 0.85f, 0.25f, 1.0f);
	}
	else if (NetScore <= -20.0f)
	{
		// Crimson / Purple - Underworld Clandestine
		return FLinearColor(0.85f, 0.15f, 0.25f, 1.0f);
	}
	// Amber - Neutral / Monitored
	return FLinearColor(0.95f, 0.75f, 0.15f, 1.0f);
}

FString ULabcraftHUDWidget::FormatInteractionPrompt(const FString& KeyBinding, const FString& ActionText)
{
	return FString::Printf(TEXT("%s: %s"), *KeyBinding, *ActionText);
}
