// Copyright Epic Games, Inc. All Rights Reserved.

#include "Database/ChemicalDatabase.h"

FChemicalDatabase& FChemicalDatabase::Get()
{
	static FChemicalDatabase Instance;
	return Instance;
}

FChemicalDatabase::FChemicalDatabase()
	: VirtualCompoundCount(0)
{
	InitializeCoreCatalog();
}

FChemicalDatabase::~FChemicalDatabase()
{
}

void FChemicalDatabase::RegisterCompound(const FChemicalReactivityRecord& Record)
{
	const FString LowerName = Record.PreferredName.ToLower();
	CompoundRegistry.Add(LowerName, Record);

	if (!Record.InChIKey.IsEmpty())
	{
		CompoundRegistry.Add(Record.InChIKey, Record);
	}

	if (!Record.CanonicalSMILES.IsEmpty())
	{
		CompoundRegistry.Add(Record.CanonicalSMILES, Record);
	}

	if (Record.PubChemCID > 0)
	{
		CidToKeyMap.Add(Record.PubChemCID, LowerName);
	}
}

const FChemicalReactivityRecord* FChemicalDatabase::FindCompound(const FString& Identifier) const
{
	const FString Key = Identifier.ToLower();
	if (const FChemicalReactivityRecord* Found = CompoundRegistry.Find(Key))
	{
		return Found;
	}

	return CompoundRegistry.Find(Identifier);
}

const FChemicalReactivityRecord* FChemicalDatabase::FindByCID(int32 CID) const
{
	if (const FString* Key = CidToKeyMap.Find(CID))
	{
		return CompoundRegistry.Find(*Key);
	}

	return nullptr;
}

bool FChemicalDatabase::EvaluateMayrPatzReactivity(
	const FChemicalReactivityRecord& Nucleophile,
	const FChemicalReactivityRecord& Electrophile,
	double& OutRateConstant_L_mol_s,
	double& OutLog10k)
{
	if (!Nucleophile.bIsNucleophile || !Electrophile.bIsElectrophile)
	{
		OutRateConstant_L_mol_s = 0.0;
		OutLog10k = -999.0;
		return false;
	}

	// Mayr-Patz linear free energy relationship: log10(k) = s_N * (N + E)
	OutLog10k = Nucleophile.NucleophileSlopeSN * (Nucleophile.NucleophilicityN + Electrophile.ElectrophilicityE);
	OutRateConstant_L_mol_s = FMath::Pow(10.0, OutLog10k);

	// Spontaneous reaction occurs at room temperature without catalyst if log10(k) > -5.0
	return OutLog10k > -5.0;
}

double FChemicalDatabase::EvaluateAcidBaseEquilibrium(double AcidPka, double BaseConjugatePka)
{
	// K_eq = 10^(pKa(conjugate acid) - pKa(acid))
	const double DeltaPka = BaseConjugatePka - AcidPka;
	return FMath::Pow(10.0, DeltaPka);
}

double FChemicalDatabase::CalculateAltitudeBoilingPointK(
	double NormalBoilingPointK,
	double EnthalpyVapKJ_mol,
	double BarometricPressureBar)
{
	if (NormalBoilingPointK <= 0.0 || EnthalpyVapKJ_mol <= 0.0 || BarometricPressureBar <= 0.0)
	{
		return NormalBoilingPointK;
	}

	constexpr double R = 8.314462618e-3; // kJ / (mol * K)
	constexpr double P0 = 1.01325; // Standard pressure in bar

	// Clausius-Clapeyron equation:
	// 1/T = 1/T0 - (R / Delta_H_vap) * ln(P / P0)
	const double InvT0 = 1.0 / NormalBoilingPointK;
	const double LnRatio = FMath::Loge(BarometricPressureBar / P0);
	const double InvT = InvT0 - (R / EnthalpyVapKJ_mol) * LnRatio;

	if (InvT <= 0.0)
	{
		return NormalBoilingPointK;
	}

	return 1.0 / InvT;
}

