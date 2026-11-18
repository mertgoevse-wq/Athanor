// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LabcraftReactionEngine : ModuleRules
{
	public LabcraftReactionEngine(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"Projects",
			"RenderCore",
			"RHI",
			"Niagara"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
			"Labcraft"
		});

		CppStandard = CppStandardVersion.Cpp17;
		bUseUnity = true;

		// For SIMD/AVX optimizations
		if (Target.Architecture == UnrealTargetArchitecture.X64)
		{
			PublicDefinitions.Add("LAB_REACTIONENGINE_SIMD=1");
		}

		// Enable fast math for performance-critical chemistry calculations
		PublicDefinitions.Add("LAB_REACTIONENGINE_FAST_MATH=1");
	}
}