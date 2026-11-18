// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Commandlets/LabcraftGenerateAssetsCommandlet.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Validates path discovery and command-line formulation for the procedural asset commandlet.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftAssetCommandletConfigTest, "Labcraft.Editor.AssetCommandlet.ConfigValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLabcraftAssetCommandletConfigTest::RunTest(const FString& Parameters)
{
	// 1. Validate generator script existence in tools directory
	const FString ScriptPath = FPaths::Combine(FPaths::ProjectDir(), TEXT("tools/blender/generate_glassware_assets.py"));
	TestTrue(TEXT("Procedural Blender glassware generation script exists in tools directory"), IFileManager::Get().FileExists(*ScriptPath));

	// 2. Validate executable locator does not return empty string
	const FString BlenderExe = ULabcraftGenerateAssetsCommandlet::LocateBlenderExecutable();
	TestFalse(TEXT("Blender executable path resolution must not be empty"), BlenderExe.IsEmpty());

	// 3. Verify target Content directory path formatting
	const FString TargetDir = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Meshes/Glassware"));
	TestTrue(TEXT("Project content directory target is well-formed"), TargetDir.Contains(TEXT("Content")));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
