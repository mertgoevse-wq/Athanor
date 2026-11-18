// Copyright Epic Games, Inc. All Rights Reserved.

#include "Rendering/GlassMaterialParameters.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/UnrealMathUtility.h"

FGlassMaterialParameters::FGlassMaterialParameters()
	: RefractiveIndexNd(1.473f)               // Fraunhofer D-line (589.3 nm) for Schott / Corning Borosilicate 3.3
	, AbbeNumberVd(65.4f)                    // Standard Abbe dispersion number for borosilicate
	, CauchyCoeffA(1.458f)                    // Baseline Cauchy index
	, CauchyCoeffB(0.005f)                    // Cauchy dispersion coefficient in um^2
	, InternalTransmittance(0.92f)            // tau > 92% across visible spectrum (380 - 780 nm)
	, ReferenceThicknessMm(10.0f)             // 10 mm standard cuvette / wall reference
	, ClearRoughness(0.015f)                  // Flame-polished clear laboratory glass
	, FrostedRoughnessRaMicrons(1.6f)         // Standard ground joint roughness average Ra ~ 1.6 um
	, FrostedBeckmannAlpha(0.28f)             // Beckmann microfacet roughness alpha ~ 0.28
	, FrostedRoughness(0.529f)                // UE PBR GGX roughness: sqrt(alpha) ~ 0.529
	, ContactAngleDeg(20.0f)                  // Young-Dupre contact angle for aqueous solutions (15 - 30 deg)
	, CapillaryLengthMm(2.7f)                 // Capillary length lambda_c ~ 2.7 mm for water
	, SurfaceTensionNpm(0.0728f)              // Pure water surface tension at 20 deg C (N/m)
	, FluidDensityKgM3(1000.0f)               // Water density (kg/m^3)
	, SolventFilmThicknessNm(350.0f)          // 350 nm thin solvent slick
	, SolventRefractiveIndex(1.36f)           // Ethanol / acetone refractive index
{
}

float FGlassMaterialParameters::CalculateRefractiveIndexCauchy(float WavelengthNm) const
{
	if (WavelengthNm <= 0.0f)
	{
		return RefractiveIndexNd;
	}

	// Convert nanometers to micrometers: lambda_um = WavelengthNm / 1000.0f
	const float LambdaUm = WavelengthNm * 0.001f;
	const float LambdaUmSq = LambdaUm * LambdaUm;
	return CauchyCoeffA + (CauchyCoeffB / LambdaUmSq);
}

float FGlassMaterialParameters::CalculateRefractiveIndexAbbe(float WavelengthNm) const
{
	if (WavelengthNm <= 0.0f)
	{
		return RefractiveIndexNd;
	}

	// Abbe number formulation: V_d = (n_d - 1) / (n_F - n_C)
	// Fraunhofer F-line (486.13 nm = 0.48613 um) and C-line (656.28 nm = 0.65628 um)
	// Delta(1 / lambda^2) = (1 / 0.48613^2) - (1 / 0.65628^2) = 4.2315 - 2.3218 = 1.9097 um^-2
	constexpr float DeltaInvLambdaSq = 1.90972f;
	const float B_Equiv = (RefractiveIndexNd - 1.0f) / (AbbeNumberVd * DeltaInvLambdaSq);
	constexpr float LambdaD_UmSq = 0.5893f * 0.5893f; // 0.34727 um^2
	const float A_Equiv = RefractiveIndexNd - (B_Equiv / LambdaD_UmSq);

	const float LambdaUm = WavelengthNm * 0.001f;
	const float LambdaUmSq = LambdaUm * LambdaUm;
	return A_Equiv + (B_Equiv / LambdaUmSq);
}

FVector FGlassMaterialParameters::CalculateRGBRefractiveIndices() const
{
	// Standard RGB spectral wavelengths for display / chromatic dispersion:
	// Red (650.0 nm), Green (532.0 nm), Blue (450.0 nm)
	const float N_Red = CalculateRefractiveIndexCauchy(650.0f);
	const float N_Green = CalculateRefractiveIndexCauchy(532.0f);
	const float N_Blue = CalculateRefractiveIndexCauchy(450.0f);

	return FVector(N_Red, N_Green, N_Blue);
}

float FGlassMaterialParameters::CalculateFresnelR0(float InRefractiveIndex) const
{
	const float N = (InRefractiveIndex > 0.0f) ? InRefractiveIndex : RefractiveIndexNd;
	const float Num = N - 1.0f;
	const float Den = N + 1.0f;
	if (FMath::IsNearlyZero(Den))
	{
		return 0.0f;
	}
	const float Ratio = Num / Den;
	return Ratio * Ratio;
}

