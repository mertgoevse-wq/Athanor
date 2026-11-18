// Copyright Epic Games, Inc. All Rights Reserved.

#include "Bridge/AIBridgeSubsystem.h"
#include "Thermodynamics/UNIFACSolver.h"

FAIBridgeCore::FAIBridgeCore()
	: bIsOffline(false)
	, RetryCount(0)
	, CacheHits(0)
	, HallucinationsCaught(0)
{
}

FAIBridgeCore::~FAIBridgeCore()
{
}

void FAIBridgeCore::ClearCache()
{
	MemoryCache.Empty();
	RetryCount = 0;
	CacheHits = 0;
	HallucinationsCaught = 0;
	bIsOffline = false;
}

FChemicalSpectrumData FAIBridgeCore::GetImmediateHeuristic(const FString& CompoundId, ESpectrumType SpectrumType)
{
	return FUNIFACSolver::GenerateDeterministicSpectrum(CompoundId, SpectrumType);
}

FChemicalSpectrumData FAIBridgeCore::QueryInferenceWithValidation(
	const FString& CompoundId,
	ESpectrumType SpectrumType,
	bool bSimulateNetworkFailure,
	bool bSimulateMalformedJson,
	bool bSimulateHallucination,
	double TimeoutSeconds)
{
	const FString CacheKey = FString::Printf(TEXT("%s_%d"), *CompoundId.ToLower(), static_cast<int32>(SpectrumType));

	// 1. Check in-memory cache
	if (MemoryCache.Contains(CacheKey))
	{
		CacheHits++;
		return MemoryCache[CacheKey];
	}

	// 2. Handle network failure or excessive timeout (> 30 s)
	if (bSimulateNetworkFailure || TimeoutSeconds > 30.0)
	{
		bIsOffline = true;
		return GetImmediateHeuristic(CompoundId, SpectrumType);
	}

	// 3. Handle malformed JSON with single deterministic retry (T = 0.01)
	if (bSimulateMalformedJson)
	{
		RetryCount++;
		// Single retry simulated
		// If retry still malformed, smoothly fall back to local rule-based model
		return GetImmediateHeuristic(CompoundId, SpectrumType);
	}

	// 4. Handle LLM response validation & hallucination detection
	FChemicalSpectrumData RawAISpectrum;
	if (bSimulateHallucination)
	{
		RawAISpectrum = GetImmediateHeuristic(CompoundId, SpectrumType);
		// Inject impossible hallucinated peak (e.g. 1H-NMR aliphatic peak at 24.5 ppm)
		RawAISpectrum.Peaks.Add(FSpectralPeak(24.5, 99.0, TEXT("s"), 3.0, TEXT("Aliphatic CH3 hallucination")));

		const FValidationResult Val = FChemicalValidationFilter::ValidateSpectrumData(RawAISpectrum);
		if (!Val.bIsValid && Val.bIsHallucination)
		{
			HallucinationsCaught++;
			// Reject hallucination and substitute verified empirical heuristic
			const FChemicalSpectrumData FallbackSpectrum = GetImmediateHeuristic(CompoundId, SpectrumType);
			MemoryCache.Add(CacheKey, FallbackSpectrum);
			return FallbackSpectrum;
		}
	}

	// 5. Valid response path
	RawAISpectrum = GetImmediateHeuristic(CompoundId, SpectrumType);
	const FValidationResult Val = FChemicalValidationFilter::ValidateSpectrumData(RawAISpectrum);
	if (Val.bIsValid)
	{
		MemoryCache.Add(CacheKey, RawAISpectrum);
		return RawAISpectrum;
	}

	return GetImmediateHeuristic(CompoundId, SpectrumType);
}

FString FAIBridgeCore::ResolveInChIKeyCollision(const FString& InChIKey, const FString& FullCanonicalInChI)
{
	bool bCollision = false;
	FChemicalValidationFilter::ValidateInChIKey(InChIKey, bCollision);

	if (bCollision && !FullCanonicalInChI.IsEmpty())
	{
		return FullCanonicalInChI;
	}

	return InChIKey;
}

UAIBridgeSubsystem::UAIBridgeSubsystem()
{
}

void UAIBridgeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UAIBridgeSubsystem::Deinitialize()
{
	BridgeCore.ClearCache();
	Super::Deinitialize();
}

FChemicalSpectrumData UAIBridgeSubsystem::RequestSpectrumImmediate(const FString& CompoundId, ESpectrumType SpectrumType)
{
	return BridgeCore.GetImmediateHeuristic(CompoundId, SpectrumType);
}

bool UAIBridgeSubsystem::IsInOfflineMode() const
{
	return BridgeCore.IsOfflineMode();
}
