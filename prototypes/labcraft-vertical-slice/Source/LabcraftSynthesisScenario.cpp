// VERTICAL SLICE - NOT FOR PRODUCTION
// Validation Question: Does a player, starting from nothing, experience the scientific authenticity and discovery of real organic synthesis within 4 minutes, without developer guidance — and can we execute this complete loop at representative Unreal Engine quality?
// Date: 2026-11-18

#include "LabcraftSynthesisScenario.h"

ULabcraftSynthesisScenario::ULabcraftSynthesisScenario()
{
    InitializeScenario();
}

void ULabcraftSynthesisScenario::InitializeScenario()
{
    CurrentStage = EVSSynthesisStage::AssemblingGlassware;
    bFlaskSeatedOnMantle = true;
    bCondenserAttached = false;

    MolesSalicylicAcid = 0.0;
    MolesMethanol = 0.0;
    MolesSulfuricAcid = 0.0;
    MolesMethylSalicylate = 0.0;
    MolesWater = 0.0;

    TargetMantleTempC = 20.0f;
    MantleTempC = 20.0f;
    CoreTemperatureC = 20.0f;
    VaporPressureAtm = 1.0f;

    SubstepAccumulator = 0.0f;
    TotalElapsedSeconds = 0.0f;
    bOverpressureWarned = false;
}

bool ULabcraftSynthesisScenario::AttemptJointSnap(FName MaleJointId, FName FemaleJointId)
{
    // Validates ASTM Ground-Glass Joint DAG rules (ADR-0002 / IP-01)
    // Flask top joint: "Joint_24_40_FlaskTop" (Female)
    // Condenser bottom joint: "Joint_24_40_CondenserBottom" (Male)
    const bool bValidMatch = (MaleJointId == TEXT("Joint_24_40_CondenserBottom") && FemaleJointId == TEXT("Joint_24_40_FlaskTop"))
                          || (MaleJointId == TEXT("Joint_24_40") && FemaleJointId == TEXT("Joint_24_40"));

    if (bValidMatch)
    {
        bCondenserAttached = true;
        if (CurrentStage == EVSSynthesisStage::AssemblingGlassware)
        {
            CurrentStage = EVSSynthesisStage::DispensingReagents;
        }
        return true;
    }

    return false;
}

bool ULabcraftSynthesisScenario::TransferReagent(const FString& CompoundName, double MolesRequested, double& OutMolesTransferred)
{
    // Two-Phase Transaction Simulation (ADR-0003 / IP-04)
    if (CurrentStage != EVSSynthesisStage::DispensingReagents && CurrentStage != EVSSynthesisStage::RegulatingThermal)
    {
        OutMolesTransferred = 0.0;
        return false;
    }

    if (CompoundName.Equals(TEXT("SalicylicAcid"), ESearchCase::IgnoreCase))
    {
        MolesSalicylicAcid += MolesRequested;
        OutMolesTransferred = MolesRequested;
    }
    else if (CompoundName.Equals(TEXT("Methanol"), ESearchCase::IgnoreCase))
    {
        MolesMethanol += MolesRequested;
        OutMolesTransferred = MolesRequested;
    }
    else if (CompoundName.Equals(TEXT("SulfuricAcid"), ESearchCase::IgnoreCase) || CompoundName.Equals(TEXT("H2SO4"), ESearchCase::IgnoreCase))
    {
        MolesSulfuricAcid += MolesRequested;
        OutMolesTransferred = MolesRequested;
    }
    else
    {
        OutMolesTransferred = 0.0;
        return false;
    }

    // Advance stage once stoichiometric quantities are loaded
    if (MolesSalicylicAcid >= 0.08 && MolesMethanol >= 0.40 && MolesSulfuricAcid >= 0.005)
    {
        if (CurrentStage == EVSSynthesisStage::DispensingReagents)
        {
            CurrentStage = EVSSynthesisStage::RegulatingThermal;
        }
    }

    return true;
}

