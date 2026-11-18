// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LabcraftEditor : ModuleRules
{
	public LabcraftEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"UnrealEd",
			"ToolMenus",
			"EditorStyle",
			"PropertyEditor",
			"Slate",
			"SlateCore",
			"Labcraft"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore"
		});

		CppStandard = CppStandardVersion.Cpp17;
		bUseUnity = true;
	}
}