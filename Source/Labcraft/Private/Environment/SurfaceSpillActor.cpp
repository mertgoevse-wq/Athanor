// Copyright Epic Games, Inc. All Rights Reserved.

#include "Environment/SurfaceSpillActor.h"
#include "Components/DecalComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

ASurfaceSpillActor::ASurfaceSpillActor()
	: ContactSubstrate(ESurfaceSubstrate::LabBenchChemicalResistant)
	, PuddleRadiusCm(30.0f)
	, EvaporationRateL_s(0.001f)
	, RemainingLifetimeS(120.0f)
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	SpillDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("SpillDecal"));
	SpillDecal->SetupAttachment(RootScene);
	SpillDecal->DecalSize = FVector(10.0f, PuddleRadiusCm, PuddleRadiusCm);
	SpillDecal->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
}

void ASurfaceSpillActor::BeginPlay()
{
	Super::BeginPlay();
	EvaluateReactivity();
}

void ASurfaceSpillActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Gradual evaporation of volatile components
	if (ChemicalData.VolumeL > 0.0)
	{
		const double VolEvaporated = EvaporationRateL_s * DeltaTime;
		ChemicalData.VolumeL = FMath::Max(0.0, ChemicalData.VolumeL - VolEvaporated);
	}

	RemainingLifetimeS -= DeltaTime;
	if (RemainingLifetimeS <= 0.0f && ChemicalData.VolumeL <= 1.0e-5)
	{
		Destroy();
	}
}

void ASurfaceSpillActor::InitializeSpill(const FVector& Location, ESurfaceSubstrate Substrate, const FSpillChemicalData& InChemicalData)
{
	SetActorLocation(Location);
	ContactSubstrate = Substrate;
	ChemicalData = InChemicalData;

	// Scale puddle radius by volume: r proportional to sqrt(V)
	const float BaseRadius = 20.0f;
	const float VolScale = FMath::Sqrt(static_cast<float>(FMath::Max(0.01, InChemicalData.VolumeL)));
	PuddleRadiusCm = FMath::Clamp(BaseRadius * VolScale, 10.0f, 150.0f);

	if (SpillDecal)
	{
		SpillDecal->DecalSize = FVector(10.0f, PuddleRadiusCm, PuddleRadiusCm);
	}

	EvaluateReactivity();
}

void ASurfaceSpillActor::EvaluateReactivity()
{
	ReactionResult = EvaluateSubstrateReactionStatic(ContactSubstrate, ChemicalData);
}