float FGlassMaterialParameters::CalculateFresnelDielectric(float CosThetaI, float NIncident, float NTransmitted) const
{
	const float N1 = (NIncident > 0.0f) ? NIncident : 1.0f;
	const float N2 = (NTransmitted > 0.0f) ? NTransmitted : RefractiveIndexNd;

	const float CosI = FMath::Clamp(CosThetaI, 0.0f, 1.0f);
	const float Eta = N1 / N2;
	const float SinT2 = Eta * Eta * (1.0f - CosI * CosI);

	// Total Internal Reflection (TIR)
	if (SinT2 >= 1.0f)
	{
		return 1.0f;
	}

	const float CosT = FMath::Sqrt(FMath::Max(0.0f, 1.0f - SinT2));

	const float RsNum = (N1 * CosI) - (N2 * CosT);
	const float RsDen = (N1 * CosI) + (N2 * CosT);
	const float Rs = (RsNum * RsNum) / FMath::Max(1e-6f, RsDen * RsDen);

	const float RpNum = (N2 * CosI) - (N1 * CosT);
	const float RpDen = (N2 * CosI) + (N1 * CosT);
	const float Rp = (RpNum * RpNum) / FMath::Max(1e-6f, RpDen * RpDen);

	// Unpolarized light average: 0.5 * (R_s + R_p)
	return 0.5f * (Rs + Rp);
}

float FGlassMaterialParameters::CalculateMeniscusElevation(float DistanceFromWallMm, float VesselRadiusMm) const
{
	if (VesselRadiusMm <= 0.0f || CapillaryLengthMm <= 0.0f)
	{
		return 0.0f;
	}

	// Clamp distance from inner wall to [0, VesselRadiusMm]
	const float d = FMath::Clamp(DistanceFromWallMm, 0.0f, VesselRadiusMm);
	if (d >= VesselRadiusMm)
	{
		return 0.0f;
	}

	// Young-Dupre contact angle converted to radians
	const float ThetaRad = FMath::DegreesToRadians(FMath::Clamp(ContactAngleDeg, 0.0f, 90.0f));
	const float SinTheta = FMath::Sin(ThetaRad);

	// Young-Laplace capillary rise at a flat vertical wall:
	// z_0 = sqrt(2) * lambda_c * sqrt(1 - sin(theta_c))
	const float Z0 = FMath::Sqrt(2.0f) * CapillaryLengthMm * FMath::Sqrt(FMath::Max(0.0f, 1.0f - SinTheta));

	// Normalized profile ensuring elevation vanishes at vessel center (d = VesselRadiusMm):
	// z(d) = z_0 * [exp(-d / lambda_c) - exp(-R / lambda_c)] / [1 - exp(-R / lambda_c)]
	const float InvLambda = 1.0f / CapillaryLengthMm;
	const float ExpWall = 1.0f; // exp(0)
	const float ExpCenter = FMath::Exp(-VesselRadiusMm * InvLambda);
	const float ExpCurrent = FMath::Exp(-d * InvLambda);

	const float Denom = ExpWall - ExpCenter;
	if (Denom <= 1e-6f)
	{
		return 0.0f;
	}

	const float Elevation = Z0 * ((ExpCurrent - ExpCenter) / Denom);
	return FMath::Max(0.0f, Elevation);
}

float FGlassMaterialParameters::CalculateMeniscusSlope(float DistanceFromWallMm, float VesselRadiusMm) const
{
	if (VesselRadiusMm <= 0.0f || CapillaryLengthMm <= 0.0f)
	{
		return 0.0f;
	}

	const float d = FMath::Clamp(DistanceFromWallMm, 0.0f, VesselRadiusMm);
	if (d >= VesselRadiusMm)
	{
		return 0.0f;
	}

	const float ThetaRad = FMath::DegreesToRadians(FMath::Clamp(ContactAngleDeg, 0.0f, 90.0f));
	const float SinTheta = FMath::Sin(ThetaRad);
	const float Z0 = FMath::Sqrt(2.0f) * CapillaryLengthMm * FMath::Sqrt(FMath::Max(0.0f, 1.0f - SinTheta));

	const float InvLambda = 1.0f / CapillaryLengthMm;
	const float ExpCenter = FMath::Exp(-VesselRadiusMm * InvLambda);
	const float ExpCurrent = FMath::Exp(-d * InvLambda);

	const float Denom = 1.0f - ExpCenter;
	if (Denom <= 1e-6f)
	{
		return 0.0f;
	}

	// dz/dr = -dz/dd = (Z0 / lambda_c) * [exp(-d / lambda_c) - exp(-R / lambda_c)] / [1 - exp(-R / lambda_c)]
	const float Slope = (Z0 * InvLambda) * ((ExpCurrent - ExpCenter) / Denom);
	return FMath::Max(0.0f, Slope);
}

FVector FGlassMaterialParameters::CalculateMeniscusNormal(float DistanceFromWallMm, float VesselRadiusMm, const FVector& RadialDir, const FVector& UpDir) const
{
	const float Slope = CalculateMeniscusSlope(DistanceFromWallMm, VesselRadiusMm);

	// In the concave meniscus, as r increases toward the wall (d -> 0), elevation rises.
	// Therefore, the outward normal tilts inward toward vessel center (-RadialDir).
	const FVector SafeRadial = RadialDir.GetSafeNormal();
	const FVector SafeUp = UpDir.GetSafeNormal();

	const FVector PerturbedNormal = (SafeUp - SafeRadial * Slope).GetSafeNormal();
	return PerturbedNormal;
}

