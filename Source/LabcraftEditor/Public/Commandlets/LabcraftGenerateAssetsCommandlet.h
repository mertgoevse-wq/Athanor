// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "LabcraftGenerateAssetsCommandlet.generated.h"

/**
 * Headless Unreal Engine Commandlet for orchestrating procedural asset generation via Blender.
 * Invocation:
 *   UnrealEditor-Cmd.exe Labcraft.uproject -run=LabcraftGenerateAssets [-BlenderPath="..."] [-OutputDir="..."]
 */
UCLASS()
class LABCRAFTEDITOR_API ULabcraftGenerateAssetsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	ULabcraftGenerateAssetsCommandlet();

	virtual int32 Main(const FString& Params) override;

	/**
	 * Discovers Blender executable path across standard installation directories.
	 */
	static FString LocateBlenderExecutable();

	/**
	 * Executes Blender script in background mode and returns execution return code.
	 */
	static bool ExecuteBlenderScript(const FString& BlenderPath, const FString& ScriptPath, const FString& OutputDir, FString& OutOutputLog);
};
