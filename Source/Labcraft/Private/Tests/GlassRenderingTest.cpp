// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Rendering/GlassMaterialParameters.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Validates Cauchy chromatic dispersion equation for optical borosilicate 3.3.
 * Confirms that violet light (400 nm) has a higher refractive index than red light (700 nm),
 * producing physically accurate chromatic dispersion and spectral separation.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlassCauchyDispersionVioletHigherThanRedTest, "Labcraft.Rendering.Glass.CauchyDispersionVioletHigherThanRed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGlassCauchyDispersionVioletHigherThanRedTest::RunTest(const FString& Parameters)
{
	// Arrange
	const FGlassMaterialParameters GlassParams;
	const float WavelengthVioletNm = 400.0f;
	const float WavelengthRedNm = 700.0f;

	// Act
	const float NViolet = GlassParams.CalculateRefractiveIndexCauchy(WavelengthVioletNm);
	const float NRed = GlassParams.CalculateRefractiveIndexCauchy(WavelengthRedNm);

	// Assert: Violet (400 nm) refractive index must be strictly greater than Red (700 nm)
	TestTrue(TEXT("Violet refractive index (400 nm) must be greater than red refractive index (700 nm)"), NViolet > NRed);

	// Expected values from Cauchy formula: n(lambda) = 1.458 + 0.005 / lambda_um^2
	// For lambda = 0.400 um: n = 1.458 + 0.005 / 0.16 = 1.48925
	// For lambda = 0.700 um: n = 1.458 + 0.005 / 0.49 = 1.46820
	TestTrue(TEXT("Violet refractive index should be approx 1.489"), FMath::IsNearlyEqual(NViolet, 1.48925f, 0.002f));
	TestTrue(TEXT("Red refractive index should be approx 1.468"), FMath::IsNearlyEqual(NRed, 1.46820f, 0.002f));

	// Test RGB ordering: Blue (450 nm) > Green (532 nm) > Red (650 nm)
	const FVector RGB_IOR = GlassParams.CalculateRGBRefractiveIndices();
	TestTrue(TEXT("Blue refractive index must exceed Green refractive index"), RGB_IOR.Z > RGB_IOR.Y);
	TestTrue(TEXT("Green refractive index must exceed Red refractive index"), RGB_IOR.Y > RGB_IOR.X);

	// Test Abbe-derived index gives equivalent dispersion behavior
	const float NVioletAbbe = GlassParams.CalculateRefractiveIndexAbbe(WavelengthVioletNm);
	const float NRedAbbe = GlassParams.CalculateRefractiveIndexAbbe(WavelengthRedNm);
	TestTrue(TEXT("Abbe formulation violet index must exceed red index"), NVioletAbbe > NRedAbbe);

	return true;
}