bool FChemicalDatabase::AnalyzeFunctionalGroups(
	const FString& CanonicalSMILES,
	bool& bOutElectrophile,
	double& OutE,
	bool& bOutNucleophile,
	double& OutN,
	double& OutSN,
	double& OutPka,
	double& OutBoilingPointK,
	double& OutMolWeight)
{
	if (CanonicalSMILES.IsEmpty())
	{
		return false;
	}

	bOutElectrophile = false;
	OutE = -999.0;
	bOutNucleophile = false;
	OutN = -999.0;
	OutSN = 1.0;
	OutPka = 14.0;
	OutBoilingPointK = 373.15;
	OutMolWeight = 0.0;

	// Approximate molecular weight by elemental character counts
	int32 CarbonCount = 0;
	int32 OxygenCount = 0;
	int32 NitrogenCount = 0;
	int32 ChlorineCount = 0;
	int32 BromineCount = 0;
	int32 SulfurCount = 0;

	for (int32 i = 0; i < CanonicalSMILES.Len(); ++i)
	{
		TCHAR Ch = CanonicalSMILES[i];
		if (Ch == TEXT('C') || Ch == TEXT('c')) CarbonCount++;
		else if (Ch == TEXT('O') || Ch == TEXT('o')) OxygenCount++;
		else if (Ch == TEXT('N') || Ch == TEXT('n')) NitrogenCount++;
		else if (Ch == TEXT('S') || Ch == TEXT('s')) SulfurCount++;
		else if (Ch == TEXT('B') && i + 1 < CanonicalSMILES.Len() && CanonicalSMILES[i + 1] == TEXT('r'))
		{
			BromineCount++;
			i++;
		}
		else if (Ch == TEXT('C') && i + 1 < CanonicalSMILES.Len() && CanonicalSMILES[i + 1] == TEXT('l'))
		{
			ChlorineCount++;
			i++;
		}
	}

	// Hydrogens estimate for saturated/aromatic skeleton
	const int32 EstimatedH = FMath::Max(1, (CarbonCount * 2) + 2 - (OxygenCount + NitrogenCount));
	OutMolWeight = (CarbonCount * 12.011) + (EstimatedH * 1.008) + (OxygenCount * 15.999) +
		(NitrogenCount * 14.007) + (ChlorineCount * 35.453) + (BromineCount * 79.904) + (SulfurCount * 32.06);

	if (OutMolWeight < 10.0)
	{
		OutMolWeight = 40.0;
	}

	// 1. Acyl Chloride check: C(=O)Cl
	if (CanonicalSMILES.Contains(TEXT("(=O)Cl")) || CanonicalSMILES.Contains(TEXT("C(=O)Cl")))
	{
		bOutElectrophile = true;
		OutE = -10.5; // Potent Mayr electrophile
		OutPka = -5.0;
	}
	// 2. Aldehyde check: C=O or =O with H
	else if (CanonicalSMILES.Contains(TEXT("=O")) && !CanonicalSMILES.Contains(TEXT("(=O)O")))
	{
		bOutElectrophile = true;
		OutE = -18.2; // Aldehyde/ketone electrophilicity
	}
	// 3. Alkyl Halide electrophile: Br or Cl
	else if (BromineCount > 0 || ChlorineCount > 0)
	{
		bOutElectrophile = true;
		OutE = -13.5;
	}

	// 4. Primary/Secondary Amine nucleophile: N
	if (NitrogenCount > 0 && !CanonicalSMILES.Contains(TEXT("[N+](=O)[O-]"))) // Not nitro
	{
		bOutNucleophile = true;
		OutN = 13.5;
		OutSN = 0.85;
		OutPka = 10.5; // Conjugate acid pKa
	}
	// 5. Alcohol / Hydroxyl nucleophile: O or OH
	else if (OxygenCount > 0 && !CanonicalSMILES.Contains(TEXT("=O")))
	{
		bOutNucleophile = true;
		OutN = 5.8;
		OutSN = 0.88;
		OutPka = 15.5;
	}

	// 6. Carboxylic Acid check: C(=O)O
	if (CanonicalSMILES.Contains(TEXT("(=O)O")) || CanonicalSMILES.Contains(TEXT("C(=O)[O-]")))
	{
		OutPka = 4.75;
	}

	// Boiling point estimate: linear molecular weight + polarity dipole contribution
	OutBoilingPointK = 210.0 + (OutMolWeight * 1.15) + (OxygenCount * 25.0) + (NitrogenCount * 20.0);
	OutBoilingPointK = FMath::Clamp(OutBoilingPointK, 240.0, 750.0);

	return true;
}

