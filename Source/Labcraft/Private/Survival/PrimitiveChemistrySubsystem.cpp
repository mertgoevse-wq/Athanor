// Copyright Epic Games, Inc. All Rights Reserved.

#include "Survival/PrimitiveChemistrySubsystem.h"
#include "Kismet/KismetMathLibrary.h"

UPrimitiveChemistrySubsystem::UPrimitiveChemistrySubsystem()
{
}

void UPrimitiveChemistrySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UPrimitiveChemistrySubsystem::EnrichNiterBedOrganic(FNiterBedState& BedState, float NitrogenVolumeL)
{
	if (NitrogenVolumeL <= 0.0f)
	{
		return;
	}

	// Urine/manure organic nitrogen saturation addition
	const float Enrichment = (NitrogenVolumeL * 0.25f) / FMath::Max(BedState.CompostMassKg, 10.0f);
	BedState.NitrogenSaturation = FMath::Clamp(BedState.NitrogenSaturation + Enrichment, 0.0f, 1.0f);

	// Moisten bed
	BedState.MoistureContent = FMath::Clamp(BedState.MoistureContent + (NitrogenVolumeL * 0.02f), 0.1f, 0.9f);

	if (BedState.Stage == ENiterBedStage::UnseededCompost)
	{
		BedState.Stage = ENiterBedStage::NitrifyingBacterialAction;
	}
}

void UPrimitiveChemistrySubsystem::AdvanceCompostIncubation(FNiterBedState& BedState, float DeltaHours)
{
	if (BedState.Stage != ENiterBedStage::NitrifyingBacterialAction || DeltaHours <= 0.0f)
	{
		return;
	}

	// Biological nitrification thrives at 30-55% moisture
	float MoistureEfficiency = 1.0f;
	if (BedState.MoistureContent < 0.25f || BedState.MoistureContent > 0.65f)
	{
		MoistureEfficiency = 0.3f; // Too dry or waterlogged inhibits nitrifying bacteria
	}

	BedState.BacterialIncubationHours += DeltaHours;

	// Biological conversion rate of organic ammonium to calcium nitrate
	const float ConversionFactor = 0.015f * MoistureEfficiency * BedState.NitrogenSaturation;
	const float FormedMol = DeltaHours * ConversionFactor * (BedState.CompostMassKg / 50.0f);

	BedState.DissolvedCalciumNitrateMol += FormedMol;
}

bool UPrimitiveChemistrySubsystem::LixiviateNiterBed(FNiterBedState& BedState, float WaterVolumeL)
{
	if (BedState.BacterialIncubationHours < 24.0f || BedState.DissolvedCalciumNitrateMol <= 0.01f)
	{
		// Not enough nitrification has occurred to warrant leaching
		return false;
	}

	BedState.LeachedLiquorVolumeL += WaterVolumeL;
	BedState.Stage = ENiterBedStage::LixiviatingLeaching;
	return true;
}

bool UPrimitiveChemistrySubsystem::PerformPotashMetathesis(FNiterBedState& BedState, float WoodAshGrams)
{
	if (BedState.Stage != ENiterBedStage::LixiviatingLeaching || WoodAshGrams <= 1.0f)
	{
		return false;
	}

	// Hardwood ash contains roughly 10% K2CO3 by weight (MW = 138.2 g/mol)
	const float PotashMolesAdded = (WoodAshGrams * 0.10f) / 138.205f;
	BedState.DissolvedPotassiumCarbonateMol += PotashMolesAdded;

	// Metathesis reaction: Ca(NO3)2 + K2CO3 -> CaCO3 (chalk precipitate) + 2 KNO3
	const float ReactedMoles = FMath::Min(BedState.DissolvedCalciumNitrateMol, PotashMolesAdded);

	if (ReactedMoles > 0.0f)
	{
		// Insoluble CaCO3 precipitated out (MW = 100.086 g/mol)
		BedState.PrecipitatedChalkGrams += ReactedMoles * 100.086f;
		BedState.DissolvedCalciumNitrateMol -= ReactedMoles;

		// 2 moles of KNO3 formed per mole of Ca(NO3)2 reacted (MW = 101.103 g/mol)
		const float FormedKNO3Grams = (ReactedMoles * 2.0f) * 101.103f;
		BedState.PureSaltpeterYieldGrams += FormedKNO3Grams;

		BedState.Stage = ENiterBedStage::FilteredLiquor;
		return true;
	}

	return false;
}

float UPrimitiveChemistrySubsystem::CrystallizeSaltpeter(FNiterBedState& BedState, float TemperatureCelsius)
{
	if (BedState.PureSaltpeterYieldGrams <= 0.0f || BedState.LeachedLiquorVolumeL <= 0.01f)
	{
		return 0.0f;
	}

	// KNO3 steep solubility curve: S(T) = 133 + 8.2*T + 0.15*T^2 in g/L
	const float ClampedTemp = FMath::Clamp(TemperatureCelsius, 0.0f, 100.0f);
	const float SolubilityGL = 133.0f + 8.2f * ClampedTemp + 0.15f * (ClampedTemp * ClampedTemp);

	const float MaxDissolvedGrams = SolubilityGL * BedState.LeachedLiquorVolumeL;

	if (BedState.PureSaltpeterYieldGrams > MaxDissolvedGrams)
	{
		// Crystal precipitate forms!
		const float HarvestableCrystalsGrams = BedState.PureSaltpeterYieldGrams - MaxDissolvedGrams;
		BedState.Stage = ENiterBedStage::CrystallizingSaltpeterPrisms;
		return HarvestableCrystalsGrams;
	}

	return 0.0f;
}

float UPrimitiveChemistrySubsystem::ExtractPotashFromHardwoodAsh(float DryAshMassKg, float WaterVolumeL)
{
	if (DryAshMassKg <= 0.0f || WaterVolumeL <= 0.0f)
	{
		return 0.0f;
	}

	// 1 kg dry hardwood ash contains ~90 g crude potassium carbonate
	const float LeachingEfficiency = 0.85f;
	const float CrudeYieldGrams = DryAshMassKg * 90.0f * LeachingEfficiency;
	return CrudeYieldGrams;
}

float UPrimitiveChemistrySubsystem::DistillWildBotanicalSteam(const FString& PlantSpecies, float FreshBiomassKg, float DistillationTimeMinutes)
{
	if (FreshBiomassKg <= 0.0f || DistillationTimeMinutes <= 0.0f)
	{
		return 0.0f;
	}

	float YieldPerKgML = 5.0f; // Default essential oil content

	const FString Lower = PlantSpecies.ToLower();
	if (Lower.Contains(TEXT("mint")))
	{
		YieldPerKgML = 8.5f; // Wild spearmint / peppermint (menthol/carvone)
	}
	else if (Lower.Contains(TEXT("pine")))
	{
		YieldPerKgML = 4.2f; // Pinus sylvestris needles (alpha/beta-pinene)
	}
	else if (Lower.Contains(TEXT("wormwood")))
	{
		YieldPerKgML = 3.5f; // Artemisia absinthium (thujone)
	}
	else if (Lower.Contains(TEXT("lavender")))
	{
		YieldPerKgML = 12.0f; // Lavandula angustifolia (linalool/linalyl acetate)
	}

	// Time-based steam recovery curve (reaches 95% at 45 minutes)
	const float TimeFactor = 1.0f - FMath::Exp(-DistillationTimeMinutes / 15.0f);
	return FreshBiomassKg * YieldPerKgML * TimeFactor;
}
