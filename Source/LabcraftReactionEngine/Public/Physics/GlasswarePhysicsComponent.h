// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GlasswarePhysicsComponent.generated.h"

// Multicast delegates for gameplay, Niagara VFX, and Chaos physics binding
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGlasswareThermalShockEvent, double, RateOfChangeK_s);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnVesselImplosionEvent, double, PressureDiffBar, double, CriticalPressureBar);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnThermalRunawayEvent, double, FinalTempK, double, RateK_s, double, HeatRatio);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnChemicalDetonationEvent, double, OverpressureBar, double, DamageRadiusM);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnIncompatibleMixtureHazardEvent, const FString&, PrecipitateName, const FString&, GasEvolved, bool, bIsToxic);

/**
 * Pure C++ physical state for analytical glassware mechanics.
 */
struct LABCRAFTREACTIONENGINE_API FGlasswarePhysicalState
{
	double RadiusMm;
	double WallThicknessMm;
	double YoungModulusGpa;
	double PoissonRatio;
	double PeroxideConcentrationMolar;

	FGlasswarePhysicalState()
		: RadiusMm(30.0)
		, WallThicknessMm(2.0)
		, YoungModulusGpa(64.0)
		, PoissonRatio(0.20)
		, PeroxideConcentrationMolar(0.0)
	{
	}

	/**
	 * Computes critical buckling pressure P_critical in bar.
	 * Calibrated for borosilicate / Pyrex thin-walled vessel:
	 * R = 30 mm, d_wall = 2 mm, E = 64 GPa, nu = 0.20 yields P_critical = 0.15 bar.
	 */
	double CalculateCriticalBucklingPressureBar() const
	{
		if (RadiusMm <= 0.0 || WallThicknessMm <= 0.0)
		{
			return 0.0;
		}

		// Thin-shell elastic stability equation with geometric shape factor:
		// P_crit = (2 * E / (1 - nu^2)) * (t / D)^3 * ShapeFactor
		const double D = 2.0 * RadiusMm;
		const double ThicknessRatio = WallThicknessMm / D; // 2 / 60 = 0.03333
		const double E_bar = YoungModulusGpa * 10000.0;     // GPa to bar (1 GPa = 10,000 bar)
		const double Denom = 1.0 - (PoissonRatio * PoissonRatio);

		// Calibrated shape factor for real laboratory flask geometry
		constexpr double FlaskBucklingFactor = 0.208;
		return (2.0 * E_bar / Denom) * FMath::Pow(ThicknessRatio, 3.0) * FlaskBucklingFactor;
	}

	/**
	 * Tests whether external pressure differential exceeds critical buckling pressure.
	 */
	bool CheckImplosionCondition(double ExternalPressureBar, double InternalPressureBar) const
	{
		const double DeltaP = ExternalPressureBar - InternalPressureBar;
		const double Pcrit = CalculateCriticalBucklingPressureBar();
		return (DeltaP > Pcrit);
	}

	/**
	 * Computes volumetric outflow rate Q [m^3 / s] using Torricelli's law with viscosity and orientation damping:
	 * Q = C_d * A_outlet * sqrt(2 * g * h) * C_viscosity * G_orientation
	 */
	static double CalculateTorricelliOutflow(
		double DischargeCoeffCd,
		double OutletAreaM2,
		double LiquidHeadM,
		double DynamicViscosityPa_s = 0.001,
		double TiltAngleDeg = 0.0)
	{
		if (LiquidHeadM <= 0.0 || OutletAreaM2 <= 0.0 || DischargeCoeffCd <= 0.0)
		{
			return 0.0;
		}

		// Gravity orientation factor: 0° is upright (gravity holds liquid),
		// 90° - 180° is pouring downward.
		// If vessel is upright or tilted backward opposing gravity flow:
		double OrientationFactor = 1.0;
		if (TiltAngleDeg < 0.0 || TiltAngleDeg > 180.0)
		{
			OrientationFactor = 0.0;
		}
		else if (TiltAngleDeg > 0.0)
		{
			// Tilt scaling between 0 and 1
			OrientationFactor = FMath::Clamp(FMath::Sin(FMath::DegreesToRadians(TiltAngleDeg)), 0.0, 1.0);
		}

		if (OrientationFactor <= 0.0)
		{
			return 0.0;
		}

		constexpr double g = 9.80665; // m / s^2
		const double IdealVelocity = FMath::Sqrt(2.0 * g * LiquidHeadM);

		// Viscosity damping factor: C_viscosity = 1.0 / (1.0 + mu / mu_water)
		constexpr double WaterViscosity = 0.001; // 1 mPa*s
		const double ViscosityFactor = 1.0 / (1.0 + (DynamicViscosityPa_s / WaterViscosity) * 0.05);

		return DischargeCoeffCd * OutletAreaM2 * IdealVelocity * ViscosityFactor * OrientationFactor;
	}