FSubstrateReactionResult ASurfaceSpillActor::EvaluateSubstrateReactionStatic(ESurfaceSubstrate Substrate, const FSpillChemicalData& InChemicalData)
{
	FSubstrateReactionResult Result;

	switch (Substrate)
	{
	case ESurfaceSubstrate::LimestoneCalcite:
	{
		// 2H+ + CaCO3 -> Ca^2+ + H2O + CO2 (gas)
		if (InChemicalData.bIsStrongAcid || InChemicalData.pH < 4.5)
		{
			Result.bIsEffervescing = true;
			Result.bIsNeutralized = true;
			Result.EvolvedGasName = TEXT("CO2 (Carbon Dioxide)");
			Result.ReactionRateMol_s = FMath::Clamp((7.0 - InChemicalData.pH) * 0.05 * InChemicalData.VolumeL, 0.02, 10.0);
			Result.DiagnosticDescription = TEXT("Acidic solution vigorously effervesces on limestone substrate, releasing CO2 and neutralizing acid.");
		}
		else
		{
			Result.bIsEffervescing = false;
			Result.DiagnosticDescription = TEXT("Non-acidic chemical pool resting passively on limestone surface.");
		}
		break;
	}

	case ESurfaceSubstrate::WoodOrganic:
	{
		// Dehydrating acid (H2SO4) or nitrating/oxidizing acid (HNO3) reacts with cellulose
		if (InChemicalData.bIsOxidizerOrNitrating || (InChemicalData.bIsStrongAcid && InChemicalData.pH < 2.0))
		{
			Result.bIsCharring = true;
			Result.EvolvedGasName = InChemicalData.bIsOxidizerOrNitrating ? TEXT("NO2 (Nitrogen Dioxide) & Steam") : TEXT("Steam & Carbonaceous Volatiles");
			Result.ReactionRateMol_s = 0.08 * InChemicalData.VolumeL;
			Result.DiagnosticDescription = TEXT("Strong dehydrating/nitrating acid chars organic wood cellulose, forming black carbonaceous crust and releasing fumes.");
		}
		else
		{
			Result.bIsCharring = false;
			Result.DiagnosticDescription = TEXT("Organic wood substrate absorbing liquid spill without rapid charring.");
		}
		break;
	}

	case ESurfaceSubstrate::LivingTissueSkin:
	{
		// Corrosive destruction from extreme acid (pH < 3) or strong alkali (pH > 11.5)
		if (InChemicalData.pH < 3.0 || InChemicalData.pH > 11.5 || InChemicalData.bIsStrongAcid || InChemicalData.bIsStrongBase)
		{
			Result.bCausesTissueCorrosion = true;
			Result.ReactionRateMol_s = 0.15;
			Result.DiagnosticDescription = TEXT("Corrosive chemical contact causes severe chemical burns and tissue destruction on living tissue.");
		}
		else
		{
			Result.bCausesTissueCorrosion = false;
			Result.DiagnosticDescription = TEXT("Mild chemical contact without acute corrosive tissue destruction.");
		}
		break;
	}

	case ESurfaceSubstrate::LabBenchChemicalResistant:
	{
		// Bench is chemically inert to acid corrosion, but volatile organic solvents create flashover vapor hazard
		Result.bIsEffervescing = false;
		Result.bIsCharring = false;

		if (InChemicalData.bIsVolatileOrganicSolvent || InChemicalData.FlashPointC < 40.0f)
		{
			Result.bHasVaporFireRisk = true;
			Result.EvolvedGasName = InChemicalData.PrimaryReagent.IsEmpty() ? TEXT("Organic Solvent Vapor") : (InChemicalData.PrimaryReagent + TEXT(" Vapor"));
			Result.ReactionRateMol_s = 0.04 * InChemicalData.VolumeL;
			Result.DiagnosticDescription = TEXT("Volatile organic solvent pool rapidly evaporates on chemical-resistant bench, creating a flammable vapor flashover hazard.");
		}
		else
		{
			Result.bHasVaporFireRisk = false;
			Result.DiagnosticDescription = TEXT("Inert chemical pool contained on chemical-resistant laboratory benchtop.");
		}
		break;
	}

	case ESurfaceSubstrate::MetalSheet:
	{
		// Acid attacks metal releasing H2 gas
		if (InChemicalData.bIsStrongAcid || InChemicalData.pH < 3.0)
		{
			Result.bIsEffervescing = true;
			Result.EvolvedGasName = TEXT("H2 (Hydrogen Gas)");
			Result.ReactionRateMol_s = 0.03 * InChemicalData.VolumeL;
			Result.DiagnosticDescription = TEXT("Acid actively attacks metallic surface, causing oxidative dissolution and evolving flammable H2 gas.");
		}
		else
		{
			Result.bIsEffervescing = false;
			Result.DiagnosticDescription = TEXT("Liquid resting on metal sheet without acute dissolution.");
		}
		break;
	}

	case ESurfaceSubstrate::GraniteRock:
	case ESurfaceSubstrate::SoilWilderness:
	default:
	{
		Result.DiagnosticDescription = TEXT("Liquid passively infiltrating mineral/soil substrate.");
		break;
	}
	}

	return Result;
}

ASurfaceSpillActor* ASurfaceSpillActor::SpawnSpillActor(UWorld* World, const FVector& Location, ESurfaceSubstrate Substrate, const FSpillChemicalData& InChemicalData)
{
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ASurfaceSpillActor* SpillActor = World->SpawnActor<ASurfaceSpillActor>(Location, FRotator::ZeroRotator, SpawnParams);
	if (SpillActor)
	{
		SpillActor->InitializeSpill(Location, Substrate, InChemicalData);
	}
	return SpillActor;
}
