// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "UI/LabcraftHUDWidget.h"
#include "RPG/LabcraftCharacterAttributes.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Validates player HUD widget telemetry normalization, Torricelli spill warnings,
 * Rune-style XP notification banner queueing, and composition fraction formatting.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftHUDNavigationAndTelemetryTest, "Labcraft.UI.HUDNavigationAndTelemetry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLabcraftHUDNavigationAndTelemetryTest::RunTest(const FString& Parameters)
{
	// =========================================================================
	// 1. Telemetry Normalization (Temperature, Pressure, Fill Fraction)
	// =========================================================================
	{
		// Temperature conversions
		const float ZeroCelsiusInK = 273.15f;
		const float CalcCelsius = ULabcraftHUDWidget::ConvertKelvinToCelsius(ZeroCelsiusInK);
		TestNearlyEqual(TEXT("273.15 K converts to 0.0 C"), CalcCelsius, 0.0f, 0.001f);

		const float BoilingC = 100.0f;
		const float CalcKelvin = ULabcraftHUDWidget::ConvertCelsiusToKelvin(BoilingC);
		TestNearlyEqual(TEXT("100.0 C converts to 373.15 K"), CalcKelvin, 373.15f, 0.001f);

		// Temperature normalization in standard range [273.15 K, 673.15 K]
		const float NormTempMin = ULabcraftHUDWidget::NormalizeTemperature(273.15f, 273.15f, 673.15f);
		TestNearlyEqual(TEXT("Min temperature normalizes to 0.0"), NormTempMin, 0.0f, 0.001f);

		const float NormTempMid = ULabcraftHUDWidget::NormalizeTemperature(473.15f, 273.15f, 673.15f);
		TestNearlyEqual(TEXT("Mid temperature normalizes to 0.5"), NormTempMid, 0.5f, 0.001f);

		const float NormTempMax = ULabcraftHUDWidget::NormalizeTemperature(673.15f, 273.15f, 673.15f);
		TestNearlyEqual(TEXT("Max temperature normalizes to 1.0"), NormTempMax, 1.0f, 0.001f);

		const float NormTempOOB = ULabcraftHUDWidget::NormalizeTemperature(900.0f, 273.15f, 673.15f);
		TestEqual(TEXT("Over-range temperature clamps to 1.0"), NormTempOOB, 1.0f);

		// Pressure normalization in range [0.0 bar, 10.0 bar]
		const float NormPressureAtm = ULabcraftHUDWidget::NormalizePressure(1.01325f, 0.0f, 10.0f);
		TestNearlyEqual(TEXT("1 atm (1.01325 bar) normalizes to ~0.1013"), NormPressureAtm, 0.101325f, 0.001f);

		const float NormPressureHigh = ULabcraftHUDWidget::NormalizePressure(5.0f, 0.0f, 10.0f);
		TestNearlyEqual(TEXT("5 bar normalizes to 0.5"), NormPressureHigh, 0.5f, 0.001f);

		// Fill fraction normalization
		const float FillHalf = ULabcraftHUDWidget::NormalizeFillFraction(0.25f, 0.5f);
		TestNearlyEqual(TEXT("0.25 L in 0.5 L vessel is 0.5 fill fraction"), FillHalf, 0.5f, 0.001f);

		const float FillFull = ULabcraftHUDWidget::NormalizeFillFraction(0.5f, 0.5f);
		TestNearlyEqual(TEXT("0.5 L in 0.5 L vessel is 1.0 fill fraction"), FillFull, 1.0f, 0.001f);

		const float FillOver = ULabcraftHUDWidget::NormalizeFillFraction(0.8f, 0.5f);
		TestEqual(TEXT("Overflow fill fraction clamps to 1.0"), FillOver, 1.0f);
	}

	// =========================================================================
	// 2. Torricelli Spill Warning Trigger Calculation
	// =========================================================================
	{
		const float SpillThresholdDeg = 60.0f;

		// Safe tilt: 30 degrees (50% of threshold) -> no warning, no critical alert
		bool bCritAlert = false;
		bool bWarning = ULabcraftHUDWidget::CalculateSpillWarning(30.0f, SpillThresholdDeg, bCritAlert);
		TestFalse(TEXT("Safe tilt (50%) has no warning"), bWarning);
		TestFalse(TEXT("Safe tilt has no critical alert"), bCritAlert);

		// Caution tilt: 48 degrees (80% of threshold) -> warning active, but not critical (>90%)
		bWarning = ULabcraftHUDWidget::CalculateSpillWarning(48.0f, SpillThresholdDeg, bCritAlert);
		TestTrue(TEXT("80% tilt triggers caution spill warning"), bWarning);
		TestFalse(TEXT("80% tilt is below 90% critical threshold"), bCritAlert);

		// Critical danger tilt: 55 degrees (91.67% of threshold) -> red alert!
		bWarning = ULabcraftHUDWidget::CalculateSpillWarning(55.0f, SpillThresholdDeg, bCritAlert);
		TestTrue(TEXT(">90% tilt triggers spill warning"), bWarning);
		TestTrue(TEXT(">90% tilt triggers critical red alert"), bCritAlert);

		// Zero threshold safety check
		bWarning = ULabcraftHUDWidget::CalculateSpillWarning(10.0f, 0.0f, bCritAlert);
		TestFalse(TEXT("Zero spill threshold handled safely without division by zero"), bWarning);
		TestFalse(TEXT("Zero threshold critical alert false"), bCritAlert);
	}

	// =========================================================================
	// 3. Rune-Style XP Banner Formatting and Queueing
	// =========================================================================
	{
		// Level Up banner text verification
		const FString LevelUpBanner = ULabcraftHUDWidget::FormatXPBanner(TEXT("Finger-Fitness"), 120.0f, true, 42, 43);
		TestEqual(TEXT("Level up banner text matches spec"), LevelUpBanner, TEXT("+120 XP [Level Up: 42 -> 43]"));

		// Standard XP gain without level up
		const FString GainXPBanner = ULabcraftHUDWidget::FormatXPBanner(TEXT("Chemical Intuition"), 75.0f, false, 10, 10);
		TestEqual(TEXT("Standard XP banner includes skill name"), GainXPBanner, TEXT("+75 XP [Chemical Intuition]"));

		const FString PilferBanner = ULabcraftHUDWidget::FormatXPBanner(TEXT("Pilfering"), 250.0f, false, 5, 5);
		TestEqual(TEXT("Pilfering XP banner formatting"), PilferBanner, TEXT("+250 XP [Pilfering]"));

		// Headless queueing verification on widget instance
		ULabcraftHUDWidget* HUDWidget = NewObject<ULabcraftHUDWidget>();
		TestNotNull(TEXT("HUD widget allocated headlessly"), HUDWidget);
		TestFalse(TEXT("Initially no active XP banner"), HUDWidget->HasActiveXPBanner());
		TestEqual(TEXT("Initially 0 queued banners"), HUDWidget->GetQueuedXPBannerCount(), 0);

		// Queue first banner -> becomes active immediately
		HUDWidget->QueueXPNotification(TEXT("Finger-Fitness"), 120.0f, true, 42, 43, 3.0f);
		TestTrue(TEXT("First banner is immediately active"), HUDWidget->HasActiveXPBanner());
		TestEqual(TEXT("Active banner text formatted"), HUDWidget->GetActiveXPBanner().FormattedBannerText, TEXT("+120 XP [Level Up: 42 -> 43]"));
		TestEqual(TEXT("Queue is empty (1 currently active)"), HUDWidget->GetQueuedXPBannerCount(), 0);

		// Queue second banner -> appended to queue
		HUDWidget->QueueXPNotification(TEXT("Chemical Intuition"), 50.0f, false, 15, 15, 3.0f);
		TestTrue(TEXT("First banner still active"), HUDWidget->HasActiveXPBanner());
		TestEqual(TEXT("Queue holds 1 pending banner"), HUDWidget->GetQueuedXPBannerCount(), 1);

		// Advance time by 1.5s -> first banner still active
		HUDWidget->AdvanceXPQueue(1.5f);
		TestTrue(TEXT("Banner still active after partial time"), HUDWidget->HasActiveXPBanner());
		TestNearlyEqual(TEXT("Remaining time decreased"), HUDWidget->GetActiveXPBanner().RemainingSeconds, 1.5f, 0.01f);

		// Advance time by another 1.6s -> first banner expires, second banner popped
		HUDWidget->AdvanceXPQueue(1.6f);
		TestTrue(TEXT("Second banner popped into active slot"), HUDWidget->HasActiveXPBanner());
		TestEqual(TEXT("Second banner text active"), HUDWidget->GetActiveXPBanner().FormattedBannerText, TEXT("+50 XP [Chemical Intuition]"));
		TestEqual(TEXT("Queue now empty"), HUDWidget->GetQueuedXPBannerCount(), 0);

		// Advance time by 3.1s -> second banner expires
		HUDWidget->AdvanceXPQueue(3.1f);
		TestFalse(TEXT("All banners cleared"), HUDWidget->HasActiveXPBanner());
	}

	// =========================================================================
	// 4. Chemical Composition Fraction Formatting and Top Components Filtering
	// =========================================================================
	{
		// String formatting
		const FString FormattedEthanol = ULabcraftHUDWidget::FormatComponentFraction(TEXT("Ethanol"), 0.785f);
		TestEqual(TEXT("Component fraction formatted to percentage"), FormattedEthanol, TEXT("Ethanol: 78.5%"));

		const FString FormattedWater = ULabcraftHUDWidget::FormatComponentFraction(TEXT("Water"), 0.215f);
		TestEqual(TEXT("Water fraction formatted"), FormattedWater, TEXT("Water: 21.5%"));

		// Top 4 extraction from 6 candidate components
		TArray<FChemicalComponentTelemetry> RawList;
		RawList.Add(FChemicalComponentTelemetry(TEXT("Water"), 0.10f));
		RawList.Add(FChemicalComponentTelemetry(TEXT("Ethanol"), 0.45f));
		RawList.Add(FChemicalComponentTelemetry(TEXT("Acetone"), 0.05f));
		RawList.Add(FChemicalComponentTelemetry(TEXT("Methanol"), 0.25f));
		RawList.Add(FChemicalComponentTelemetry(TEXT("Pyridine"), 0.02f));
		RawList.Add(FChemicalComponentTelemetry(TEXT("EthylAcetate"), 0.13f));

		const TArray<FChemicalComponentTelemetry> TopList = ULabcraftHUDWidget::ExtractTopComponents(RawList, 4);

		TestEqual(TEXT("Extracted exactly top 4 components"), TopList.Num(), 4);
		TestEqual(TEXT("1st is highest: Ethanol (0.45)"), TopList[0].ComponentName, TEXT("Ethanol"));
		TestEqual(TEXT("2nd is Methanol (0.25)"), TopList[1].ComponentName, TEXT("Methanol"));
		TestEqual(TEXT("3rd is EthylAcetate (0.13)"), TopList[2].ComponentName, TEXT("EthylAcetate"));
		TestEqual(TEXT("4th is Water (0.10)"), TopList[3].ComponentName, TEXT("Water"));
	}

	// =========================================================================
	// 5. Perspective Crosshair and Contextual Interaction Prompts
	// =========================================================================
	{
		const FString JointPrompt = ULabcraftHUDWidget::FormatInteractionPrompt(TEXT("E"), TEXT("Connect joint [24/40 Female] to [24/40 Male]"));
		TestEqual(TEXT("Joint prompt formatted"), JointPrompt, TEXT("E: Connect joint [24/40 Female] to [24/40 Male]"));

		const FString PourPrompt = ULabcraftHUDWidget::FormatInteractionPrompt(TEXT("Hold LMB"), TEXT("Pour liquid"));
		TestEqual(TEXT("Pour prompt formatted"), PourPrompt, TEXT("Hold LMB: Pour liquid"));

		const FString BurnerPrompt = ULabcraftHUDWidget::FormatInteractionPrompt(TEXT("RMB"), TEXT("Ignite spirit burner"));
		TestEqual(TEXT("Burner prompt formatted"), BurnerPrompt, TEXT("RMB: Ignite spirit burner"));

		// Widget state testing
		ULabcraftHUDWidget* HUDWidget = NewObject<ULabcraftHUDWidget>();
		HUDWidget->SetInteractionPrompt(TEXT("E"), TEXT("Connect joint [24/40 Female] to [24/40 Male]"));
		TestTrue(TEXT("Interaction prompt visible"), HUDWidget->GetInteractionPromptData().bIsVisible);
		TestEqual(TEXT("Interaction prompt matches formatted string"), HUDWidget->GetInteractionPromptData().FormattedPrompt, JointPrompt);

		HUDWidget->ClearInteractionPrompt();
		TestFalse(TEXT("Interaction prompt hidden on clear"), HUDWidget->GetInteractionPromptData().bIsVisible);
		TestTrue(TEXT("Interaction prompt string emptied"), HUDWidget->GetInteractionPromptData().FormattedPrompt.IsEmpty());
	}

	// =========================================================================
	// 6. Honor vs Suspicion Bi-directional Indicator
	// =========================================================================
	{
		// High honor (+80), zero suspicion (0) -> Net score +80 (Emerald Green)
		const float NetHighHonor = ULabcraftHUDWidget::CalculateReputationNetScore(80.0f, 0.0f);
		TestEqual(TEXT("High honor yields +80"), NetHighHonor, 80.0f);
		const FLinearColor ColorHonor = ULabcraftHUDWidget::CalculateReputationColor(NetHighHonor);
		TestTrue(TEXT("Honor indicator is primarily green"), ColorHonor.G > ColorHonor.R && ColorHonor.G > ColorHonor.B);

		// High suspicion (90), zero honor (0) -> Net score -90 (Purple / Crimson)
		const float NetHighSuspicion = ULabcraftHUDWidget::CalculateReputationNetScore(0.0f, 90.0f);
		TestEqual(TEXT("High suspicion yields -90"), NetHighSuspicion, -90.0f);
		const FLinearColor ColorSuspicion = ULabcraftHUDWidget::CalculateReputationColor(NetHighSuspicion);
		TestTrue(TEXT("Suspicion indicator has red/purple dominance"), ColorSuspicion.R > ColorSuspicion.G);

		// Bound clamping check (-150 honor, +150 suspicion)
		const float ClampedScore = ULabcraftHUDWidget::CalculateReputationNetScore(-150.0f, 150.0f);
		TestEqual(TEXT("Net score clamped at -100 minimum"), ClampedScore, -100.0f);
	}

	return true;
}

#endif
