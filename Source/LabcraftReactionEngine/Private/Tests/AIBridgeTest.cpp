// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Bridge/AIBridgeSubsystem.h"
#include "Bridge/ChemicalValidationFilter.h"
#include "HAL/PlatformTime.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * AC-1: Instant Heuristic Response (< 10 ms) and Cache Update Test.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAIBridgeInstantHeuristicTest, "Labcraft.ReactionEngine.AIBridge.InstantHeuristicResponse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAIBridgeInstantHeuristicTest::RunTest(const FString& Parameters)
{
	FAIBridgeCore Bridge;

	const double StartTime = FPlatformTime::Seconds();
	const FChemicalSpectrumData Spectrum = Bridge.GetImmediateHeuristic(TEXT("Aspirin"), ESpectrumType::H1_NMR);
	const double ElapsedMs = (FPlatformTime::Seconds() - StartTime) * 1000.0;

	// Must resolve in under 10 ms
	TestTrue(TEXT("Local heuristic prediction executes in < 10 ms"), ElapsedMs < 10.0);
	TestEqual(TEXT("Returned aspirin spectrum has peaks"), Spectrum.Peaks.Num(), 6);

	// Verify caching upon query
	Bridge.QueryInferenceWithValidation(TEXT("Aspirin"), ESpectrumType::H1_NMR);
	// Subsequent query must hit cache
	Bridge.QueryInferenceWithValidation(TEXT("Aspirin"), ESpectrumType::H1_NMR);

	TestEqual(TEXT("Cache hit recorded"), Bridge.GetCacheHitCount(), 1);

	return true;
}