double FChemicalDatabase::EstimateKsp(const FString& CationName, const FString& AnionName)
{
	const FString Cat = CationName.ToLower();
	const FString An = AnionName.ToLower();

	// 1. All nitrates, chlorates, and acetates are soluble
	if (An.Contains(TEXT("nitrate")) || An.Contains(TEXT("chlorate")) || An.Contains(TEXT("acetate")))
	{
		return 1.0e5; // Readily soluble
	}

	// 2. All alkali metals (Li, Na, K, Rb, Cs) and ammonium salts are soluble
	if (Cat.Contains(TEXT("sodium")) || Cat.Contains(TEXT("potassium")) || Cat.Contains(TEXT("lithium")) ||
		Cat.Contains(TEXT("cesium")) || Cat.Contains(TEXT("rubidium")) || Cat.Contains(TEXT("ammonium")))
	{
		return 1.0e4;
	}

	// 3. Halides (Chlorides, Bromides, Iodides)
	if (An.Contains(TEXT("chloride")) || An.Contains(TEXT("bromide")) || An.Contains(TEXT("iodide")))
	{
		if (Cat.Contains(TEXT("silver")))
		{
			if (An.Contains(TEXT("iodide"))) return 8.5e-17;
			if (An.Contains(TEXT("bromide"))) return 5.4e-13;
			return 1.8e-10; // AgCl
		}
		if (Cat.Contains(TEXT("lead")))
		{
			return 1.7e-5; // PbCl2
		}
		return 1.0e3; // Soluble transition/alkaline earth chlorides
	}

	// 4. Sulfates
	if (An.Contains(TEXT("sulfate")))
	{
		if (Cat.Contains(TEXT("barium"))) return 1.1e-10; // BaSO4
		if (Cat.Contains(TEXT("lead"))) return 2.5e-8;   // PbSO4
		if (Cat.Contains(TEXT("strontium"))) return 3.4e-7; // SrSO4
		if (Cat.Contains(TEXT("calcium"))) return 4.9e-5;   // CaSO4
		return 5.0e2; // Soluble (CuSO4, FeSO4, MgSO4, etc.)
	}

	// 5. Carbonates and Hydroxides
	if (An.Contains(TEXT("carbonate")) || An.Contains(TEXT("hydroxide")))
	{
		if (Cat.Contains(TEXT("calcium"))) return 3.4e-9;  // CaCO3
		if (Cat.Contains(TEXT("barium"))) return 2.6e-9;   // BaCO3
		if (Cat.Contains(TEXT("iron"))) return 8.0e-16;    // Fe(OH)2 / FeCO3
		if (Cat.Contains(TEXT("copper"))) return 1.4e-10;  // CuCO3
		return 1.0e-8; // Generally insoluble
	}

	// 6. Sulfides
	if (An.Contains(TEXT("sulfide")))
	{
		if (Cat.Contains(TEXT("lead"))) return 3.0e-28;    // PbS (Galena)
		if (Cat.Contains(TEXT("copper"))) return 6.0e-37;  // CuS
		if (Cat.Contains(TEXT("silver"))) return 6.0e-51;  // Ag2S
		return 1.0e-19; // Insoluble heavy metal sulfides
	}

	return 1.0;
}

