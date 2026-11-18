// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LabcraftCharacterAttributes.generated.h"

/**
 * Camera perspective mode for the player character.
 */
UENUM(BlueprintType)
enum class EPlayerViewPerspective : uint8
{
	FirstPersonImmersion UMETA(DisplayName = "First-Person Precision Lab Mode"),
	ThirdPersonRPG UMETA(DisplayName = "Third-Person RPG Field Exploration")
};

/**
 * Equipment and laboratory kit tiers unlocking progressively higher precision tools.
 */
UENUM(BlueprintType)
enum class EEquipmentTier : uint8
{
	Tier1_ApprenticeKit UMETA(DisplayName = "Tier 1: Apprentice Soda-Lime Glass & Spirit Lamp (10 Slots)"),
	Tier2_JourneymanFieldKit UMETA(DisplayName = "Tier 2: Borosilicate 24/40 Joint Kit & Heating Mantle (20 Slots)"),
	Tier3_MasterSchlenkKit UMETA(DisplayName = "Tier 3: Inert Gas Schlenk Line & High-Vacuum Rig (28 Slots)"),
	Tier4_AlchemicalArchitect UMETA(DisplayName = "Tier 4: Automated Preparative HPLC & Beamline Module (40 Slots)")
};

/**
 * Elemental alchemical creature manifestations summoned through mastery quests.
 */
UENUM(BlueprintType)
enum class EAlchemicalManifestation : uint8
{
	None,
	PyrosolPhoenix UMETA(DisplayName = "Pyrosol Phoenix (Exothermic Catalytic Synthesis)"),
	VitriolicDrake UMETA(DisplayName = "Vitriolic Drake (Heavy Acid & Mineral Calcination)"),
	ChrysopeiaChimera UMETA(DisplayName = "Chrysopeia Chimera (Noble Metal Transmutation)")
};

/**
 * RPG character attributes, skill levels, reputation, and inventory capacities.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LABCRAFT_API ULabcraftCharacterAttributes : public UActorComponent
{
	GENERATED_BODY()

public:
	ULabcraftCharacterAttributes();

	virtual void BeginPlay() override;

	// View perspective
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Perspective")
	EPlayerViewPerspective ViewPerspective;

	// Health and Vitality
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Vitals")
	float CurrentHealth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Vitals")
	float MaxHealth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Vitals")
	float CurrentStamina;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Vitals")
	float MaxStamina;

	// Core Skill Levels (Level 1 - 99, Rune-style progression)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills")
	int32 FingerFitnessDexterity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills")
	float FingerFitnessXP;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills")
	int32 ChemicalIntuition;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills")
	float ChemicalIntuitionXP;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills")
	int32 ReagentPilferingTheft;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills")
	float ReagentPilferingXP;

	// Honor and Scientific Reputation (-100 to +100)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Reputation")
	float ScientificHonor;

	// Suspicion index in populated areas (0 to 100)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Reputation")
	float LocalSuspicion;

	// Equipment and Inventory Tier
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Inventory")
	EEquipmentTier EquipmentTier;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Inventory")
	int32 InventorySlotCapacity;

	// Active Alchemical Manifestation
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Manifestations")
	EAlchemicalManifestation ActiveManifestation;

	/**
	 * Adds experience to a skill and checks for level-ups (Level 1 to 99).
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Progression")
	void AddSkillXP(const FString& SkillName, float AmountXP);

	/**
	 * Calculates required XP for a given level using Rune-style polynomial curve:
	 * XP = floor(1/4 * sum(L + 300 * 2^(L/7)))
	 */
	UFUNCTION(BlueprintPure, Category = "RPG|Progression")
	static float CalculateXPForLevel(int32 TargetLevel);

	/**
	 * Evaluates success of pilfering reagents from institutional storerooms.
	 * If successful, gains item and theft XP; if failed, triggers suspicion and honor loss.
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Theft")
	bool AttemptReagentPilfering(float DifficultyRating, float ItemValueHonorPenalty);

	/**
	 * Modifies honor and updates academic vs clandestine access privileges.
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Reputation")
	void ModifyScientificHonor(float DeltaHonor);

	/**
	 * Upgrades equipment tier upon reaching milestone skill levels.
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Inventory")
	void UpgradeEquipmentTier(EEquipmentTier NewTier);

	/**
	 * Summons unlocked alchemical creature avatar.
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Manifestations")
	bool SummonAlchemicalManifestation(EAlchemicalManifestation ManifestationToSummon);

	/**
	 * Toggles between First-Person precision lab view and Third-Person RPG view.
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Perspective")
	void TogglePerspective();
};
