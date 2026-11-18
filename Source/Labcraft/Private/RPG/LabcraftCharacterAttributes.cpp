// Copyright Epic Games, Inc. All Rights Reserved.

#include "RPG/LabcraftCharacterAttributes.h"

ULabcraftCharacterAttributes::ULabcraftCharacterAttributes()
	: ViewPerspective(EPlayerViewPerspective::FirstPersonImmersion)
	, CurrentHealth(100.0f)
	, MaxHealth(100.0f)
	, CurrentStamina(100.0f)
	, MaxStamina(100.0f)
	, FingerFitnessDexterity(1)
	, FingerFitnessXP(0.0f)
	, ChemicalIntuition(1)
	, ChemicalIntuitionXP(0.0f)
	, ReagentPilferingTheft(1)
	, ReagentPilferingXP(0.0f)
	, ScientificHonor(0.0f) // Neutral initially
	, LocalSuspicion(0.0f)
	, EquipmentTier(EEquipmentTier::Tier1_ApprenticeKit)
	, InventorySlotCapacity(10)
	, ActiveManifestation(EAlchemicalManifestation::None)
{
}

void ULabcraftCharacterAttributes::BeginPlay()
{
	Super::BeginPlay();
}

float ULabcraftCharacterAttributes::CalculateXPForLevel(int32 TargetLevel)
{
	if (TargetLevel <= 1)
	{
		return 0.0f;
	}

	double TotalXP = 0.0;
	for (int32 i = 1; i < TargetLevel; ++i)
	{
		TotalXP += FMath::FloorToDouble(static_cast<double>(i) + 300.0 * FMath::Pow(2.0, static_cast<double>(i) / 7.0));
	}

	return static_cast<float>(FMath::FloorToDouble(TotalXP / 4.0));
}

void ULabcraftCharacterAttributes::AddSkillXP(const FString& SkillName, float AmountXP)
{
	if (AmountXP <= 0.0f)
	{
		return;
	}

	const FString Lower = SkillName.ToLower();

	if (Lower.Contains(TEXT("finger")) || Lower.Contains(TEXT("dexterity")))
	{
		FingerFitnessXP += AmountXP;
		while (FingerFitnessDexterity < 99 && FingerFitnessXP >= CalculateXPForLevel(FingerFitnessDexterity + 1))
		{
			FingerFitnessDexterity++;
			// Check milestone equipment upgrade
			if (FingerFitnessDexterity == 25 && EquipmentTier < EEquipmentTier::Tier2_JourneymanFieldKit)
			{
				UpgradeEquipmentTier(EEquipmentTier::Tier2_JourneymanFieldKit);
			}
			else if (FingerFitnessDexterity == 55 && EquipmentTier < EEquipmentTier::Tier3_MasterSchlenkKit)
			{
				UpgradeEquipmentTier(EEquipmentTier::Tier3_MasterSchlenkKit);
			}
			else if (FingerFitnessDexterity == 85 && EquipmentTier < EEquipmentTier::Tier4_AlchemicalArchitect)
			{
				UpgradeEquipmentTier(EEquipmentTier::Tier4_AlchemicalArchitect);
			}
		}
	}
	else if (Lower.Contains(TEXT("intuition")) || Lower.Contains(TEXT("synthesis")))
	{
		ChemicalIntuitionXP += AmountXP;
		while (ChemicalIntuition < 99 && ChemicalIntuitionXP >= CalculateXPForLevel(ChemicalIntuition + 1))
		{
			ChemicalIntuition++;
		}
	}
	else if (Lower.Contains(TEXT("theft")) || Lower.Contains(TEXT("pilfer")))
	{
		ReagentPilferingXP += AmountXP;
		while (ReagentPilferingTheft < 99 && ReagentPilferingXP >= CalculateXPForLevel(ReagentPilferingTheft + 1))
		{
			ReagentPilferingTheft++;
		}
	}
}

bool ULabcraftCharacterAttributes::AttemptReagentPilfering(float DifficultyRating, float ItemValueHonorPenalty)
{
	// Base success chance influenced by Pilfering level and Dexterity
	const float BaseChance = 0.25f + (ReagentPilferingTheft * 0.007f) + (FingerFitnessDexterity * 0.003f);
	const float Penalty = DifficultyRating * 0.005f;
	const float SuccessProbability = FMath::Clamp(BaseChance - Penalty, 0.05f, 0.95f);

	const float Roll = FMath::FRand();
	if (Roll <= SuccessProbability)
	{
		// Clean pilfer without detection
		AddSkillXP(TEXT("pilfer"), DifficultyRating * 3.0f);
		LocalSuspicion = FMath::Clamp(LocalSuspicion + 2.0f, 0.0f, 100.0f);
		return true;
	}
	else
	{
		// Caught or tripped security inventory counter
		ModifyScientificHonor(-ItemValueHonorPenalty);
		LocalSuspicion = FMath::Clamp(LocalSuspicion + 35.0f, 0.0f, 100.0f);
		return false;
	}
}

void ULabcraftCharacterAttributes::ModifyScientificHonor(float DeltaHonor)
{
	ScientificHonor = FMath::Clamp(ScientificHonor + DeltaHonor, -100.0f, 100.0f);
}

void ULabcraftCharacterAttributes::UpgradeEquipmentTier(EEquipmentTier NewTier)
{
	EquipmentTier = NewTier;
	switch (NewTier)
	{
	case EEquipmentTier::Tier1_ApprenticeKit:
		InventorySlotCapacity = 10;
		break;
	case EEquipmentTier::Tier2_JourneymanFieldKit:
		InventorySlotCapacity = 20;
		break;
	case EEquipmentTier::Tier3_MasterSchlenkKit:
		InventorySlotCapacity = 28;
		break;
	case EEquipmentTier::Tier4_AlchemicalArchitect:
		InventorySlotCapacity = 40;
		break;
	}
}

bool ULabcraftCharacterAttributes::SummonAlchemicalManifestation(EAlchemicalManifestation ManifestationToSummon)
{
	if (ManifestationToSummon == EAlchemicalManifestation::PyrosolPhoenix)
	{
		if (ChemicalIntuition >= 50)
		{
			ActiveManifestation = EAlchemicalManifestation::PyrosolPhoenix;
			return true;
		}
	}
	else if (ManifestationToSummon == EAlchemicalManifestation::VitriolicDrake)
	{
		if (ChemicalIntuition >= 70)
		{
			ActiveManifestation = EAlchemicalManifestation::VitriolicDrake;
			return true;
		}
	}
	else if (ManifestationToSummon == EAlchemicalManifestation::ChrysopeiaChimera)
	{
		if (ChemicalIntuition >= 90 && FingerFitnessDexterity >= 90)
		{
			ActiveManifestation = EAlchemicalManifestation::ChrysopeiaChimera;
			return true;
		}
	}

	return false;
}

void ULabcraftCharacterAttributes::TogglePerspective()
{
	if (ViewPerspective == EPlayerViewPerspective::FirstPersonImmersion)
	{
		ViewPerspective = EPlayerViewPerspective::ThirdPersonRPG;
	}
	else
	{
		ViewPerspective = EPlayerViewPerspective::FirstPersonImmersion;
	}
}
