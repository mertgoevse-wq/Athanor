// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Thermodynamics/ThermodynamicTypes.h"
#include "Bridge/ChemicalValidationFilter.h"
#include "AIBridgeSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAIBridgeHallucinationEvent, const FString&, CompoundId, const FString&, Reason);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAIBridgeOfflineTransitionEvent, bool, bIsOffline);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAIBridgePredictionReadyEvent, const FString&, CompoundId, const FChemicalSpectrumData&, Spectrum);

/**
 * Pure C++ Core AI inference bridge engine for headless testing and background execution.
 */
class LABCRAFTREACTIONENGINE_API FAIBridgeCore
{
public:
	FAIBridgeCore();
	~FAIBridgeCore();

	/**
	 * Immediately returns deterministic empirical heuristic in < 10 ms.
	 */
	FChemicalSpectrumData GetImmediateHeuristic(const FString& CompoundId, ESpectrumType SpectrumType);

	/**
	 * Executes simulated / live inference query with validation, retry, and timeout guarantees.
	 */
	FChemicalSpectrumData QueryInferenceWithValidation(
		const FString& CompoundId,
		ESpectrumType SpectrumType,
		bool bSimulateNetworkFailure = false,
		bool bSimulateMalformedJson = false,
		bool bSimulateHallucination = false,
		double TimeoutSeconds = 30.0);

	/**
	 * Resolves InChIKey collision by escalating to full canonical InChI string.
	 */
	FString ResolveInChIKeyCollision(const FString& InChIKey, const FString& FullCanonicalInChI);

	bool IsOfflineMode() const { return bIsOffline; }
	void SetOfflineMode(bool bOffline) { bIsOffline = bOffline; }

	int32 GetRetryCount() const { return RetryCount; }
	int32 GetCacheHitCount() const { return CacheHits; }
	int32 GetHallucinationCount() const { return HallucinationsCaught; }

	void ClearCache();

private:
	TMap<FString, FChemicalSpectrumData> MemoryCache;
	bool bIsOffline;
	int32 RetryCount;
	int32 CacheHits;
	int32 HallucinationsCaught;
};

/**
 * Game Instance Subsystem managing async LLM/Ollama chemistry model communication.
 */
UCLASS()
class LABCRAFTREACTIONENGINE_API UAIBridgeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UAIBridgeSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UPROPERTY(BlueprintAssignable, Category = "Labcraft AI Bridge")
	FOnAIBridgeHallucinationEvent OnHallucinationDetected;

	UPROPERTY(BlueprintAssignable, Category = "Labcraft AI Bridge")
	FOnAIBridgeOfflineTransitionEvent OnOfflineTransition;

	UPROPERTY(BlueprintAssignable, Category = "Labcraft AI Bridge")
	FOnAIBridgePredictionReadyEvent OnPredictionReady;

	UFUNCTION(BlueprintCallable, Category = "Labcraft AI Bridge")
	FChemicalSpectrumData RequestSpectrumImmediate(const FString& CompoundId, ESpectrumType SpectrumType);

	UFUNCTION(BlueprintCallable, Category = "Labcraft AI Bridge")
	bool IsInOfflineMode() const;

	FAIBridgeCore& GetBridgeCore() { return BridgeCore; }

private:
	FAIBridgeCore BridgeCore;
};
