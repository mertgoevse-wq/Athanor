// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GlassMaterialParameters.generated.h"

class UMaterialInstanceDynamic;

/**
 * Optical and physical parameters for photorealistic borosilicate 3.3 laboratory glassware,
 * liquid meniscus capillary geometry, and thin-film solvent optics in Unreal Engine 5.4.
 *
 * Implements:
 * - Optical Borosilicate 3.3 refractive index (n_d = 1.473) and Abbe number (V_d = 65.4).
 * - Cauchy dispersion: n(lambda) = A + B / lambda^2 (A = 1.458, B = 0.005 um^2).
 * - Internal transmittance tau > 92% across 380 - 780 nm with Beer-Lambert absorption.
 * - Frosted ground-glass joint roughness (Ra = 1.6 um, Beckmann microfacet alpha = 0.28).
 * - Young-Dupre contact angle and capillary meniscus elevation profile z(r) = z_0 * exp(-(R - r) / lambda_c).
 * - Thin-film interference for organic solvent slicks (2 * n * d * cos(theta_t) = (m + 0.5) * lambda).
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FGlassMaterialParameters
{
	GENERATED_BODY()

	/** Fraunhofer D-line refractive index (589.3 nm) for optical borosilicate 3.3 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass Optics|Refraction", meta = (ClampMin = "1.0", ClampMax = "3.0"))
	float RefractiveIndexNd;

	/** Abbe number V_d = (n_d - 1) / (n_F - n_C) for chromatic dispersion */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass Optics|Refraction", meta = (ClampMin = "10.0", ClampMax = "100.0"))
	float AbbeNumberVd;

	/** Cauchy dispersion parameter A (dimensionless baseline index) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass Optics|Dispersion")
	float CauchyCoeffA;

	/** Cauchy dispersion parameter B in micrometers squared (um^2) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass Optics|Dispersion")
	float CauchyCoeffB;

	/** Internal transmittance (tau) across visible spectrum (380 - 780 nm) at reference thickness */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass Optics|Transmittance", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InternalTransmittance;

	/** Reference thickness in millimeters for internal transmittance measurement */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass Optics|Transmittance", meta = (ClampMin = "0.1"))
	float ReferenceThicknessMm;

	/** Surface roughness of polished clear laboratory glass (Unreal Engine PBR scale) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass Surface|Roughness", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ClearRoughness;

	/** Roughness average Ra in micrometers for ground-glass joints (e.g. 14/20, 24/40 taper joints) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass Surface|Frosted Joints")
	float FrostedRoughnessRaMicrons;

	/** Beckmann microfacet roughness alpha for frosted ground-glass surfaces */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass Surface|Frosted Joints")
	float FrostedBeckmannAlpha;

	/** Unreal Engine material roughness for frosted ground-glass joints (derived from Beckmann alpha) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass Surface|Frosted Joints", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FrostedRoughness;

	/** Young-Dupre contact angle in degrees for aqueous solutions on clean borosilicate (15 to 30 deg) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meniscus|Capillary", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float ContactAngleDeg;

	/** Capillary length in millimeters: lambda_c = sqrt(gamma / (rho * g)) ~ 2.7 mm for water */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meniscus|Capillary", meta = (ClampMin = "0.1"))
	float CapillaryLengthMm;

	/** Liquid-vapor surface tension in N/m (0.0728 N/m for pure water at 20 deg C) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meniscus|Capillary")
	float SurfaceTensionNpm;

	/** Fluid density in kg/m^3 (1000 kg/m^3 for water) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meniscus|Capillary")
	float FluidDensityKgM3;

	/** Default organic solvent slick thin-film thickness in nanometers */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thin Film|Interference", meta = (ClampMin = "10.0", ClampMax = "2000.0"))
	float SolventFilmThicknessNm;

	/** Refractive index of organic solvent film (e.g., ethanol/acetone ~1.36, toluene ~1.496) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thin Film|Interference")
	float SolventRefractiveIndex;

	/** Default constructor with calibrated borosilicate 3.3 laboratory glass constants */
	FGlassMaterialParameters();

	/**
	 * Computes wavelength-dependent refractive index using 2-term Cauchy dispersion:
	 * n(lambda) = A + B / lambda^2
	 * @param WavelengthNm Wavelength in nanometers (visible spectrum 380 - 780 nm)
	 * @return Refractive index at the specified wavelength
	 */
	float CalculateRefractiveIndexCauchy(float WavelengthNm) const;

	/**
	 * Computes wavelength-dependent refractive index using Abbe number formulation:
	 * n(lambda) = n_d + (n_F - n_C) / (V_d * (n_d - 1)) ...
	 * @param WavelengthNm Wavelength in nanometers
	 * @return Refractive index at the specified wavelength
	 */
	float CalculateRefractiveIndexAbbe(float WavelengthNm) const;

	/**
	 * Calculates wavelength-dependent refractive indices for RGB spectral separation.
	 * Default wavelengths: Red = 650.0 nm, Green = 532.0 nm, Blue = 450.0 nm.
	 * @return FVector containing (n_Red, n_Green, n_Blue)
	 */
	FVector CalculateRGBRefractiveIndices() const;

	/**
	 * Calculates Fresnel reflectance at normal incidence: R_0 = ((n - 1) / (n + 1))^2
	 * @param InRefractiveIndex Optional refractive index; if <= 0.0f, uses RefractiveIndexNd (1.473)
	 * @return Power reflectance at normal incidence (R_0 ~ 0.0366 for borosilicate)
	 */
	float CalculateFresnelR0(float InRefractiveIndex = -1.0f) const;

	/**
	 * Calculates unpolarized Fresnel dielectric power reflectance for arbitrary incident angle.
	 * @param CosThetaI Cosine of incident angle (dot(Normal, View))
	 * @param NIncident Refractive index of incident medium (default 1.0 for air)
	 * @param NTransmitted Refractive index of transmitting medium (default borosilicate 1.473)
	 * @return Fresnel reflectance in [0, 1]
	 */
	float CalculateFresnelDielectric(float CosThetaI, float NIncident = 1.0f, float NTransmitted = -1.0f) const;

	/**
	 * Computes meniscus elevation height offset at a distance from vessel inner wall.
	 * Profile: z(d) = z_0 * [exp(-d / lambda_c) - exp(-R / lambda_c)] / [1 - exp(-R / lambda_c)]
	 * where z_0 = sqrt(2) * lambda_c * sqrt(1 - sin(theta_c)).
	 * Vanishes at vessel center (d >= VesselRadiusMm) and is non-negative everywhere.
	 * @param DistanceFromWallMm Radial distance from inner wall in millimeters (d = R - r)
	 * @param VesselRadiusMm Inner radius of the cylindrical vessel in millimeters
	 * @return Meniscus elevation height z in millimeters
	 */
	float CalculateMeniscusElevation(float DistanceFromWallMm, float VesselRadiusMm) const;

	/**
	 * Computes radial derivative (dz / dr) of the meniscus elevation profile.
	 * Used for surface normal perturbation along the liquid-glass contact line.
	 * @param DistanceFromWallMm Radial distance from inner wall in millimeters
	 * @param VesselRadiusMm Inner radius of the vessel in millimeters
	 * @return Radial slope dz / dr
	 */
	float CalculateMeniscusSlope(float DistanceFromWallMm, float VesselRadiusMm) const;

	/**
	 * Computes perturbed surface normal vector for the liquid meniscus.
	 * @param DistanceFromWallMm Distance from inner vessel wall in millimeters
	 * @param VesselRadiusMm Vessel inner radius in millimeters
	 * @param RadialDir Unit vector pointing outward from vessel center to wall in world space
	 * @param UpDir Unit vector pointing along unperturbed liquid surface normal (default (0, 0, 1))
	 * @return Normalized perturbed normal vector in world space
	 */
	FVector CalculateMeniscusNormal(float DistanceFromWallMm, float VesselRadiusMm, const FVector& RadialDir, const FVector& UpDir = FVector::UpVector) const;

	/**
	 * Calculates thin-film interference reflectance for organic solvent slicks on glass.
	 * Uses Airy multiple-reflection formula: 2 * n * d * cos(theta_t) = (m + 0.5) * lambda
	 * @param FilmThicknessNm Film thickness in nanometers
	 * @param CosTheta Cosine of incident angle
	 * @param FilmIOR Refractive index of the thin film (default 1.36 for ethanol/solvent)
	 * @return RGB reflectance color modulation
	 */
	FLinearColor CalculateThinFilmInterference(float FilmThicknessNm, float CosTheta, float FilmIOR = -1.0f) const;

	/**
	 * Computes optical linear absorption coefficient alpha from internal transmittance:
	 * alpha = -ln(tau) / d_ref
	 * @return Absorption coefficient in mm^-1
	 */
	float CalculateAbsorptionCoefficient() const;

	/**
	 * Calculates internal transmittance for an arbitrary optical path length using Beer-Lambert law:
	 * tau(d) = exp(-alpha * d)
	 * @param PathLengthMm Light ray travel distance through glass in millimeters
	 * @return Transmittance fraction in [0, 1]
	 */
	float CalculateBeerLambertTransmittance(float PathLengthMm) const;

	/**
	 * Applies borosilicate optical parameters to a dynamic material instance.
	 * Sets scalar and vector parameters matching shader uniform conventions.
	 * @param DynMat Target dynamic material instance
	 */
	void ApplyToMaterialInstance(UMaterialInstanceDynamic* DynMat) const;
};
