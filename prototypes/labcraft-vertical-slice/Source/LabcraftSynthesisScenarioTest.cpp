// VERTICAL SLICE - NOT FOR PRODUCTION
// Validation Question: Does a player, starting from nothing, experience the scientific authenticity and discovery of real organic synthesis within 4 minutes, without developer guidance — and can we execute this complete loop at representative Unreal Engine quality?
// Date: 2026-11-18

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "LabcraftSynthesisScenario.h"
#include "LabcraftVerticalSliceGameMode.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftVerticalSliceScenarioTest, "Labcraft.Prototypes.VerticalSlice.FullLoopValidation", EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftVerticalSliceScenarioTest::RunTest(const FString& Parameters)
{
    // 1. Instantiation and Initial State Verification
    ULabcraftSynthesisScenario* Scenario = NewObject<ULabcraftSynthesisScenario>();
    TestNotNull(TEXT("Synthesis scenario instantiated"), Scenario);
    if (!Scenario)
    {
        return false;
    }

    TestEqual(TEXT("Initial stage must be AssemblingGlassware"), Scenario->GetCurrentStage(), EVSSynthesisStage::AssemblingGlassware);
    TestFalse(TEXT("Condenser initially unattached"), Scenario->IsCondenserAttached());

    // 2. ASTM Joint Snapping (IP-01 / ADR-0002)
    const bool bInvalidJoint = Scenario->AttemptJointSnap(TEXT("InvalidJoint"), TEXT("Joint_24_40_FlaskTop"));
    TestFalse(TEXT("Mismatched joint attachment rejected"), bInvalidJoint);

    const bool bValidJoint = Scenario->AttemptJointSnap(TEXT("Joint_24_40_CondenserBottom"), TEXT("Joint_24_40_FlaskTop"));
    TestTrue(TEXT("Matching ASTM 24/40 joint snaps"), bValidJoint);
    TestTrue(TEXT("Condenser is now attached"), Scenario->IsCondenserAttached());
    TestEqual(TEXT("Stage advances to DispensingReagents"), Scenario->GetCurrentStage(), EVSSynthesisStage::DispensingReagents);

    // 3. Reagent Transfer (IP-04 / ADR-0003)
    double Transferred = 0.0;
    Scenario->TransferReagent(TEXT("SalicylicAcid"), 0.10, Transferred);
    TestEqual(TEXT("Transferred 0.10 mol Salicylic Acid"), Transferred, 0.10);

    Scenario->TransferReagent(TEXT("Methanol"), 0.50, Transferred);
    Scenario->TransferReagent(TEXT("H2SO4"), 0.01, Transferred);
    TestEqual(TEXT("Stage advances to RegulatingThermal after stoichiometric loading"), Scenario->GetCurrentStage(), EVSSynthesisStage::RegulatingThermal);

    // 4. Heating & 100 Hz Numerical Kinetics (IP-03 / ADR-0001)
    Scenario->SetHeatingMantlePower(0.65f); // ~85°C
    TestEqual(TEXT("Stage advances to RunningKinetics upon heating"), Scenario->GetCurrentStage(), EVSSynthesisStage::RunningKinetics);

    // Run 100 Hz substepping ticks (accelerated time simulation)
    const float SimulationStep = 0.1f;
    for (int32 Step = 0; Step < 400; ++Step)
    {
        Scenario->TickSynthesis(SimulationStep);
    }

    TestTrue(TEXT("Core temperature elevated > 60°C"), Scenario->GetCoreTemperatureCelsius() > 60.0f);
    TestTrue(TEXT("Vapor pressure controlled under safe limit (< 1.5 atm)"), Scenario->GetVaporPressureAtm() < 1.5f);
    TestTrue(TEXT("Conversion exceeds 95%"), Scenario->GetConversionPercentage() >= 95.0f);
    TestEqual(TEXT("Stage advances to AnalyzingSpectrum upon high conversion"), Scenario->GetCurrentStage(), EVSSynthesisStage::AnalyzingSpectrum);

    // 5. 1H-NMR Spectrum Verification & Completion (IP-05)
    TArray<FVSSpectralPeak> Spectrum = Scenario->GenerateH1NMRSpectrum();
    TestTrue(TEXT("Spectrum generated with peaks"), Spectrum.Num() >= 3);

    bool bFoundMethylEsterPeak = false;
    for (const FVSSpectralPeak& Peak : Spectrum)
    {
        if (FMath::Abs(Peak.ChemicalShiftPpm - 3.92f) < 0.1f)
        {
            bFoundMethylEsterPeak = true;
            TestTrue(TEXT("Methyl peak has integral near 3H"), Peak.IntegralArea > 2.7f);
            break;
        }
    }
    TestTrue(TEXT("Methyl ester peak at 3.92 ppm present"), bFoundMethylEsterPeak);

    float MeasuredPurity = 0.0f;
    const bool bPurityVerified = Scenario->VerifySpectralPurity(3.92f, 0.15f, MeasuredPurity);
    TestTrue(TEXT("Purity verified successfully"), bPurityVerified);
    TestTrue(TEXT("Measured purity >= 95%"), MeasuredPurity >= 95.0f);
    TestEqual(TEXT("Synthesis scenario completed"), Scenario->GetCurrentStage(), EVSSynthesisStage::Completed);

    return true;
}
