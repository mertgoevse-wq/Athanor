// Copyright Epic Games, Inc. All Rights Reserved.

#include "Thermodynamics/UNIFACSolver.h"

FChemicalSpectrumData FUNIFACSolver::GenerateDeterministicSpectrum(
	const FString& CompoundId,
	ESpectrumType SpectrumType,
	double FieldFrequencyMHz,
	const FString& Solvent)
{
	FChemicalSpectrumData Spectrum;
	Spectrum.SpectrumType = SpectrumType;
	Spectrum.CompoundName = CompoundId;
	Spectrum.Solvent = Solvent;
	Spectrum.FrequencyMHz = FieldFrequencyMHz;

	// Normalize lookup ID
	const FString LowerId = CompoundId.ToLower();

	if (SpectrumType == ESpectrumType::H1_NMR)
	{
		Spectrum.MinRange = 0.0;
		Spectrum.MaxRange = 14.0;

		if (LowerId.Contains(TEXT("aspirin")) || LowerId.Contains(TEXT("acetylsalicylic")))
		{
			// Aspirin 1H-NMR in CDCl3 at 600 MHz:
			// 1. Acetyl CH3 singlet at 2.35 ppm (3H)
			// 2. Aromatic H (ortho to OAc) doublet at 7.13 ppm (1H, J = 8.1 Hz)
			// 3. Aromatic H (para to OAc) triplet/td at 7.34 ppm (1H, J = 7.6, 1.2 Hz)
			// 4. Aromatic H (meta to OAc) td at 7.62 ppm (1H, J = 7.8, 1.6 Hz)
			// 5. Aromatic H (ortho to COOH) dd at 8.12 ppm (1H, J = 7.9, 1.6 Hz)
			// 6. Carboxylic acid COOH broad singlet at 11.2 ppm (1H)
			Spectrum.Peaks.Add(FSpectralPeak(2.35, 95.0, TEXT("s"), 3.0, TEXT("CH3 (acetyl ester)")));
			Spectrum.Peaks.Add(FSpectralPeak(7.13, 45.0, TEXT("d"), 1.0, TEXT("Aromatic C(3)-H ortho to OAc")));
			Spectrum.Peaks.Add(FSpectralPeak(7.34, 48.0, TEXT("td"), 1.0, TEXT("Aromatic C(5)-H para to OAc")));
			Spectrum.Peaks.Add(FSpectralPeak(7.62, 52.0, TEXT("td"), 1.0, TEXT("Aromatic C(4)-H meta to OAc")));
			Spectrum.Peaks.Add(FSpectralPeak(8.12, 60.0, TEXT("dd"), 1.0, TEXT("Aromatic C(6)-H ortho to COOH")));
			Spectrum.Peaks.Add(FSpectralPeak(11.20, 20.0, TEXT("br s"), 1.0, TEXT("COOH (carboxylic acid)")));
		}
		else if (LowerId.Contains(TEXT("ethanol")))
		{
			// Ethanol 1H-NMR:
			// 1. CH3 triplet at 1.22 ppm (3H, J = 7.1 Hz)
			// 2. OH broad singlet at 2.45 ppm (1H)
			// 3. CH2 quartet at 3.69 ppm (2H, J = 7.1 Hz)
			Spectrum.Peaks.Add(FSpectralPeak(1.22, 100.0, TEXT("t"), 3.0, TEXT("CH3 methyl")));
			Spectrum.Peaks.Add(FSpectralPeak(2.45, 25.0, TEXT("br s"), 1.0, TEXT("OH hydroxyl")));
			Spectrum.Peaks.Add(FSpectralPeak(3.69, 72.0, TEXT("q"), 2.0, TEXT("CH2 methylene")));
		}
		else if (LowerId.Contains(TEXT("acetic")) || LowerId.Contains(TEXT("acetate")))
		{
			Spectrum.Peaks.Add(FSpectralPeak(2.10, 100.0, TEXT("s"), 3.0, TEXT("CH3 methyl")));
			Spectrum.Peaks.Add(FSpectralPeak(11.45, 30.0, TEXT("br s"), 1.0, TEXT("COOH carboxylic acid")));
		}
		else if (LowerId.Contains(TEXT("acetone")))
		{
			Spectrum.Peaks.Add(FSpectralPeak(2.17, 100.0, TEXT("s"), 6.0, TEXT("2x CH3 methyl")));
		}
		else if (LowerId.Contains(TEXT("salicylic")))
		{
			Spectrum.Peaks.Add(FSpectralPeak(6.92, 50.0, TEXT("d"), 1.0, TEXT("Aromatic C(3)-H")));
			Spectrum.Peaks.Add(FSpectralPeak(7.01, 48.0, TEXT("t"), 1.0, TEXT("Aromatic C(5)-H")));
			Spectrum.Peaks.Add(FSpectralPeak(7.53, 52.0, TEXT("td"), 1.0, TEXT("Aromatic C(4)-H")));
			Spectrum.Peaks.Add(FSpectralPeak(7.94, 65.0, TEXT("dd"), 1.0, TEXT("Aromatic C(6)-H")));
			Spectrum.Peaks.Add(FSpectralPeak(10.45, 35.0, TEXT("br s"), 1.0, TEXT("Ar-OH phenolic")));
			Spectrum.Peaks.Add(FSpectralPeak(11.85, 25.0, TEXT("br s"), 1.0, TEXT("COOH carboxylic acid")));
		}
		else
		{
			// Generic fallback peak
			Spectrum.Peaks.Add(FSpectralPeak(7.26, 10.0, TEXT("s"), 0.0, TEXT("Residual CHCl3 solvent peak")));
		}
	}
	else if (SpectrumType == ESpectrumType::C13_NMR)
	{
		Spectrum.MinRange = 0.0;
		Spectrum.MaxRange = 220.0;

		if (LowerId.Contains(TEXT("aspirin")) || LowerId.Contains(TEXT("acetylsalicylic")))
		{
			// Aspirin 13C-NMR:
			// 1. Acetyl CH3 at 20.9 ppm
			// 2. Aromatic C-1 (ipso to COOH) at 122.2 ppm
			// 3. Aromatic C-3 at 123.9 ppm
			// 4. Aromatic C-5 at 126.1 ppm
			// 5. Aromatic C-6 at 132.5 ppm
			// 6. Aromatic C-4 at 134.8 ppm
			// 7. Aromatic C-2 (ipso to OAc) at 151.2 ppm
			// 8. Ester carbonyl C=O at 169.8 ppm
			// 9. Carboxylic acid carbonyl C=O at 170.2 ppm
			Spectrum.Peaks.Add(FSpectralPeak(20.9, 65.0, TEXT("s"), 0.0, TEXT("CH3 acetyl")));
			Spectrum.Peaks.Add(FSpectralPeak(122.2, 35.0, TEXT("s"), 0.0, TEXT("C(1) ipso-COOH")));
			Spectrum.Peaks.Add(FSpectralPeak(123.9, 78.0, TEXT("s"), 0.0, TEXT("C(3) aromatic")));
			Spectrum.Peaks.Add(FSpectralPeak(126.1, 80.0, TEXT("s"), 0.0, TEXT("C(5) aromatic")));
			Spectrum.Peaks.Add(FSpectralPeak(132.5, 82.0, TEXT("s"), 0.0, TEXT("C(6) aromatic")));
			Spectrum.Peaks.Add(FSpectralPeak(134.8, 85.0, TEXT("s"), 0.0, TEXT("C(4) aromatic")));
			Spectrum.Peaks.Add(FSpectralPeak(151.2, 40.0, TEXT("s"), 0.0, TEXT("C(2) ipso-OAc")));
			Spectrum.Peaks.Add(FSpectralPeak(169.8, 45.0, TEXT("s"), 0.0, TEXT("C=O ester carbonyl")));
			Spectrum.Peaks.Add(FSpectralPeak(170.2, 42.0, TEXT("s"), 0.0, TEXT("C=O carboxylic acid carbonyl")));
		}
		else if (LowerId.Contains(TEXT("ethanol")))
		{
			Spectrum.Peaks.Add(FSpectralPeak(18.2, 85.0, TEXT("s"), 0.0, TEXT("CH3 methyl")));
			Spectrum.Peaks.Add(FSpectralPeak(58.3, 100.0, TEXT("s"), 0.0, TEXT("CH2-OH methylene")));
		}
		else
		{
			Spectrum.Peaks.Add(FSpectralPeak(77.16, 100.0, TEXT("t"), 0.0, TEXT("CDCl3 solvent triplet (77.16 ppm)")));
		}
	}
	else if (SpectrumType == ESpectrumType::EI_MS)
	{
		Spectrum.MinRange = 10.0;
		Spectrum.MaxRange = 300.0;

		if (LowerId.Contains(TEXT("aspirin")) || LowerId.Contains(TEXT("acetylsalicylic")))
		{
			// Aspirin EI-MS (70 eV):
			// Molecular ion [M]+ at m/z 180 (weak ~2-5%)
			// Loss of ketene [M - C2H2O]+: m/z 138 (base peak 100%, salicylic acid radical cation)
			// Loss of OH from salicylic acid: m/z 120 (phenolic acylium ion, ~75%)
			// Loss of CO: m/z 92 (~40%)
			// Further fragmentation: m/z 64 (~20%)
			// Acetyl cation [CH3CO]+: m/z 43 (~65%)
			Spectrum.Peaks.Add(FSpectralPeak(43.0, 65.0, TEXT("singlet"), 0.0, TEXT("[CH3CO]+ acetyl cation")));
			Spectrum.Peaks.Add(FSpectralPeak(64.0, 20.0, TEXT("singlet"), 0.0, TEXT("[C5H4]+ cyclopentadiene fragment")));
			Spectrum.Peaks.Add(FSpectralPeak(92.0, 42.0, TEXT("singlet"), 0.0, TEXT("[C6H4O]+ phenoxy radical cation")));
			Spectrum.Peaks.Add(FSpectralPeak(120.0, 78.0, TEXT("singlet"), 0.0, TEXT("[M - C2H2O - H2O]+ acylium ion")));
			Spectrum.Peaks.Add(FSpectralPeak(138.0, 100.0, TEXT("singlet"), 0.0, TEXT("[M - C2H2O]+ salicylic acid base peak")));
			Spectrum.Peaks.Add(FSpectralPeak(180.0, 4.5, TEXT("singlet"), 0.0, TEXT("[M]+ molecular ion C9H8O4")));
		}
		else if (LowerId.Contains(TEXT("ethanol")))
		{
			// Ethanol EI-MS:
			// Molecular ion [M]+ at m/z 46 (~15%)
			// Base peak [CH2=OH]+ at m/z 31 (100%)
			// [M - H]+ at m/z 45 (~40%)
			// [CH3]+ at m/z 15 (~10%)
			Spectrum.Peaks.Add(FSpectralPeak(15.0, 12.0, TEXT("singlet"), 0.0, TEXT("[CH3]+ methyl cation")));
			Spectrum.Peaks.Add(FSpectralPeak(31.0, 100.0, TEXT("singlet"), 0.0, TEXT("[CH2=OH]+ oxonium base peak")));
			Spectrum.Peaks.Add(FSpectralPeak(45.0, 38.0, TEXT("singlet"), 0.0, TEXT("[M - H]+ ethoxy cation")));
			Spectrum.Peaks.Add(FSpectralPeak(46.0, 16.0, TEXT("singlet"), 0.0, TEXT("[M]+ molecular ion C2H6O")));
		}
	}
	else if (SpectrumType == ESpectrumType::FTIR)
	{
		Spectrum.MinRange = 400.0;
		Spectrum.MaxRange = 4000.0;

		if (LowerId.Contains(TEXT("aspirin")) || LowerId.Contains(TEXT("acetylsalicylic")))
		{
			// Aspirin FTIR key absorption bands (cm^-1):
			// 1. Carboxylic acid O-H broad envelope: 2500 - 3300 cm^-1
			// 2. Ester carbonyl C=O stretch: 1754 cm^-1
			// 3. Carboxylic acid C=O stretch: 1685 cm^-1
			// 4. Aromatic ring C=C stretch: 1606 cm^-1 and 1582 cm^-1
			// 5. C-O ester stretch: 1188 cm^-1 and 1222 cm^-1
			Spectrum.Peaks.Add(FSpectralPeak(2950.0, 35.0, TEXT("broad"), 0.0, TEXT("O-H carboxylic acid envelope (2500-3300 cm^-1)")));
			Spectrum.Peaks.Add(FSpectralPeak(1754.0, 92.0, TEXT("sharp"), 0.0, TEXT("C=O ester carbonyl stretch")));
			Spectrum.Peaks.Add(FSpectralPeak(1685.0, 88.0, TEXT("sharp"), 0.0, TEXT("C=O carboxylic acid carbonyl stretch")));
			Spectrum.Peaks.Add(FSpectralPeak(1606.0, 60.0, TEXT("sharp"), 0.0, TEXT("C=C aromatic ring skeletal stretch")));
			Spectrum.Peaks.Add(FSpectralPeak(1222.0, 80.0, TEXT("sharp"), 0.0, TEXT("C-O acetate ester stretch")));
			Spectrum.Peaks.Add(FSpectralPeak(1188.0, 75.0, TEXT("sharp"), 0.0, TEXT("C-O carboxylic acid stretch")));
		}
		else if (LowerId.Contains(TEXT("ethanol")))
		{
			Spectrum.Peaks.Add(FSpectralPeak(3350.0, 85.0, TEXT("broad"), 0.0, TEXT("O-H stretch hydrogen-bonded")));
			Spectrum.Peaks.Add(FSpectralPeak(2975.0, 70.0, TEXT("sharp"), 0.0, TEXT("C-H sp3 stretch")));
			Spectrum.Peaks.Add(FSpectralPeak(1050.0, 90.0, TEXT("sharp"), 0.0, TEXT("C-O primary alcohol stretch")));
		}
	}

	return Spectrum;
}
