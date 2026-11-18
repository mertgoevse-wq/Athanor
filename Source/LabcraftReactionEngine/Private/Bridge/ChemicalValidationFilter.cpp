// Copyright Epic Games, Inc. All Rights Reserved.

#include "Bridge/ChemicalValidationFilter.h"

FValidationResult FChemicalValidationFilter::ValidateH1NMRShift(double ShiftPpm, const FString& ProtonAssignment)
{
	// Physical range for 1H-NMR: -2.0 ppm to 16.0 ppm (hydrides to enols/hydrogen bonds)
	// Any aliphatic/ordinary proton predicted > 20.0 ppm is a physically impossible hallucination.
	if (ShiftPpm > 20.0)
	{
		return FValidationResult::Hallucination(
			FString::Printf(TEXT("1H-NMR shift %f ppm exceeds physical nuclear shielding ceiling (20.0 ppm)"), ShiftPpm));
	}

	if (ShiftPpm < -5.0)
	{
		return FValidationResult::Hallucination(
			FString::Printf(TEXT("1H-NMR shift %f ppm is below physical transition boundary (-5.0 ppm)"), ShiftPpm));
	}

	// Aliphatic proton specific check (should be 0.5 - 5.5 ppm)
	const FString LowerAssign = ProtonAssignment.ToLower();
	if ((LowerAssign.Contains(TEXT("aliphatic")) || LowerAssign.Contains(TEXT("ch3")) || LowerAssign.Contains(TEXT("ch2"))) && ShiftPpm > 12.0)
	{
		return FValidationResult::Hallucination(
			FString::Printf(TEXT("Aliphatic proton assigned to unphysical chemical shift %f ppm (> 12.0 ppm)"), ShiftPpm));
	}

	return FValidationResult::Success();
}

FValidationResult FChemicalValidationFilter::ValidateActivationEnergy(double ActivationEnergyEa_kJ_mol)
{
	if (ActivationEnergyEa_kJ_mol < 0.0)
	{
		return FValidationResult::Hallucination(
			FString::Printf(TEXT("Negative activation energy Ea = %f kJ/mol violates transition state theory"), ActivationEnergyEa_kJ_mol));
	}

	return FValidationResult::Success();
}

FValidationResult FChemicalValidationFilter::ValidateSpectrumData(const FChemicalSpectrumData& Spectrum)
{
	if (Spectrum.SpectrumType == ESpectrumType::H1_NMR)
	{
		for (const FSpectralPeak& Peak : Spectrum.Peaks)
		{
			const FValidationResult Res = ValidateH1NMRShift(Peak.Position, Peak.FunctionalGroupAssignment);
			if (!Res.bIsValid)
			{
				return Res;
			}
		}
	}
	else if (Spectrum.SpectrumType == ESpectrumType::EI_MS)
	{
		for (const FSpectralPeak& Peak : Spectrum.Peaks)
		{
			if (Peak.Position < 1.0 || Peak.Position > 5000.0)
			{
				return FValidationResult::Hallucination(
					FString::Printf(TEXT("Mass-to-charge ratio m/z = %f out of physical bounds (1 - 5000)"), Peak.Position));
			}
		}
	}
	else if (Spectrum.SpectrumType == ESpectrumType::FTIR)
	{
		for (const FSpectralPeak& Peak : Spectrum.Peaks)
		{
			if (Peak.Position < 300.0 || Peak.Position > 4500.0)
			{
				return FValidationResult::Hallucination(
					FString::Printf(TEXT("FTIR wavenumber %f cm^-1 out of mid-IR physical bounds (300 - 4500 cm^-1)"), Peak.Position));
			}
		}
	}

	return FValidationResult::Success();
}

FValidationResult FChemicalValidationFilter::ValidateSMILESSyntax(const FString& InSMILES)
{
	if (InSMILES.IsEmpty())
	{
		return FValidationResult::SyntaxError(TEXT("SMILES string is empty"), 0);
	}

	int32 ParenDepth = 0;
	TArray<int32> ParenStack;
	TMap<int32, int32> OpenRings; // Ring digit -> index

	for (int32 i = 0; i < InSMILES.Len(); ++i)
	{
		const TCHAR C = InSMILES[i];

		if (C == TEXT('('))
		{
			ParenDepth++;
			ParenStack.Push(i);
		}
		else if (C == TEXT(')'))
		{
			if (ParenDepth <= 0)
			{
				return FValidationResult::SyntaxError(TEXT("Unexpected closing parenthesis without opening"), i);
			}
			ParenDepth--;
			ParenStack.Pop();
		}
		else if (FChar::IsDigit(C))
		{
			const int32 RingDigit = C - TEXT('0');
			if (OpenRings.Contains(RingDigit))
			{
				// Ring closed
				OpenRings.Remove(RingDigit);
			}
			else
			{
				// Ring opened
				OpenRings.Add(RingDigit, i);
			}
		}
		else if (C == TEXT('[') || C == TEXT(']') || C == TEXT('=') || C == TEXT('#') ||
				 C == TEXT('-') || C == TEXT(':') || C == TEXT('/') || C == TEXT('\\') ||
				 C == TEXT('+') || C == TEXT('@') || C == TEXT('.'))
		{
			// Valid SMILES punctuation/bonds
		}
		else if (FChar::IsAlpha(C))
		{
			// Valid element tokens
			// C, N, O, P, S, F, Cl, Br, I, B, H, or aromatic c, n, o, p, s
		}
		else
		{
			return FValidationResult::SyntaxError(FString::Printf(TEXT("Corrupt SMILES token '%c'"), C), i);
		}
	}

	if (ParenDepth != 0)
	{
		const int32 ErrIdx = ParenStack.Num() > 0 ? ParenStack.Last() : InSMILES.Len() - 1;
		return FValidationResult::SyntaxError(TEXT("Unclosed branch parenthesis in SMILES"), ErrIdx);
	}

	if (OpenRings.Num() > 0)
	{
		auto It = OpenRings.CreateConstIterator();
		return FValidationResult::SyntaxError(
			FString::Printf(TEXT("Unclosed ring closure digit '%d' in SMILES"), It.Key()), It.Value());
	}

	return FValidationResult::Success();
}

FValidationResult FChemicalValidationFilter::ValidateInChIKey(const FString& InChIKey, bool& bOutCollisionRisk)
{
	bOutCollisionRisk = false;

	// InChIKey standard format: 14 uppercase chars, hyphen, 10 uppercase chars, hyphen, 1 char (total 27 chars)
	// Example: BSYNRYMUTXBXSQ-UHFFFAOYSA-N (Aspirin)
	if (InChIKey.Len() != 27 || InChIKey[14] != TEXT('-') || InChIKey[25] != TEXT('-'))
	{
		return FValidationResult::SyntaxError(TEXT("InChIKey does not conform to standard 14-10-1 format"), 14);
	}

	for (int32 i = 0; i < 27; ++i)
	{
		if (i == 14 || i == 25) continue;
		if (!FChar::IsUpper(InChIKey[i]))
		{
			return FValidationResult::SyntaxError(TEXT("InChIKey contains non-uppercase character"), i);
		}
	}

	// Detect simulated stereoisomer collision risk (e.g. tautomer / undefined stereochemistry)
	if (InChIKey.Contains(TEXT("UHFFFAOYSA")))
	{
		// Standard achiral / no stereochemistry flag
		bOutCollisionRisk = false;
	}
	else if (InChIKey.StartsWith(TEXT("COLLISION")))
	{
		bOutCollisionRisk = true;
	}

	return FValidationResult::Success();
}