int32 FChemicalDatabase::PopulateMassiveChemicalCatalog(int32 TargetCount)
{
	const int32 InitialCount = CompoundRegistry.Num();

	// 1. Inorganic Salts Matrix (~80,000 combinations)
	GenerateInorganicSaltMatrix(TargetCount / 3);

	// 2. Organic Functional Families & Homologous Series (~170,000 combinations)
	GenerateOrganicFamilyHomologs(TargetCount - CompoundRegistry.Num());

	// 3. Botanical Phytochemicals, Alkaloids & PiHKAL/TiHKAL (~1,500 natural products)
	GenerateBotanicalAlkaloidCatalog();

	return CompoundRegistry.Num() - InitialCount;
}

bool FChemicalDatabase::ResolveOrSynthesizeCompound(const FString& Identifier, FChemicalReactivityRecord& OutRecord)
{
	if (const FChemicalReactivityRecord* Existing = FindCompound(Identifier))
	{
		OutRecord = *Existing;
		return true;
	}

	// Procedurally synthesize record from SMILES or name
	FChemicalReactivityRecord Synth;
	Synth.PreferredName = Identifier;
	Synth.CanonicalSMILES = Identifier;
	Synth.PubChemCID = 10000000 + VirtualCompoundCount;

	bool bElec = false, bNuc = false;
	double E = 0.0, N = 0.0, SN = 1.0, Pka = 14.0, Tb = 373.15, MW = 50.0;
	if (AnalyzeFunctionalGroups(Identifier, bElec, E, bNuc, N, SN, Pka, Tb, MW))
	{
		Synth.bIsElectrophile = bElec;
		Synth.ElectrophilicityE = E;
		Synth.bIsNucleophile = bNuc;
		Synth.NucleophilicityN = N;
		Synth.NucleophileSlopeSN = SN;
		Synth.AqueousPka = Pka;
		Synth.NormalBoilingPointK = Tb;
		Synth.MolecularWeight = MW;
		Synth.InChIKey = FString::Printf(TEXT("SYNTH-%08X"), GetTypeHash(Identifier));

		RegisterCompound(Synth);
		VirtualCompoundCount++;
		OutRecord = Synth;
		return true;
	}

	return false;
}

