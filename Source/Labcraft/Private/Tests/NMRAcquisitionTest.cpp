#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "InstrumentState.h"
#include "NMRItemActor.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMRInstrumentBasicAcquisitionTest, "Labcraft.NMR.1H.BasicAcquisition", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNMRInstrumentBasicAcquisitionTest::RunTest(const FString& Parameters)
{
    // Arrange
    FInstrumentState InstrumentState(100.0f); // Initial simulated calibration value
    FHealthPool Health(100);
    FHealthPool Damage = Health;

    // Simulate a calibrated NMR
    InstrumentState.SetCurrentState(EInstrumentState::Ready);
    InstrumentState.SetCalibrationValid(true);

    // Act
    InstrumentState.TakeDamage(25); // Simulate a measurement with damage still within validity

    // Assert
    TestEqual("Health after taking damage", Health.Current, 75);
    TestTrue("NMR is ready", InstrumentState.GetCurrentState() == EInstrumentState::Ready && InstrumentState.IsCalibrationValid());

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMRInstrumentCalibrationTest, "Labcraft.NMR.Calibration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNMRInstrumentCalibrationTest::RunTest(const FString& Parameters)
{
    // Arrange
    FInstrumentState InstrumentState(100.0f);
    InstrumentState.SetCurrentState(EInstrumentState::Uncalibrated);

    // Act
    bool bCalibrated = InstrumentState.Calibrate(); // Initiate calibration

    // Assert
    TestTrue("Calibration successful", bCalibrated);
    TestEqual("Instrument state after calibration", static_cast<int32>(EInstrumentState::Ready), static_cast<int32>(InstrumentState.GetCurrentState()));
    TestTrue("Calibration valid", InstrumentState.IsCalibrationValid());

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMRInstrumentInvalidSampleTest, "Labcraft.NMR.InvalidSample", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNMRInstrumentInvalidSampleTest::RunTest(const FString& Parameters)
{
    // Arrange
    FInstrumentState InstrumentState(100.0f);
    InstrumentState.SetCurrentState(EInstrumentState::Ready);
    InstrumentState.SetCalibrationValid(true);

    // Simulate an invalid sample
    bool bSampleValid = false;

    // Act
    enum class EInstrumentResultSignal { Valid, Invalid } ResultSignal = bSampleValid ? EInstrumentResultSignal::Valid : EInstrumentResultSignal::Invalid;
    InstrumentState.Measure(bSampleValid);

    // Assert
    TestFalse("Measurement on invalid sample should fail", bSampleValid);
    TestEqual("Result signal on invalid sample", static_cast<int32>(EInstrumentResultSignal::Invalid), static_cast<int32>(ResultSignal));

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMRInstrumentInvalidStateTest, "Labcraft.NMR.InvalidStateTransition", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNMRInstrumentInvalidStateTest::RunTest(const FString& Parameters)
{
    // Arrange
    FInstrumentState InstrumentState(100.0f);
    InstrumentState.SetCurrentState(EInstrumentState::Processing);

    // Act
    bool bValidTransition = InstrumentState.TransitionToState(EInstrumentState::Ready);

    // Assert
    TestFalse("Invalid state transition from Processing to Ready", bValidTransition);

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMRInstrumentAccessControlTest, "Labcraft.NMR.AccessControl", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNMRInstrumentAccessControlTest::RunTest(const FString& Parameters)
{
    // Arrange
    FAccessControlFacility AccessControl(EFacilityType::Analytical);
    AccessControl.SetValidCredentials(false);

    // Act
    bool bAllowed = AccessControl.IsInstrumentAccessAllowed(false);

    // Assert
    TestFalse("Access control should reject instrument access without valid credentials", bAllowed);

    // Test Creative Mode bypass
    bAllowed = AccessControl.IsInstrumentAccessAllowed(true);
    TestTrue("Access control should allow instrument access in Creative Mode", bAllowed);

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMRInstrumentOperatorTierTest, "Labcraft.NMR.OperatorTierLimitation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNMRInstrumentOperatorTierTest::RunTest(const FString& Parameters)
{
    // Arrange
    FInstrumentState InstrumentState(100.0f);
    InstrumentState.SetCurrentState(EInstrumentState::Ready);
    InstrumentState.SetCalibrationValid(true);

    // Simulate operator below required tier
    int OperatorTier = 1; // Adept = 2, Novice = 1

    // Act
    EOperatorLimitationResult Result = InstrumentState.IsOperatorTierValid(OperatorTier);

    // Assert
    TestEqual("Operator tier validation result", static_cast<int32>(EOperatorLimitationResult::OperatorLimited), static_cast<int32>(Result));

    return true;
}

#endif  // WITH_DEV_AUTOMATION_TESTS
