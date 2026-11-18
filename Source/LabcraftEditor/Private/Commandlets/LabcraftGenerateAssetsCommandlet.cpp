// Copyright Epic Games, Inc. All Rights Reserved.

#include "Commandlets/LabcraftGenerateAssetsCommandlet.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"
#include "HAL/FileManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogLabcraftAssetGen, Log, All);

ULabcraftGenerateAssetsCommandlet::ULabcraftGenerateAssetsCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 ULabcraftGenerateAssetsCommandlet::Main(const FString& Params)
{
	UE_LOG(LogLabcraftAssetGen, Display, TEXT("=== Starting Labcraft Procedural Asset Generation Commandlet ==="));

	// Parse commandline arguments
	TArray<FString> Tokens;
	TArray<FString> Switches;
	TMap<FString, FString> ParamKeyValues;
	ParseCommandLine(*Params, Tokens, Switches, ParamKeyValues);

	FString BlenderPath;
	if (const FString* CustomBlender = ParamKeyValues.Find(TEXT("BlenderPath")))
	{
		BlenderPath = *CustomBlender;
	}
	else
	{
		BlenderPath = LocateBlenderExecutable();
	}

	FString OutputDir;
	if (const FString* CustomOut = ParamKeyValues.Find(TEXT("OutputDir")))
	{
		OutputDir = *CustomOut;
	}
	else
	{
		OutputDir = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Meshes/Glassware"));
	}

	const FString ScriptPath = FPaths::Combine(FPaths::ProjectDir(), TEXT("tools/blender/generate_glassware_assets.py"));

	UE_LOG(LogLabcraftAssetGen, Display, TEXT("Blender Executable: %s"), *BlenderPath);
	UE_LOG(LogLabcraftAssetGen, Display, TEXT("Generator Script:    %s"), *ScriptPath);
	UE_LOG(LogLabcraftAssetGen, Display, TEXT("Destination Folder:  %s"), *OutputDir);

	if (!IFileManager::Get().FileExists(*ScriptPath))
	{
		UE_LOG(LogLabcraftAssetGen, Error, TEXT("Blender generator script does not exist at path: %s"), *ScriptPath);
		return 1;
	}

	FString OutputLog;
	const bool bSuccess = ExecuteBlenderScript(BlenderPath, ScriptPath, OutputDir, OutputLog);

	if (!bSuccess)
	{
		UE_LOG(LogLabcraftAssetGen, Error, TEXT("Procedural asset generation failed! Log:\n%s"), *OutputLog);
		return 2;
	}

	UE_LOG(LogLabcraftAssetGen, Display, TEXT("Procedural asset generation finished successfully!\n%s"), *OutputLog);
	return 0;
}

FString ULabcraftGenerateAssetsCommandlet::LocateBlenderExecutable()
{
	// 1. Check environment variable
	FString EnvPath = FPlatformMisc::GetEnvironmentVariable(TEXT("BLENDER_PATH"));
	if (!EnvPath.IsEmpty() && IFileManager::Get().FileExists(*EnvPath))
	{
		return EnvPath;
	}

	// 2. Standard Windows installation paths
	const TArray<FString> KnownWindowsPaths = {
		TEXT("C:/Program Files/Blender Foundation/Blender 4.3/blender.exe"),
		TEXT("C:/Program Files/Blender Foundation/Blender 4.2/blender.exe"),
		TEXT("C:/Program Files/Blender Foundation/Blender 4.1/blender.exe"),
		TEXT("C:/Program Files/Blender Foundation/Blender 4.0/blender.exe"),
		TEXT("C:/Program Files/Blender Foundation/Blender 3.6/blender.exe"),
		TEXT("C:/Program Files/Blender Foundation/Blender/blender.exe")
	};

	for (const FString& Path : KnownWindowsPaths)
	{
		if (IFileManager::Get().FileExists(*Path))
		{
			return Path;
		}
	}

	// Fallback to bare executable assuming it is in PATH
	return TEXT("blender.exe");
}

bool ULabcraftGenerateAssetsCommandlet::ExecuteBlenderScript(
	const FString& BlenderPath,
	const FString& ScriptPath,
	const FString& OutputDir,
	FString& OutOutputLog)
{
	const FString CleanScriptPath = FPaths::ConvertRelativePathToFull(ScriptPath);
	const FString CleanOutputDir = FPaths::ConvertRelativePathToFull(OutputDir);

	// Ensure output directory exists
	IFileManager::Get().MakeDirectory(*CleanOutputDir, true);

	// blender --background --python <script> -- --output-dir <dir> --format fbx
	const FString Arguments = FString::Printf(
		TEXT("--background --python \"%s\" -- --output-dir \"%s\" --format fbx"),
		*CleanScriptPath,
		*CleanOutputDir
	);

	void* PipeRead = nullptr;
	void* PipeWrite = nullptr;
	FPlatformProcess::CreatePipe(PipeRead, PipeWrite);

	FProcHandle Proc = FPlatformProcess::CreateProc(
		*BlenderPath,
		*Arguments,
		true,   // bLaunchDetached
		false,  // bLaunchHidden
		false,  // bLaunchReallyHidden
		nullptr,// OutProcessID
		0,      // PriorityModifier
		nullptr,// OptionalWorkingDirectory
		PipeWrite,
		PipeRead
	);

	if (!Proc.IsValid())
	{
		FPlatformProcess::ClosePipe(PipeRead, PipeWrite);
		OutOutputLog = FString::Printf(TEXT("Failed to launch process: %s %s"), *BlenderPath, *Arguments);
		return false;
	}

	while (FPlatformProcess::IsProcRunning(Proc))
	{
		FString NewOutput = FPlatformProcess::ReadPipe(PipeRead);
		if (!NewOutput.IsEmpty())
		{
			OutOutputLog += NewOutput;
		}
		FPlatformProcess::Sleep(0.1f);
	}

	// Read remaining output
	FString FinalOutput = FPlatformProcess::ReadPipe(PipeRead);
	if (!FinalOutput.IsEmpty())
	{
		OutOutputLog += FinalOutput;
	}

	int32 ReturnCode = 0;
	const bool bGotCode = FPlatformProcess::GetProcReturnCode(Proc, &ReturnCode);
	FPlatformProcess::CloseProc(Proc);
	FPlatformProcess::ClosePipe(PipeRead, PipeWrite);

	return bGotCode && (ReturnCode == 0);
}