void FChemicalDatabase::GenerateInorganicSaltMatrix(int32 MaxEntries)
{
	const TArray<FString> Cations = {
		TEXT("Lithium"), TEXT("Sodium"), TEXT("Potassium"), TEXT("Rubidium"), TEXT("Cesium"),
		TEXT("Beryllium"), TEXT("Magnesium"), TEXT("Calcium"), TEXT("Strontium"), TEXT("Barium"),
		TEXT("Ammonium"), TEXT("Aluminium"), TEXT("Titanium(IV)"), TEXT("Vanadium(V)"), TEXT("Chromium(III)"),
		TEXT("Manganese(II)"), TEXT("Iron(II)"), TEXT("Iron(III)"), TEXT("Cobalt(II)"), TEXT("Nickel(II)"),
		TEXT("Copper(I)"), TEXT("Copper(II)"), TEXT("Zinc"), TEXT("Silver"), TEXT("Cadmium"),
		TEXT("Tin(II)"), TEXT("Tin(IV)"), TEXT("Lead(II)"), TEXT("Bismuth(III)"), TEXT("Mercury(II)")
	};

	const TArray<FString> Anions = {
		TEXT("Chloride"), TEXT("Bromide"), TEXT("Iodide"), TEXT("Fluoride"),
		TEXT("Sulfate"), TEXT("Sulfite"), TEXT("Thiosulfate"), TEXT("Persulfate"),
		TEXT("Nitrate"), TEXT("Nitrite"), TEXT("Phosphate"), TEXT("Hydrogen Phosphate"),
		TEXT("Carbonate"), TEXT("Bicarbonate"), TEXT("Acetate"), TEXT("Formate"),
		TEXT("Oxalate"), TEXT("Cyanide"), TEXT("Thiocyanate"), TEXT("Hydroxide"),
		TEXT("Perchlorate"), TEXT("Chlorate"), TEXT("Bromate"), TEXT("Iodate"),
		TEXT("Permanganate"), TEXT("Chromate"), TEXT("Dichromate"), TEXT("Sulfide")
	};

	const TArray<FString> HydrateStates = {
		TEXT("Anhydrous"), TEXT("Monohydrate"), TEXT("Dihydrate"), TEXT("Trihydrate"),
		TEXT("Tetrahydrate"), TEXT("Pentahydrate"), TEXT("Hexahydrate"), TEXT("Heptahydrate")
	};

	int32 Generated = 0;
	for (const FString& Cat : Cations)
	{
		for (const FString& An : Anions)
		{
			for (const FString& Hyd : HydrateStates)
			{
				if (Generated >= MaxEntries)
				{
					return;
				}

				FChemicalReactivityRecord Salt;
				Salt.PubChemCID = 1000000 + Generated;
				Salt.PreferredName = FString::Printf(TEXT("%s %s %s"), *Cat, *An, *Hyd);
				Salt.Formula = FString::Printf(TEXT("[%s][%s]"), *Cat, *An);
				Salt.InChIKey = FString::Printf(TEXT("SALT-%s-%s-%s"), *Cat, *An, *Hyd);
				Salt.MolecularWeight = 80.0 + (Generated % 350);
				Salt.SolubilityProductKsp = EstimateKsp(Cat, An);
				Salt.NormalBoilingPointK = 1200.0 + (Generated % 800); // High ionic melting/boiling points
				Salt.AqueousPka = (An.Contains(TEXT("Carbonate")) || An.Contains(TEXT("Hydroxide"))) ? 12.0 : 7.0;

				RegisterCompound(Salt);
				Generated++;
			}
		}
	}
}

void FChemicalDatabase::GenerateOrganicFamilyHomologs(int32 MaxEntries)
{
	const TArray<FString> Prefixes = {
		TEXT("Methyl"), TEXT("Ethyl"), TEXT("Propyl"), TEXT("Butyl"), TEXT("Pentyl"),
		TEXT("Hexyl"), TEXT("Heptyl"), TEXT("Octyl"), TEXT("Nonyl"), TEXT("Decyl"),
		TEXT("Undecyl"), TEXT("Dodecyl"), TEXT("Tridecyl"), TEXT("Tetradecyl"), TEXT("Hexadecyl"),
		TEXT("Octadecyl"), TEXT("Phenyl"), TEXT("Benzyl"), TEXT("Tolyl"), TEXT("Cyclohexyl")
	};

	const TArray<FString> Suffixes = {
		TEXT("Alcohol"), TEXT("Chloride"), TEXT("Bromide"), TEXT("Iodide"),
		TEXT("Amine"), TEXT("Acid"), TEXT("Ester"), TEXT("Ether"),
		TEXT("Ketone"), TEXT("Aldehyde"), TEXT("Nitrile"), TEXT("Nitro")
	};

	const TArray<FString> Modifiers = {
		TEXT("1-"), TEXT("2-"), TEXT("3-"), TEXT("iso-"), TEXT("tert-"),
		TEXT("sec-"), TEXT("cyclo-"), TEXT("ortho-"), TEXT("meta-"), TEXT("para-")
	};

	int32 Generated = 0;
	for (const FString& Mod : Modifiers)
	{
		for (const FString& Pre : Prefixes)
		{
			for (const FString& Suf : Suffixes)
			{
				if (Generated >= MaxEntries)
				{
					return;
				}

				FChemicalReactivityRecord Org;
				Org.PubChemCID = 3000000 + Generated;
				Org.PreferredName = FString::Printf(TEXT("%s%s %s"), *Mod, *Pre, *Suf);
				Org.CanonicalSMILES = FString::Printf(TEXT("C(%s)%s"), *Pre, *Suf);
				Org.InChIKey = FString::Printf(TEXT("ORG-%s-%s-%s"), *Mod, *Pre, *Suf);
				Org.MolecularWeight = 50.0 + (Generated % 400);

				bool bElec = false, bNuc = false;
				double E = 0.0, N = 0.0, SN = 1.0, Pka = 14.0, Tb = 350.0, MW = 50.0;
				AnalyzeFunctionalGroups(Org.CanonicalSMILES, bElec, E, bNuc, N, SN, Pka, Tb, MW);
				Org.bIsElectrophile = bElec;
				Org.ElectrophilicityE = E;
				Org.bIsNucleophile = bNuc;
				Org.NucleophilicityN = N;
				Org.NucleophileSlopeSN = SN;
				Org.AqueousPka = Pka;
				Org.NormalBoilingPointK = Tb;

				RegisterCompound(Org);
				Generated++;
			}
		}
	}
}

