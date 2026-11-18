// Copyright Epic Games, Inc. All Rights Reserved.

#include "LabcraftReactionEngineModule.h"

#define LOCTEXT_NAMESPACE "FLabcraftReactionEngineModule"

void FLabcraftReactionEngineModule::StartupModule()
{
	// Reaction Engine module startup logic here
	// Register custom kinetics solvers, thermal models, etc.
}

void FLabcraftReactionEngineModule::ShutdownModule()
{
	// Reaction Engine module shutdown logic here
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FLabcraftReactionEngineModule, LabcraftReactionEngine)