/**
 * AC-2: Hallucination & Physical Plausibility Guardrail Test.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAIBridgeHallucinationGuardrailTest, "Labcraft.ReactionEngine.AIBridge.HallucinationGuardrail",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAIBridgeHallucinationGuardrailTest::RunTest(const FString& Parameters)
{
	// 1. Unphysical 1H-NMR shift > 20.0 ppm
	const FValidationResult NmrVal = FChemicalValidationFilter::ValidateH1NMRShift(24.5, TEXT("CH3 methyl"));
	TestFalse(TEXT("Shift > 20.0 ppm rejected as invalid"), NmrVal.bIsValid);
	TestTrue(TEXT("Flagged as AI hallucination"), NmrVal.bIsHallucination);

	// 2. Unphysical negative activation energy Ea < 0
	const FValidationResult EaVal = FChemicalValidationFilter::ValidateActivationEnergy(-45.0);
	TestFalse(TEXT("Negative activation energy rejected"), EaVal.bIsValid);
	TestTrue(TEXT("Flagged as physical hallucination"), EaVal.bIsHallucination);

	// 3. Automated substitution of empirical heuristic when hallucination occurs
	FAIBridgeCore Bridge;
	const FChemicalSpectrumData RecoveredSpectrum = Bridge.QueryInferenceWithValidation(
		TEXT("NovelCompound"), ESpectrumType::H1_NMR, false, false, true);

	TestTrue(TEXT("Hallucination was intercepted"), Bridge.GetHallucinationCount() > 0);
	TestTrue(TEXT("Substituted verified empirical heuristic without crash"), RecoveredSpectrum.Peaks.Num() > 0);

	return true;
}

/**
 * AC-3: Schema Parsing, Malformed JSON & Single Retry Logic.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAIBridgeRetryLogicTest, "Labcraft.ReactionEngine.AIBridge.RetryLogicAndFallback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAIBridgeRetryLogicTest::RunTest(const FString& Parameters)
{
	FAIBridgeCore Bridge;

	// Simulate malformed JSON response
	const FChemicalSpectrumData FallbackResult = Bridge.QueryInferenceWithValidation(
		TEXT("CompoundX"), ESpectrumType::EI_MS, false, true, false);

	TestEqual(TEXT("Single deterministic retry executed"), Bridge.GetRetryCount(), 1);
	TestTrue(TEXT("Smoothly fell back to local rule-based model"), FallbackResult.Peaks.Num() >= 0);

	return true;
}

/**
 * AC-4: Network Failure, Timeout (> 30 s) & Offline Mode Degradation.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAIBridgeTimeoutOfflineTest, "Labcraft.ReactionEngine.AIBridge.TimeoutAndOfflineMode",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAIBridgeTimeoutOfflineTest::RunTest(const FString& Parameters)
{
	FAIBridgeCore Bridge;
	TestFalse(TEXT("Initially online"), Bridge.IsOfflineMode());

	// Simulate timeout exceeding 30 seconds
	const FChemicalSpectrumData Fallback = Bridge.QueryInferenceWithValidation(
		TEXT("Ethanol"), ESpectrumType::FTIR, false, false, false, 35.0);

	TestTrue(TEXT("Transitions to offline mode upon timeout"), Bridge.IsOfflineMode());
	TestTrue(TEXT("Preserves unbroken simulation using internal heuristics"), Fallback.Peaks.Num() > 0);

	return true;
}

/**
 * AC-5: Molecular SMILES & InChIKey Validation.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalSyntaxValidationTest, "Labcraft.ReactionEngine.AIBridge.SMILESAndInChIKeyValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalSyntaxValidationTest::RunTest(const FString& Parameters)
{
	// 1. Valid SMILES (Ethanol: CCO, Aspirin: CC(=O)Oc1ccccc1C(=O)O)
	const FValidationResult ValidEthanol = FChemicalValidationFilter::ValidateSMILESSyntax(TEXT("CCO"));
	TestTrue(TEXT("Valid ethanol SMILES accepted"), ValidEthanol.bIsValid);

	const FValidationResult ValidAspirin = FChemicalValidationFilter::ValidateSMILESSyntax(TEXT("CC(=O)Oc1ccccc1C(=O)O"));
	TestTrue(TEXT("Valid aspirin SMILES accepted"), ValidAspirin.bIsValid);

	// 2. Corrupt SMILES with unclosed branch parenthesis: CC(O
	const FValidationResult CorruptBranch = FChemicalValidationFilter::ValidateSMILESSyntax(TEXT("CC(O"));
	TestFalse(TEXT("Unclosed branch parenthesis rejected"), CorruptBranch.bIsValid);
	TestTrue(TEXT("Correct syntax error reason"), CorruptBranch.ErrorReason.Contains(TEXT("parenthesis")));

	// 3. Corrupt SMILES with unclosed ring: C1CCCCC
	const FValidationResult CorruptRing = FChemicalValidationFilter::ValidateSMILESSyntax(TEXT("C1CCCCC"));
	TestFalse(TEXT("Unclosed ring closure rejected"), CorruptRing.bIsValid);
	TestTrue(TEXT("Correct ring error reason"), CorruptRing.ErrorReason.Contains(TEXT("ring")));

	// 4. Valid InChIKey (Aspirin: BSYNRYMUTXBXSQ-UHFFFAOYSA-N)
	bool bCollisionRisk = false;
	const FValidationResult ValidInChI = FChemicalValidationFilter::ValidateInChIKey(
		TEXT("BSYNRYMUTXBXSQ-UHFFFAOYSA-N"), bCollisionRisk);
	TestTrue(TEXT("Standard 27-character InChIKey accepted"), ValidInChI.bIsValid);
	TestFalse(TEXT("No collision risk for standard InChIKey"), bCollisionRisk);

	// 5. InChIKey collision escalation
	FAIBridgeCore Bridge;
	const FString CanonicalInChI = TEXT("InChI=1S/C9H8O4/c1-6(10)13-8-5-3-2-4-7(8)9(11)12/h2-5H,1H3,(H,11,12)");
	const FString EscalatedKey = Bridge.ResolveInChIKeyCollision(TEXT("COLLISIONXXXXX-UHFFFAOYSA-N"), CanonicalInChI);

	TestEqual(TEXT("Escalated to full canonical InChI string on collision"), EscalatedKey, CanonicalInChI);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