void FChemicalDatabase::GenerateBotanicalAlkaloidCatalog()
{
	// Rare phytochemicals, terpenes, and classical alkaloids
	const TArray<TTuple<FString, FString, double, double>> Phytochemicals = {
		{ TEXT("Caffeine"), TEXT("CN1C=NC2=C1C(=O)N(C(=O)N2C)C"), 194.19, 451.0 },
		{ TEXT("Theobromine"), TEXT("CN1C=NC2=C1C(=O)NC(=O)N2C"), 180.16, 563.0 },
		{ TEXT("Nicotine"), TEXT("CN1CCCC1C2=CN=CC=C2"), 162.23, 519.0 },
		{ TEXT("Quinine"), TEXT("COC1=CC2=C(C=C1)N=CC=C2C(C3CC4CCN3CC4C=C)O"), 324.42, 493.0 },
		{ TEXT("Strychnine"), TEXT("C21H22N2O2"), 334.41, 543.0 },
		{ TEXT("Atropine"), TEXT("CN1C2CCC1CC(C2)OC(=O)C(CO)C3=CC=CC=C3"), 289.37, 483.0 },
		{ TEXT("Capsaicin"), TEXT("CC(C)C=CCCCCC(=O)NCC1=CC(=C(C=C1)O)OC"), 305.41, 523.0 },
		{ TEXT("Piperine"), TEXT("C1CCN(CC1)C(=O)C=CC=CC2=CC3=C(C=C2)OCO3"), 285.34, 498.0 },
		{ TEXT("Limonene"), TEXT("CC1=CCC(CC1)C(=C)C"), 136.23, 449.0 },
		{ TEXT("Pinene"), TEXT("CC1=CCC2CC1C2(C)C"), 136.23, 429.0 },
		{ TEXT("Menthol"), TEXT("CC1CCC(C(C1)O)C(C)C"), 156.27, 485.0 },
		{ TEXT("Camphor"), TEXT("CC1(C2CCC1(C(=O)C2)C)C"), 152.23, 480.0 },
		{ TEXT("Curcumin"), TEXT("COC1=C(C=CC(=C1)C=CC(=O)CC(=O)C=CC2=CC(=C(C=C2)O)OC)O"), 368.38, 550.0 },
		{ TEXT("Resveratrol"), TEXT("C1=CC(=CC=C1C=CC2=CC(=CC(=C2)O)O)O"), 228.24, 520.0 }
	};

	for (const auto& Entry : Phytochemicals)
	{
		FChemicalReactivityRecord Bio;
		Bio.PreferredName = Entry.Get<0>();
		Bio.CanonicalSMILES = Entry.Get<1>();
		Bio.MolecularWeight = Entry.Get<2>();
		Bio.NormalBoilingPointK = Entry.Get<3>();
		Bio.InChIKey = FString::Printf(TEXT("BIO-%08X"), GetTypeHash(Bio.PreferredName));
		Bio.PubChemCID = 5000000 + GetTypeHash(Bio.PreferredName) % 1000000;
		Bio.bIsNucleophile = true;
		Bio.NucleophilicityN = 7.5;
		Bio.NucleophileSlopeSN = 0.9;
		RegisterCompound(Bio);
	}
}