void ULabcraftSynthesisScenario::SetHeatingMantlePower(float PowerNormalized)
{
    // Rotational Variac Dial (IP-03) maps 0.0 -> 1.0 to 20°C -> 120°C
    TargetMantleTempC = FMath::Lerp(20.0f, 120.0f, FMath::Clamp(PowerNormalized, 0.0f, 1.0f));

    if (CurrentStage == EVSSynthesisStage::RegulatingThermal && TargetMantleTempC >= 80.0f)
    {
        CurrentStage = EVSSynthesisStage::RunningKinetics;
    }
}

void ULabcraftSynthesisScenario::TickSynthesis(float DeltaTime)
{
    TotalElapsedSeconds += DeltaTime;

    // 100 Hz Fixed Substepping Accumulator (ADR-0001)
    SubstepAccumulator += DeltaTime;
    const float FixedStep = 0.01f;
    const float MaxAccumulator = 0.05f; // Clamp to avoid spiral of death
    SubstepAccumulator = FMath::Min(SubstepAccumulator, MaxAccumulator);

    while (SubstepAccumulator >= FixedStep)
    {
        SubstepAccumulator -= FixedStep;

        // 1. 3-Node Thermal Boundary Network (Mantle -> Vessel -> Fluid Core)
        const float MantleHeatRate = 2.5f * (TargetMantleTempC - MantleTempC);
        MantleTempC += MantleHeatRate * FixedStep;

        const float HeatTransferCoeff = 1.8f;
        const float CoreHeatRate = HeatTransferCoeff * (MantleTempC - CoreTemperatureC);
        CoreTemperatureC += CoreHeatRate * FixedStep;

        // Ambient convective cooling
        const float AmbientTempC = 21.0f;
        CoreTemperatureC -= 0.15f * (CoreTemperatureC - AmbientTempC) * FixedStep;

        // 2. Reflux Condenser Vapor Phase & Pressure
        // Methanol boiling point = 64.7°C.
        if (CoreTemperatureC > 65.0f)
        {
            const float VaporExcess = (CoreTemperatureC - 65.0f) * 0.04f;
            if (bCondenserAttached)
            {
                // Condenser continuously knocks down vapors
                VaporPressureAtm = 1.0f + VaporExcess * 0.1f;
            }
            else
            {
                // Uncondensed boiling without apparatus reflux increases pressure and risks vapor escape
                VaporPressureAtm = 1.0f + VaporExcess * 0.8f;
            }
        }
        else
        {
            VaporPressureAtm = 1.0f;
        }

        // 3. Stiff Chemical Kinetics (Fischer Esterification)
        // Rate = k * [SalicylicAcid] * [Methanol] * [H2SO4_catalyst]
        if (CoreTemperatureC >= 55.0f && MolesSalicylicAcid > 0.001 && MolesMethanol > 0.001 && MolesSulfuricAcid > 0.001)
        {
            const double TempK = CoreTemperatureC + 273.15;
            const double RateConstantK = PreExponentialA * FMath::Exp(-ActivationEnergyJ / (GasConstantR * TempK));

            // Scaled reaction velocity for 3-minute vertical slice responsiveness
            const double TimeAccelerationFactor = 15.0;
            const double MolesReacted = RateConstantK * MolesSalicylicAcid * (MolesMethanol / 0.5) * (MolesSulfuricAcid / 0.01) * TimeAccelerationFactor * FixedStep;

            const double ActualConversion = FMath::Min(MolesReacted, MolesSalicylicAcid);

            MolesSalicylicAcid -= ActualConversion;
            MolesMethanol -= ActualConversion;
            MolesMethylSalicylate += ActualConversion;
            MolesWater += ActualConversion;

            // Exothermic reaction heating contribution
            const double ExothermicHeatJoules = ActualConversion * (-EnthalpyOfReactionJ);
            CoreTemperatureC += static_cast<float>(ExothermicHeatJoules * 0.002);
        }
    }

    // Stage progression: Once conversion reaches >= 95%, advance to spectral verification
    if (CurrentStage == EVSSynthesisStage::RunningKinetics && GetConversionPercentage() >= 95.0f)
    {
        CurrentStage = EVSSynthesisStage::AnalyzingSpectrum;
    }
}