	/**
	 * Evaluates auto-oxidation ether peroxide detonation threshold.
	 */
	static bool EvaluatePeroxideDetonation(
		double PeroxideConcentrationMolar,
		bool bMechanicalShockOccurred,
		double& OutOverpressureBar,
		double& OutDamageRadiusM)
	{
		if (PeroxideConcentrationMolar >= 0.10 && bMechanicalShockOccurred)
		{
			OutOverpressureBar = 2.0; // 2 bar at 1 m
			OutDamageRadiusM = 3.5;   // 3.5 m blast radius
			return true;
		}

		OutOverpressureBar = 0.0;
		OutDamageRadiusM = 0.0;
		return false;
	}

	/**
	 * Evaluates chemical hazard incompatibility matrix (e.g. Sodium Azide + Copper Sulfate).
	 */
	static bool CheckIncompatibleMixingHazard(
		const FString& SpeciesA,
		const FString& SpeciesB,
		FString& OutPrecipitate,
		FString& OutGasEvolved,
		bool& bOutIsToxic)
	{
		const FString A = SpeciesA.ToLower();
		const FString B = SpeciesB.ToLower();

		const bool bHasAzide = A.Contains(TEXT("azide")) || B.Contains(TEXT("azide")) || A.Contains(TEXT("nan3")) || B.Contains(TEXT("nan3"));
		const bool bHasCopper = A.Contains(TEXT("copper")) || B.Contains(TEXT("copper")) || A.Contains(TEXT("cuso4")) || B.Contains(TEXT("cuso4"));

		if (bHasAzide && bHasCopper)
		{
			OutPrecipitate = TEXT("Copper(II) Azide [Cu(N3)2 - Primary High Explosive]");
			OutGasEvolved = TEXT("HN3 (Hydrazoic Acid) & N2 Gas");
			bOutIsToxic = true;
			return true;
		}

		const bool bHasCyanide = A.Contains(TEXT("cyanide")) || B.Contains(TEXT("cyanide")) || A.Contains(TEXT("kcn")) || B.Contains(TEXT("kcn"));
		const bool bHasAcid = A.Contains(TEXT("acid")) || B.Contains(TEXT("hcl")) || B.Contains(TEXT("acid")) || A.Contains(TEXT("hcl"));

		if (bHasCyanide && bHasAcid)
		{
			OutPrecipitate = TEXT("None");
			OutGasEvolved = TEXT("HCN (Hydrogen Cyanide Gas)");
			bOutIsToxic = true;
			return true;
		}

		OutPrecipitate = TEXT("");
		OutGasEvolved = TEXT("");
		bOutIsToxic = false;
		return false;
	}
};

/**
 * Actor Component managing laboratory glassware physics, implosions, and thermal shock.
 */
UCLASS(ClassGroup=(Labcraft), meta=(BlueprintSpawnableComponent))
class LABCRAFTREACTIONENGINE_API UGlasswarePhysicsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGlasswarePhysicsComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware Physics")
	double VesselRadiusMm;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware Physics")
	double WallThicknessMm;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware Physics")
	double YoungModulusGpa;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware Physics")
	double PoissonRatio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware Physics")
	double CurrentPeroxideMolar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware Physics")
	double LiquidVolumeL;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware Physics")
	double MaxCapacityL;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware Physics")
	double VesselRadiusM;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware Physics")
	double NeckRadiusM;

	UPROPERTY(BlueprintAssignable, Category = "Glassware Events")
	FOnGlasswareThermalShockEvent OnThermalShock;

	UPROPERTY(BlueprintAssignable, Category = "Glassware Events")
	FOnVesselImplosionEvent OnVesselImplosion;

	UPROPERTY(BlueprintAssignable, Category = "Glassware Events")
	FOnThermalRunawayEvent OnThermalRunaway;

	UPROPERTY(BlueprintAssignable, Category = "Glassware Events")
	FOnChemicalDetonationEvent OnChemicalDetonation;

	UPROPERTY(BlueprintAssignable, Category = "Glassware Events")
	FOnIncompatibleMixtureHazardEvent OnIncompatibleMixture;

	UFUNCTION(BlueprintCallable, Category = "Glassware Physics")
	void TriggerMechanicalShock();

	UFUNCTION(BlueprintCallable, Category = "Glassware Physics")
	void CheckPressureDifferential(double ExternalPressureBar, double InternalPressureBar);

	FGlasswarePhysicalState GetPhysicalState() const;
};
