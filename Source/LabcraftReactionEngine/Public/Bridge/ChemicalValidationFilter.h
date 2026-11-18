// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Thermodynamics/ThermodynamicTypes.h"

/**
 * Result of physical chemistry sanity checking and hallucination detection.
 */
struct LABCRAFTREACTIONENGINE_API FValidationResult
{
	bool bIsValid;
	bool bIsHallucination;
	FString ErrorReason;
	int32 ErrorPosition;

	FValidationResult()
		: bIsValid(true)
		, bIsHallucination(false)
		, ErrorReason(TEXT(""))
		, ErrorPosition(-1)
	{
	}

	static FValidationResult Success()
	{
		return FValidationResult();
	}

	static FValidationResult Hallucination(const FString& Reason)
	{
		FValidationResult Res;
		Res.bIsValid = false;
		Res.bIsHallucination = true;
		Res.ErrorReason = Reason;
		return Res;
	}

	static FValidationResult SyntaxError(const FString& Reason, int32 Pos)
	{
		FValidationResult Res;
		Res.bIsValid = false;
		Res.bIsHallucination = false;
		Res.ErrorReason = Reason;
		Res.ErrorPosition = Pos;
		return Res;
	}
};

/**
 * Physical validation filter and chemical structure validator.
 * Validates untrusted LLM outputs and chemical notation (SMILES/InChIKey).
 */
class LABCRAFTREACTIONENGINE_API FChemicalValidationFilter
{
public:
	/**
	 * Validates 1H-NMR chemical shift against physical nuclear shielding limits.
	 * Shifts > 20.0 ppm for aliphatic/ordinary protons violate physical reality.
	 */
	static FValidationResult ValidateH1NMRShift(double ShiftPpm, const FString& ProtonAssignment);

	/**
	 * Validates kinetic activation energy Ea. Negative activation energy in standard thermal reactions is unphysical.
	 */
	static FValidationResult ValidateActivationEnergy(double ActivationEnergyEa_kJ_mol);

	/**
	 * Validates entire chemical spectrum data table from AI inference.
	 */
	static FValidationResult ValidateSpectrumData(const FChemicalSpectrumData& Spectrum);

	/**
	 * Validates simplified molecular-input line-entry system (SMILES) syntax:
	 * Checks balanced branches (), balanced ring closures, valid atomic and aromatic symbols.
	 */
	static FValidationResult ValidateSMILESSyntax(const FString& InSMILES);

	/**
	 * Validates InChIKey 14-10-1 format and detects simulated hash collisions.
	 */
	static FValidationResult ValidateInChIKey(const FString& InChIKey, bool& bOutCollisionRisk);
};
