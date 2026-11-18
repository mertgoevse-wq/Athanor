// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Seed test: proves the Automation Spec harness is wired up and discoverable.
// Delete once real Reaction Engine tests exist.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftSmokeHarnessTest, "Labcraft.Smoke.HarnessIsWired",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftSmokeHarnessTest::RunTest(const FString& Parameters)
{
	// Arrange
	const FString ModuleName = TEXT("Labcraft");

	// Act
	const bool bHasName = !ModuleName.IsEmpty();

	// Assert
	TestTrue(TEXT("module name is non-empty"), bHasName);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
