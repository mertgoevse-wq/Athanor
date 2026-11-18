// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PrimitiveChemistrySubsystem.generated.h"

/**
 * Stages in the traditional niter-bed / saltpeter lixiviation process.
 */
UENUM(BlueprintType)
enum class ENiterBedStage : uint8
{
	UnseededCompost,
	NitrifyingBacterialAction,
	LixiviatingLeaching,
	MetathesisPotashTreatment,
	FilteredLiquor,
	CrystallizingSaltpeterPrisms,
	CompleteRefined
};

/**
 * State of an outdoor biological nitration pile or field leaching vessel.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FNiterBedState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Primitive Chemistry")
	ENiterBedStage Stage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Primitive Chemistry")
	float CompostMassKg;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Primitive Chemistry")
	float NitrogenSaturation; // 0.0 to 1.0 (boosted by repeated organic addition)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Primitive Chemistry")
	float MoistureContent; // Needs 30-50% for optimal bacterial conversion

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Primitive Chemistry")
	float BacterialIncubationHours; // Time matured in aerobic conditions

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Primitive Chemistry")
	float LeachedLiquorVolumeL;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Primitive Chemistry")
	float DissolvedCalciumNitrateMol;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Primitive Chemistry")
	float DissolvedPotassiumCarbonateMol;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Primitive Chemistry")
	float PrecipitatedChalkGrams; // CaCO3 precipitated

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Primitive Chemistry")
	float PureSaltpeterYieldGrams; // KNO3 crystals

	FNiterBedState()
		: Stage(ENiterBedStage::UnseededCompost)
		, CompostMassKg(50.0f)
		, NitrogenSaturation(0.0f)
		, MoistureContent(0.4f)
		, BacterialIncubationHours(0.0f)
		, LeachedLiquorVolumeL(0.0f)
		, DissolvedCalciumNitrateMol(0.0f)
		, DissolvedPotassiumCarbonateMol(0.0f)
		, PrecipitatedChalkGrams(0.0f)
		, PureSaltpeterYieldGrams(0.0f)
	{
	}
};

/**
 * World subsystem managing wilderness and primitive survival chemistry mechanics.
 */
UCLASS()
class LABCRAFT_API UPrimitiveChemistrySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UPrimitiveChemistrySubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/**
	 * Adds biological nitrogen sources (urine, animal manure, organic waste) to a niter bed.
	 */
	UFUNCTION(BlueprintCallable, Category = "Primitive Chemistry|Niter")
	void EnrichNiterBedOrganic(UPARAM(ref) FNiterBedState& BedState, float NitrogenVolumeL);

	/**
	 * Advances biological nitrification time in aerobic compost bed.
	 */
	UFUNCTION(BlueprintCallable, Category = "Primitive Chemistry|Niter")
	void AdvanceCompostIncubation(UPARAM(ref) FNiterBedState& BedState, float DeltaHours);

	/**
	 * Leaches nitrified bed with warm rainwater to extract crude calcium nitrate solution.
	 */
	UFUNCTION(BlueprintCallable, Category = "Primitive Chemistry|Niter")
	bool LixiviateNiterBed(UPARAM(ref) FNiterBedState& BedState, float WaterVolumeL);

	/**
	 * Adds wood ash potash (potassium carbonate K2CO3) to precipitate CaCO3 chalk
	 * and convert solution into potassium nitrate (KNO3).
	 */
	UFUNCTION(BlueprintCallable, Category = "Primitive Chemistry|Niter")
	bool PerformPotashMetathesis(UPARAM(ref) FNiterBedState& BedState, float WoodAshGrams);

	/**
	 * Chills saturated liquor down to near 0 C to trigger fractional crystallization of pure KNO3 prisms.
	 */
	UFUNCTION(BlueprintCallable, Category = "Primitive Chemistry|Niter")
	float CrystallizeSaltpeter(UPARAM(ref) FNiterBedState& BedState, float TemperatureCelsius);

	/**
	 * Extracts crude potash (K2CO3) from burned hardwood campfire ashes.
	 */
	UFUNCTION(BlueprintCallable, Category = "Primitive Chemistry|Potash")
	float ExtractPotashFromHardwoodAsh(float DryAshMassKg, float WaterVolumeL);

	/**
	 * Performs field steam distillation on wild harvested plants (e.g. mint, pine needles, wormwood).
	 * Returns extracted essential oil volume in mL.
	 */
	UFUNCTION(BlueprintCallable, Category = "Primitive Chemistry|Botanical")
	float DistillWildBotanicalSteam(const FString& PlantSpecies, float FreshBiomassKg, float DistillationTimeMinutes);
};