FLinearColor FGlassMaterialParameters::CalculateThinFilmInterference(float FilmThicknessNm, float CosTheta, float FilmIOR) const
{
	const float N_Film = (FilmIOR > 0.0f) ? FilmIOR : SolventRefractiveIndex;
	const float N_Glass = RefractiveIndexNd;
	constexpr float N_Air = 1.0f;

	const float CosI = FMath::Clamp(CosTheta, 0.0f, 1.0f);

	// Angle of refraction in film via Snell's law: sin(theta_t) = sin(theta_i) / n_film
	const float SinI2 = 1.0f - CosI * CosI;
	const float SinT2 = SinI2 / (N_Film * N_Film);
	const float CosT = FMath::Sqrt(FMath::Max(0.0f, 1.0f - SinT2));

	// Optical Path Difference: OPD = 2 * n_film * d * cos(theta_t)
	const float OPD_Nm = 2.0f * N_Film * FMath::Max(0.0f, FilmThicknessNm) * CosT;

	// Amplitude reflection coefficients at normal approximation:
	// Air to film interface:
	const float R1 = (N_Air - N_Film) / (N_Air + N_Film);
	// Film to glass interface:
	const float R2 = (N_Film - N_Glass) / (N_Film + N_Glass);

	// Evaluate Airy reflectance for RGB primary wavelengths
	auto EvaluateAiryReflectance = [R1, R2, OPD_Nm](float WavelengthNm) -> float
	{
		if (WavelengthNm <= 0.0f)
		{
			return 0.0f;
		}
		// Phase shift: delta = 2 * pi * OPD / lambda
		const float Delta = (2.0f * PI * OPD_Nm) / WavelengthNm;
		const float CosDelta = FMath::Cos(Delta);

		const float Num = (R1 * R1) + (R2 * R2) + (2.0f * R1 * R2 * CosDelta);
		const float Den = 1.0f + (R1 * R1 * R2 * R2) + (2.0f * R1 * R2 * CosDelta);
		return FMath::Clamp(Num / FMath::Max(1e-6f, Den), 0.0f, 1.0f);
	};

	const float ReflR = EvaluateAiryReflectance(650.0f); // Red
	const float ReflG = EvaluateAiryReflectance(532.0f); // Green
	const float ReflB = EvaluateAiryReflectance(450.0f); // Blue

	return FLinearColor(ReflR, ReflG, ReflB, 1.0f);
}

float FGlassMaterialParameters::CalculateAbsorptionCoefficient() const
{
	const float Tau = FMath::Clamp(InternalTransmittance, 1e-4f, 1.0f);
	const float Thickness = FMath::Max(0.1f, ReferenceThicknessMm);
	// Beer-Lambert law: tau = exp(-alpha * d) => alpha = -ln(tau) / d
	return -FMath::Loge(Tau) / Thickness;
}

float FGlassMaterialParameters::CalculateBeerLambertTransmittance(float PathLengthMm) const
{
	const float Alpha = CalculateAbsorptionCoefficient();
	const float Dist = FMath::Max(0.0f, PathLengthMm);
	return FMath::Exp(-Alpha * Dist);
}

void FGlassMaterialParameters::ApplyToMaterialInstance(UMaterialInstanceDynamic* DynMat) const
{
	if (!DynMat)
	{
		return;
	}

	DynMat->SetScalarParameterValue(TEXT("RefractiveIndex"), RefractiveIndexNd);
	DynMat->SetScalarParameterValue(TEXT("AbbeNumber"), AbbeNumberVd);
	DynMat->SetScalarParameterValue(TEXT("CauchyA"), CauchyCoeffA);
	DynMat->SetScalarParameterValue(TEXT("CauchyB"), CauchyCoeffB);
	DynMat->SetScalarParameterValue(TEXT("FresnelR0"), CalculateFresnelR0());
	DynMat->SetScalarParameterValue(TEXT("ClearRoughness"), ClearRoughness);
	DynMat->SetScalarParameterValue(TEXT("FrostedRoughness"), FrostedRoughness);
	DynMat->SetScalarParameterValue(TEXT("FrostedBeckmannAlpha"), FrostedBeckmannAlpha);
	DynMat->SetScalarParameterValue(TEXT("AbsorptionCoefficient"), CalculateAbsorptionCoefficient());
	DynMat->SetScalarParameterValue(TEXT("InternalTransmittance"), InternalTransmittance);
	DynMat->SetScalarParameterValue(TEXT("ContactAngleDeg"), ContactAngleDeg);
	DynMat->SetScalarParameterValue(TEXT("CapillaryLengthMm"), CapillaryLengthMm);
	DynMat->SetScalarParameterValue(TEXT("SolventFilmThicknessNm"), SolventFilmThicknessNm);
	DynMat->SetScalarParameterValue(TEXT("SolventRefractiveIndex"), SolventRefractiveIndex);

	const FVector RGB_IOR = CalculateRGBRefractiveIndices();
	DynMat->SetVectorParameterValue(TEXT("RGB_RefractiveIndices"), FLinearColor(RGB_IOR.X, RGB_IOR.Y, RGB_IOR.Z, 1.0f));
}