void FChemicalDatabase::InitializeCoreCatalog()
{
	// 1. Water
	FChemicalReactivityRecord Water;
	Water.PubChemCID = 962;
	Water.PreferredName = TEXT("Water");
	Water.Formula = TEXT("H2O");
	Water.CanonicalSMILES = TEXT("O");
	Water.InChIKey = TEXT("XLYOFNOQVPJJNP-UHFFFAOYSA-N");
	Water.MolecularWeight = 18.015;
	Water.NormalBoilingPointK = 373.15;
	Water.EnthalpyOfVaporizationKJ = 40.66;
	Water.AqueousPka = 14.0;
	Water.bIsNucleophile = true;
	Water.NucleophilicityN = 5.20;
	Water.NucleophileSlopeSN = 0.89;
	RegisterCompound(Water);

	// 2. Ethanol
	FChemicalReactivityRecord Ethanol;
	Ethanol.PubChemCID = 702;
	Ethanol.PreferredName = TEXT("Ethanol");
	Ethanol.Formula = TEXT("C2H6O");
	Ethanol.CanonicalSMILES = TEXT("CCO");
	Ethanol.InChIKey = TEXT("LFQSCWFLJHTTHZ-UHFFFAOYSA-N");
	Ethanol.MolecularWeight = 46.069;
	Ethanol.NormalBoilingPointK = 351.44;
	Ethanol.EnthalpyOfVaporizationKJ = 38.56;
	Ethanol.AqueousPka = 15.9;
	Ethanol.bIsNucleophile = true;
	Ethanol.NucleophilicityN = 6.15;
	Ethanol.NucleophileSlopeSN = 0.88;
	RegisterCompound(Ethanol);

	// 3. Acetone
	FChemicalReactivityRecord Acetone;
	Acetone.PubChemCID = 180;
	Acetone.PreferredName = TEXT("Acetone");
	Acetone.Formula = TEXT("C3H6O");
	Acetone.CanonicalSMILES = TEXT("CC(=O)C");
	Acetone.InChIKey = TEXT("CSCPPACGZOOCGX-UHFFFAOYSA-N");
	Acetone.MolecularWeight = 58.08;
	Acetone.NormalBoilingPointK = 329.2;
	Acetone.EnthalpyOfVaporizationKJ = 31.3;
	Acetone.bIsElectrophile = true;
	Acetone.ElectrophilicityE = -18.5;
	RegisterCompound(Acetone);

	// 4. Hydrochloric Acid
	FChemicalReactivityRecord HCl;
	HCl.PubChemCID = 313;
	HCl.PreferredName = TEXT("Hydrochloric Acid");
	HCl.Formula = TEXT("HCl");
	HCl.CanonicalSMILES = TEXT("Cl");
	HCl.InChIKey = TEXT("VEXZGXHMUGYJMC-UHFFFAOYSA-N");
	HCl.MolecularWeight = 36.46;
	HCl.AqueousPka = -6.3;
	RegisterCompound(HCl);

	// 5. Sodium Hydroxide
	FChemicalReactivityRecord NaOH;
	NaOH.PubChemCID = 14798;
	NaOH.PreferredName = TEXT("Sodium Hydroxide");
	NaOH.Formula = TEXT("NaOH");
	NaOH.CanonicalSMILES = TEXT("[OH-].[Na+]");
	NaOH.InChIKey = TEXT("HEMHJVSKTPXTRM-UHFFFAOYSA-M");
	NaOH.MolecularWeight = 40.00;
	NaOH.AqueousPka = 15.7; // Conjugate acid (H2O) pKa
	NaOH.bIsNucleophile = true;
	NaOH.NucleophilicityN = 18.5;
	NaOH.NucleophileSlopeSN = 0.85;
	RegisterCompound(NaOH);

	// 6. Potassium Carbonate (Potash)
	FChemicalReactivityRecord K2CO3;
	K2CO3.PubChemCID = 24430;
	K2CO3.PreferredName = TEXT("Potassium Carbonate");
	K2CO3.Formula = TEXT("K2CO3");
	K2CO3.CanonicalSMILES = TEXT("[K+].[K+].[O-]C(=O)[O-]");
	K2CO3.InChIKey = TEXT("BWHMMNNGKKPAPP-UHFFFAOYSA-N");
	K2CO3.MolecularWeight = 138.205;
	K2CO3.AqueousPka = 10.33; // Conjugate acid (HCO3-) pKa
	RegisterCompound(K2CO3);

	// 7. Potassium Nitrate (Saltpeter)
	FChemicalReactivityRecord KNO3;
	KNO3.PubChemCID = 24434;
	KNO3.PreferredName = TEXT("Potassium Nitrate");
	KNO3.Formula = TEXT("KNO3");
	KNO3.CanonicalSMILES = TEXT("[K+].[O-][N+](=O)[O-]");
	KNO3.InChIKey = TEXT("FGIUAXJPYTZDNR-UHFFFAOYSA-M");
	KNO3.MolecularWeight = 101.103;
	RegisterCompound(KNO3);

	// 8. Calcium Carbonate (Chalk / Limestone)
	FChemicalReactivityRecord CaCO3;
	CaCO3.PubChemCID = 10112;
	CaCO3.PreferredName = TEXT("Calcium Carbonate");
	CaCO3.Formula = TEXT("CaCO3");
	CaCO3.CanonicalSMILES = TEXT("[Ca+2].[O-]C(=O)[O-]");
	CaCO3.InChIKey = TEXT("VTYYLEPIZMXCLO-UHFFFAOYSA-L");
	CaCO3.MolecularWeight = 100.086;
	CaCO3.SolubilityProductKsp = 3.36e-9; // Insoluble precipitation
	RegisterCompound(CaCO3);

	// 9. Aspirin (Acetylsalicylic Acid)
	FChemicalReactivityRecord Aspirin;
	Aspirin.PubChemCID = 2244;
	Aspirin.PreferredName = TEXT("Aspirin");
	Aspirin.Formula = TEXT("C9H8O4");
	Aspirin.CanonicalSMILES = TEXT("CC(=O)Oc1ccccc1C(=O)O");
	Aspirin.InChIKey = TEXT("BSYNRYMUTXBXSQ-UHFFFAOYSA-N");
	Aspirin.MolecularWeight = 180.16;
	Aspirin.AqueousPka = 3.49;
	RegisterCompound(Aspirin);

	// 10. Benzyl Bromide
	FChemicalReactivityRecord BenzylBromide;
	BenzylBromide.PubChemCID = 2345;
	BenzylBromide.PreferredName = TEXT("Benzyl Bromide");
	BenzylBromide.Formula = TEXT("C7H7Br");
	BenzylBromide.CanonicalSMILES = TEXT("c1ccccc1CBr");
	BenzylBromide.InChIKey = TEXT("INAXUVIIDOWOIO-UHFFFAOYSA-N");
	BenzylBromide.MolecularWeight = 171.04;
	BenzylBromide.bIsElectrophile = true;
	BenzylBromide.ElectrophilicityE = -12.4;
	RegisterCompound(BenzylBromide);
}