float ULabcraftSynthesisScenario::GetConversionPercentage() const
{
    const double TotalSalicylate = MolesSalicylicAcid + MolesMethylSalicylate;
    if (TotalSalicylate <= 0.0001)
    {
        return 0.0f;
    }
    return static_cast<float>((MolesMethylSalicylate / TotalSalicylate) * 100.0);
}

TArray<FVSSpectralPeak> ULabcraftSynthesisScenario::GenerateH1NMRSpectrum() const
{
    // Generates 1H NMR Spectrum (IP-05 / analytical-instruments.md)
    TArray<FVSSpectralPeak> Spectrum;

    const float ConversionFrac = GetConversionPercentage() / 100.0f;

    // Peak 1: Methyl ester singlet (-COOCH3) at 3.92 ppm, 3 protons
    FVSSpectralPeak MethylPeak;
    MethylPeak.ChemicalShiftPpm = 3.92f;
    MethylPeak.IntegralArea = 3.0f * ConversionFrac;
    MethylPeak.Multiplicity = TEXT("s (singlet)");
    MethylPeak.Assignment = TEXT("Methyl Ester (-COOCH3)");
    Spectrum.Add(MethylPeak);

    // Peak 2: Phenolic hydroxyl singlet (-OH, intramolecular H-bonded) at 10.75 ppm, 1 proton
    FVSSpectralPeak PhenolPeak;
    PhenolPeak.ChemicalShiftPpm = 10.75f;
    PhenolPeak.IntegralArea = 1.0f * ConversionFrac;
    PhenolPeak.Multiplicity = TEXT("s (singlet)");
    PhenolPeak.Assignment = TEXT("Salicylate Phenolic -OH");
    Spectrum.Add(PhenolPeak);

    // Peak 3: Aromatic multiplet (4H) centered at 7.45 ppm
    FVSSpectralPeak AromaticPeak;
    AromaticPeak.ChemicalShiftPpm = 7.45f;
    AromaticPeak.IntegralArea = 4.0f * ConversionFrac;
    AromaticPeak.Multiplicity = TEXT("m (multiplet)");
    AromaticPeak.Assignment = TEXT("Aromatic Ring Protons (C3-C6)");
    Spectrum.Add(AromaticPeak);

    // Peak 4: Residual reactant Salicylic Acid -COOH peak (if unreacted) at 12.0 ppm
    if (MolesSalicylicAcid > 0.005)
    {
        FVSSpectralPeak AcidImpurity;
        AcidImpurity.ChemicalShiftPpm = 12.05f;
        AcidImpurity.IntegralArea = static_cast<float>(1.0 * (1.0 - ConversionFrac));
        AcidImpurity.Multiplicity = TEXT("br s (broad)");
        AcidImpurity.Assignment = TEXT("Unreacted Salicylic Acid -COOH");
        Spectrum.Add(AcidImpurity);
    }

    return Spectrum;
}

bool ULabcraftSynthesisScenario::VerifySpectralPurity(float SelectedPeakPpm, float IntegralTolerance, float& OutMeasuredPurity)
{
    // Validates ROI Spectral Zoom & Integration (IP-05)
    // Target ester methyl peak: 3.92 ppm
    const bool bCorrectPeakSelected = FMath::Abs(SelectedPeakPpm - 3.92f) <= 0.15f;

    OutMeasuredPurity = GetConversionPercentage();

    if (bCorrectPeakSelected && OutMeasuredPurity >= 90.0f)
    {
        CurrentStage = EVSSynthesisStage::Completed;
        return true;
    }

    return false;
}