/**
 * Validates dielectric Fresnel reflectance at normal incidence for borosilicate 3.3.
 * R_0 = ((n - 1) / (n + 1))^2 must be between 3.6% (0.036) and 3.7% (0.037) for n_d = 1.473.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlassFresnelReflectanceNormalIncidenceTest, "Labcraft.Rendering.Glass.FresnelReflectanceNormalIncidence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGlassFresnelReflectanceNormalIncidenceTest::RunTest(const FString& Parameters)
{
	// Arrange
	const FGlassMaterialParameters GlassParams;

	// Act
	const float R0 = GlassParams.CalculateFresnelR0();

	// Assert: R_0 = ((1.473 - 1)/(1.473 + 1))^2 = (0.473 / 2.473)^2 ~ 0.0365825 (3.658%)
	TestTrue(TEXT("Normal incidence Fresnel reflectance must be >= 0.036 (3.6%)"), R0 >= 0.036f);
	TestTrue(TEXT("Normal incidence Fresnel reflectance must be <= 0.037 (3.7%)"), R0 <= 0.037f);

	// Verify exact dielectric Fresnel formula at normal incidence (CosTheta = 1.0) matches R_0
	const float FDielectricNormal = GlassParams.CalculateFresnelDielectric(1.0f);
	TestTrue(TEXT("Dielectric Fresnel function at normal incidence matches R0 within tolerance"), FMath::IsNearlyEqual(FDielectricNormal, R0, 0.0001f));

	// Verify Fresnel at grazing angle approaches 1.0 (total reflection at glancing angles)
	const float FGrazing = GlassParams.CalculateFresnelDielectric(0.01f);
	TestTrue(TEXT("Fresnel reflectance near grazing angle approaches 1.0"), FGrazing > 0.8f);

	return true;
}

/**
 * Validates Young-Dupre contact angle meniscus elevation profile.
 * Confirms that meniscus perturbation height is non-negative everywhere and vanishes at vessel center.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlassMeniscusElevationProfileTest, "Labcraft.Rendering.Glass.MeniscusElevationProfile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGlassMeniscusElevationProfileTest::RunTest(const FString& Parameters)
{
	// Arrange: standard 25 mm radius (50 mm outer diameter) cylindrical laboratory vessel
	const FGlassMaterialParameters GlassParams;
	const float VesselRadiusMm = 25.0f;

	// Act & Assert 1: Height at wall (distance = 0 mm) must be strictly positive (concave capillary rise)
	const float HeightAtWall = GlassParams.CalculateMeniscusElevation(0.0f, VesselRadiusMm);
	TestTrue(TEXT("Meniscus height at vessel wall must be strictly positive (z_0 > 0)"), HeightAtWall > 0.0f);

	// Act & Assert 2: Height at vessel center (distance = VesselRadiusMm) must vanish (equal 0.0)
	const float HeightAtCenter = GlassParams.CalculateMeniscusElevation(VesselRadiusMm, VesselRadiusMm);
	TestEqual(TEXT("Meniscus height at vessel center must vanish exactly (0.0)"), HeightAtCenter, 0.0f);

	// Act & Assert 3: Beyond vessel center, height remains 0.0
	const float HeightBeyondCenter = GlassParams.CalculateMeniscusElevation(VesselRadiusMm + 10.0f, VesselRadiusMm);
	TestEqual(TEXT("Meniscus height beyond vessel center must remain 0.0"), HeightBeyondCenter, 0.0f);

	// Act & Assert 4: Monotonic non-negative decay across radial cross-section from wall to center
	float PreviousElevation = HeightAtWall;
	for (float Dist = 1.0f; Dist <= VesselRadiusMm; Dist += 1.0f)
	{
		const float Elevation = GlassParams.CalculateMeniscusElevation(Dist, VesselRadiusMm);
		TestTrue(TEXT("Meniscus elevation must be non-negative everywhere"), Elevation >= 0.0f);
		TestTrue(TEXT("Meniscus elevation must monotonically decrease towards vessel center"), Elevation <= PreviousElevation + 1e-5f);
		PreviousElevation = Elevation;
	}

	// Act & Assert 5: Surface normal perturbation check
	const FVector WallNormal = GlassParams.CalculateMeniscusNormal(0.0f, VesselRadiusMm, FVector(1.0f, 0.0f, 0.0f), FVector::UpVector);
	TestTrue(TEXT("Meniscus normal at wall tilts inward away from wall (negative X component)"), WallNormal.X < 0.0f);
	TestTrue(TEXT("Meniscus normal has positive vertical Z component"), WallNormal.Z > 0.0f);

	const FVector CenterNormal = GlassParams.CalculateMeniscusNormal(VesselRadiusMm, VesselRadiusMm, FVector(1.0f, 0.0f, 0.0f), FVector::UpVector);
	TestTrue(TEXT("Meniscus normal at center is unperturbed UpVector"), FMath::IsNearlyEqual(CenterNormal.Z, 1.0f, 0.001f));
	TestTrue(TEXT("Meniscus normal at center has zero horizontal component"), FMath::IsNearlyZero(CenterNormal.X, 0.001f));

	return true;
}

/**
 * Validates frosted ground-glass joint roughness parameters (Ra and Beckmann alpha).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlassFrostedJointRoughnessTest, "Labcraft.Rendering.Glass.FrostedJointRoughness",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGlassFrostedJointRoughnessTest::RunTest(const FString& Parameters)
{
	// Arrange & Act
	const FGlassMaterialParameters GlassParams;

	// Assert: Standard ground-glass taper joint parameters
	TestTrue(TEXT("Frosted joint Ra roughness is approx 1.6 microns"), FMath::IsNearlyEqual(GlassParams.FrostedRoughnessRaMicrons, 1.6f, 0.01f));
	TestTrue(TEXT("Frosted joint Beckmann alpha is approx 0.28"), FMath::IsNearlyEqual(GlassParams.FrostedBeckmannAlpha, 0.28f, 0.01f));
	TestTrue(TEXT("Frosted joint roughness is significantly greater than flame-polished glass roughness"), GlassParams.FrostedRoughness > GlassParams.ClearRoughness);

	return true;
}

/**
 * Validates thin-film interference calculation for organic solvent slicks on glass surfaces.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlassThinFilmInterferenceTest, "Labcraft.Rendering.Glass.ThinFilmInterference",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGlassThinFilmInterferenceTest::RunTest(const FString& Parameters)
{
	// Arrange
	const FGlassMaterialParameters GlassParams;
	const float ThicknessNm = 350.0f;
	const float CosTheta = 1.0f; // Normal incidence

	// Act
	const FLinearColor Reflectance = GlassParams.CalculateThinFilmInterference(ThicknessNm, CosTheta, 1.36f);

	// Assert: reflectances must be valid normalized intensities [0, 1]
	TestTrue(TEXT("Thin-film Red reflectance is bounded in [0, 1]"), Reflectance.R >= 0.0f && Reflectance.R <= 1.0f);
	TestTrue(TEXT("Thin-film Green reflectance is bounded in [0, 1]"), Reflectance.G >= 0.0f && Reflectance.G <= 1.0f);
	TestTrue(TEXT("Thin-film Blue reflectance is bounded in [0, 1]"), Reflectance.B >= 0.0f && Reflectance.B <= 1.0f);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
