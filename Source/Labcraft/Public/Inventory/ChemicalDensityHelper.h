// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Inventory/LabcraftInventoryComponent.h"
#include "ChemicalDensityHelper.generated.h"

/**
 * Physical phase state of a chemical substance.
 */
UENUM(BlueprintType)
enum class EChemicalPhaseState : uint8
{
	Solid = 0         UMETA(DisplayName = "Solid"),
	Liquid = 1        UMETA(DisplayName = "Liquid"),
	Gas = 2           UMETA(DisplayName = "Gas"),
	Supercritical = 3 UMETA(DisplayName = "Supercritical")
};

/**
 * Extended chemical lot payload including thermodynamic phase, density, and contamination markers.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FChemicalLotExtended
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	FString ChemicalId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	FString ChemicalName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	double MassKg = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	double VolumeLiters = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	double TemperatureK = 293.15; // 20.0 C default ambient

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	EChemicalPhaseState PhaseState = EChemicalPhaseState::Liquid;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	EEquipmentContaminationState ContaminationState = EEquipmentContaminationState::Clean;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chemical")
	TArray<FString> IncompatibleTags;

	double GetDensity() const
	{
		return (VolumeLiters > 1e-9) ? (MassKg / VolumeLiters) : 0.0;
	}
};

/**
 * Zero-allocation mathematical helper for continuous density, thermal volume expansion,
 * and multi-resource capacity evaluations according to TR-inventory-003 and ADR-0003.
 */
class LABCRAFT_API FChemicalDensityHelper
{
public:
	static constexpr double WaterDensityAt20C_Kg_L = 0.9982;
	static constexpr double Epsilon = 1e-9;

	/**
	 * AC 1: Calculates density rho = m / V in kg/L.
	 * Returns 0.0 if VolumeLiters <= 0 or MassKg < 0 or if values are non-finite.
	 */
	static double CalculateDensity(double MassKg, double VolumeLiters);

	/**
	 * AC 2: Converts specific gravity (SG) to absolute density:
	 * rho = SG * rho_water(20 C)
	 */
	static double CalculateDensityFromSpecificGravity(double SpecificGravity, double WaterRefDensityKg_L = WaterDensityAt20C_Kg_L);

	/**
	 * AC 3: Derives volume from mass and density: V = m / rho
	 * Returns 0.0 if DensityKg_L <= 0 or MassKg < 0.
	 */
	static double CalculateVolume(double MassKg, double DensityKg_L);

	/**
	 * AC 4: Calculates temperature-adjusted liquid density:
	 * rho(T) = rho_ref / (1 + beta * (T - T_ref))
	 */
	static double CalculateTemperatureAdjustedDensity(
		double RhoRefKg_L,
		double ThermalExpansionCoeffBeta,
		double CurrentTempC,
		double RefTempC = 20.0);

	/**
	 * AC 5: Calculates discrete and continuous capacity overflows across slots, mass, and volume.
	 */
	static void CheckCapacityOverflows(
		const FCapacityProfile& Profile,
		int32 CurrentSlots,
		double CurrentMassKg,
		double CurrentVolumeLiters,
		int32& OutSlotOverflow,
		double& OutMassOverflowKg,
		double& OutVolumeOverflowLiters);

	/**
	 * AC 6 & 7: Computes partial chemical fit fraction = min(1.0, AvailMass/ReqMass, AvailVol/ReqVol)
	 * Omits zero-requested dimensions from denominators to prevent divide-by-zero.
	 */
	static double CalculatePartialFit(
		double RequestedMassKg,
		double RequestedVolumeLiters,
		double AvailableMassKg,
		double AvailableVolumeLiters);

	/**
	 * AC 8: Calculates total occupied volume = chemical volume + container object displacement.
	 */
	static double CalculateTotalOccupiedVolume(double ChemicalVolumeLiters, double ContainerDisplacementVolumeLiters);

	/**
	 * AC 9 & 10: Merges two chemical lots.
	 * Conserves total mass and volume, computing merged density.
	 * Rejects merge if phase, contamination, or chemical identity mismatch.
	 */
	static bool MergeChemicalLots(
		const FChemicalLotExtended& LotA,
		const FChemicalLotExtended& LotB,
		FChemicalLotExtended& OutMergedLot);
};
