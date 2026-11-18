// Copyright Epic Games, Inc. All Rights Reserved.

#include "Glassware/ApparatusAssemblyActor.h"

AApparatusAssemblyActor::AApparatusAssemblyActor()
	: ApparatusType(EApparatusType::FractionalDistillation)
	, BoilingVessel(nullptr)
	, CondenserUnit(nullptr)
	, ReceivingVessel(nullptr)
	, bHeatingActive(false)
	, HeatingPowerWatts(250.0)
	, bCoolingWaterFlowing(true)
	, CoolingWaterTempK(288.15) // 15 C tap water
	, InternalPressureBar(1.01325)
	, AccumulatedDistillateL(0.0)
	, RootPiece(nullptr)
	, bAssemblyGrounded(false)
	, bIsClosedPneumaticLoop(false)
{
	PrimaryActorTick.bCanEverTick = true;
}

void AApparatusAssemblyActor::BeginPlay()
{
	Super::BeginPlay();
	ValidateAssemblyCircuit();
}

void AApparatusAssemblyActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	StepApparatusTransport(DeltaTime);
}

void AApparatusAssemblyActor::AddAssemblyNode(AGlasswareItemActor* Piece)
{
	if (Piece)
	{
		AssemblyNodes.AddUnique(Piece);
		Piece->OwningAssembly = this;
		Piece->OnGlasswareFractured.AddUniqueDynamic(this, &AApparatusAssemblyActor::HandleNodeFractured);
		if (!RootPiece)
		{
			RootPiece = Piece;
		}
		UpdateAssemblyPhysicsState();
	}
}

void AApparatusAssemblyActor::RemoveAssemblyNode(AGlasswareItemActor* Piece)
{
	if (Piece)
	{
		Piece->OnGlasswareFractured.RemoveDynamic(this, &AApparatusAssemblyActor::HandleNodeFractured);
		AssemblyNodes.Remove(Piece);
		if (Piece->OwningAssembly.Get() == this)
		{
			Piece->OwningAssembly = nullptr;
		}
		if (RootPiece == Piece)
		{
			RootPiece = AssemblyNodes.Num() > 0 ? AssemblyNodes[0] : nullptr;
		}
		if (BoilingVessel == Piece)
		{
			BoilingVessel = nullptr;
		}
		if (CondenserUnit == Piece)
		{
			CondenserUnit = nullptr;
		}
		if (ReceivingVessel == Piece)
		{
			ReceivingVessel = nullptr;
		}
		UpdateAssemblyPhysicsState();
		ValidateAssemblyCircuit();
	}
}

void AApparatusAssemblyActor::HandleNodeFractured(AGlasswareItemActor* FracturedPiece, const FVector& Location, const FString& Reason)
{
	if (!FracturedPiece)
	{
		return;
	}

	FracturedPiece->OnGlasswareFractured.RemoveDynamic(this, &AApparatusAssemblyActor::HandleNodeFractured);
	AssemblyNodes.Remove(FracturedPiece);

	if (RootPiece == FracturedPiece)
	{
		RootPiece = AssemblyNodes.Num() > 0 ? AssemblyNodes[0] : nullptr;
	}
	if (BoilingVessel == FracturedPiece)
	{
		BoilingVessel = nullptr;
	}
	if (CondenserUnit == FracturedPiece)
	{
		CondenserUnit = nullptr;
	}
	if (ReceivingVessel == FracturedPiece)
	{
		ReceivingVessel = nullptr;
	}

	UpdateAssemblyPhysicsState();
	ValidateAssemblyCircuit();
}

static bool DFSVisit(AGlasswareItemActor* Current,
	TMap<AGlasswareItemActor*, uint8>& NodeColors,
	TArray<AGlasswareItemActor*>& TraversalStack,
	TArray<AGlasswareItemActor*>& OutCycle)
{
	NodeColors.Add(Current, 1); // 1 = Grey (active recursion stack)
	TraversalStack.Push(Current);

	for (AGlasswareItemActor* Child : Current->GetConnectedItems())
	{
		if (!Child)
		{
			continue;
		}

		const uint8* Color = NodeColors.Find(Child);
		const uint8 ChildColor = Color ? *Color : 0;

		if (ChildColor == 1) // Back-edge found! Cycle detected
		{
			int32 StartIdx = TraversalStack.IndexOfByKey(Child);
			if (StartIdx != INDEX_NONE)
			{
				for (int32 i = StartIdx; i < TraversalStack.Num(); ++i)
				{
					OutCycle.Add(TraversalStack[i]);
				}
				OutCycle.Add(Child);
			}
			return true;
		}
		else if (ChildColor == 0) // White (unvisited)
		{
			if (DFSVisit(Child, NodeColors, TraversalStack, OutCycle))
			{
				return true;
			}
		}
	}

	TraversalStack.Pop();
	NodeColors.Add(Current, 2); // 2 = Black (visited and fully explored)
	return false;
}

bool AApparatusAssemblyActor::DetectCyclesDFS(TArray<AGlasswareItemActor*>& OutCycleNodes) const
{
	TMap<AGlasswareItemActor*, uint8> NodeColors;
	for (AGlasswareItemActor* Node : AssemblyNodes)
	{
		if (Node)
		{
			NodeColors.Add(Node, 0);
		}
	}

	TArray<AGlasswareItemActor*> TraversalStack;

	for (AGlasswareItemActor* Node : AssemblyNodes)
	{
		if (Node && NodeColors.FindRef(Node) == 0)
		{
			if (DFSVisit(Node, NodeColors, TraversalStack, OutCycleNodes))
			{
				return true;
			}
		}
	}
	return false;
}

bool AApparatusAssemblyActor::IsAssemblyGrounded() const
{
	if (RootPiece && RootPiece->IsGrounded())
	{
		return true;
	}

	for (AGlasswareItemActor* Node : AssemblyNodes)
	{
		if (Node && Node->IsGrounded())
		{
			return true;
		}
	}

	return false;
}

void AApparatusAssemblyActor::UpdateAssemblyPhysicsState()
{
	bAssemblyGrounded = IsAssemblyGrounded();

	// Clamping glassware to a stand grounds the assembly root, preventing tipping under gravity.
	// Attaching glassware to an assembly or lab stand disables individual Chaos rigid-body physics simulation.
	for (AGlasswareItemActor* Node : AssemblyNodes)
	{
		if (Node)
		{
			Node->SetGlasswarePhysicsSimulated(!bAssemblyGrounded);
		}
	}
}

bool AApparatusAssemblyActor::AttachPiece(AGlasswareItemActor* ParentPiece, const FName& ParentSocket, AGlasswareItemActor* ChildPiece, const FName& ChildSocket, bool bAllowPneumaticLoop)
{
	if (!ParentPiece || !ChildPiece || ParentPiece == ChildPiece)
	{
		return false;
	}

	// 1. ASTM Joint socket sizing & opposite gender validation
	FApparatusJointSocket* ParentSock = ParentPiece->GetJointSocketPtr(ParentSocket);
	FApparatusJointSocket* ChildSock = ChildPiece->GetJointSocketPtr(ChildSocket);

	if (!ParentSock || !ChildSock)
	{
		return false;
	}

	if (!ParentSock->CanConnectTo(*ChildSock))
	{
		return false;
	}

	// 2. Cycle validation prior to attachment
	AddAssemblyNode(ParentPiece);
	AddAssemblyNode(ChildPiece);

	// Perform physical joint connection
	if (!ParentPiece->ConnectJointWithSockets(ParentSocket, ChildPiece, ChildSocket))
	{
		return false;
	}

	TArray<AGlasswareItemActor*> CycleNodes;
	const bool bHasCycle = DetectCyclesDFS(CycleNodes);

	if (bHasCycle)
	{
		if (!bAllowPneumaticLoop)
		{
			// Open drainage loop rejected!
			ParentPiece->DisconnectJoint(ChildPiece);
			return false;
		}
		else
		{
			// Tagged ClosedPneumaticLoop with overpressure bursting risk
			bIsClosedPneumaticLoop = true;
		}
	}

	UpdateAssemblyPhysicsState();
	ValidateAssemblyCircuit();
	return true;
}

bool AApparatusAssemblyActor::DetachPiece(AGlasswareItemActor* PieceToDetach)
{
	if (!PieceToDetach)
	{
		return false;
	}

	if (PieceToDetach->ParentGlassware.IsValid())
	{
		PieceToDetach->ParentGlassware->DisconnectJoint(PieceToDetach);
	}

	// Disconnect children attached to this piece
	TArray<AGlasswareItemActor*> Children = PieceToDetach->GetConnectedItems();
	for (AGlasswareItemActor* Child : Children)
	{
		if (Child)
		{
			PieceToDetach->DisconnectJoint(Child);
		}
	}

	AssemblyNodes.Remove(PieceToDetach);
	PieceToDetach->OwningAssembly = nullptr;

	if (RootPiece == PieceToDetach)
	{
		RootPiece = AssemblyNodes.Num() > 0 ? AssemblyNodes[0] : nullptr;
	}

	// Disconnecting a joint detaches the child sub-DAG, restoring physical simulation if the detached sub-assembly is ungrounded
	if (!PieceToDetach->IsGrounded())
	{
		PieceToDetach->SetGlasswarePhysicsSimulated(true);
	}

	UpdateAssemblyPhysicsState();
	ValidateAssemblyCircuit();
	return true;
}

FAssemblyValidationState AApparatusAssemblyActor::ValidateAssemblyCircuit()
{
	ValidationState = FAssemblyValidationState();

	// 1. Cycle detection using 3-color DFS
	TArray<AGlasswareItemActor*> CycleNodes;
	const bool bHasCycle = DetectCyclesDFS(CycleNodes);
	ValidationState.bHasCycle = bHasCycle;

	if (bHasCycle || bIsClosedPneumaticLoop)
	{
		ValidationState.bIsClosedPneumaticLoop = true;
		ValidationState.bHasOverpressureVent = false; // Closed hermetic system
	}

	AGlasswareItemActor* EffectiveBoiler = BoilingVessel ? BoilingVessel.Get() : RootPiece.Get();

	if (!EffectiveBoiler && AssemblyNodes.Num() == 0)
	{
		ValidationState.bIsComplete = false;
		ValidationState.DiagnosticMessage = TEXT("Missing boiling/reaction vessel at assembly base.");
		return ValidationState;
	}

	if (ApparatusType == EApparatusType::SimpleDistillation ||
		ApparatusType == EApparatusType::FractionalDistillation ||
		ApparatusType == EApparatusType::SteamDistillation)
	{
		if (!CondenserUnit && AssemblyNodes.Num() < 2)
		{
			ValidationState.bIsComplete = false;
			ValidationState.DiagnosticMessage = TEXT("Distillation apparatus missing condenser column.");
			return ValidationState;
		}

		if (!ReceivingVessel && AssemblyNodes.Num() < 3)
		{
			ValidationState.bIsComplete = false;
			ValidationState.DiagnosticMessage = TEXT("Distillation apparatus missing distillate collection vessel.");
			return ValidationState;
		}
	}
	else if (ApparatusType == EApparatusType::RefluxApparatus)
	{
		if (!CondenserUnit && AssemblyNodes.Num() < 2)
		{
			ValidationState.bIsComplete = false;
			ValidationState.DiagnosticMessage = TEXT("Reflux apparatus missing condenser column.");
			return ValidationState;
		}
	}

	ValidationState.bIsComplete = true;
	ValidationState.bHasSufficientCooling = bCoolingWaterFlowing && (CoolingWaterTempK < 300.0);

	// Overpressure vent check: Closed system heating check
	// If a system is heated without an atmospheric vent or bubbler adapter, pressure builds dangerously
	if (ValidationState.bIsClosedPneumaticLoop && !ValidationState.bHasOverpressureVent)
	{
		ValidationState.DiagnosticMessage = TEXT("Closed pneumatic loop active: Overpressure risk without vent adapter.");
	}
	else if (bHeatingActive && !ValidationState.bHasOverpressureVent)
	{
		ValidationState.DiagnosticMessage = TEXT("DANGER: Closed hermetic system heated without overpressure relief vent!");
	}
	else
	{
		ValidationState.DiagnosticMessage = TEXT("Apparatus circuit verified: Ready for operation.");
	}

	return ValidationState;
}

void AApparatusAssemblyActor::StepApparatusTransport(float DeltaTime)
{
	if (!ValidationState.bIsComplete || !BoilingVessel || !BoilingVessel->PhysicsComponent)
	{
		return;
	}

	UGlasswarePhysicsComponent* BoilerPhysics = BoilingVessel->PhysicsComponent;

	if (bHeatingActive && BoilerPhysics->LiquidVolumeL > 0.0)
	{
		// 1. Heat input to boiling vessel
		const double HeatJoules = HeatingPowerWatts * DeltaTime;
		const double FluidMassKg = BoilerPhysics->LiquidVolumeL * 1.0; // Approx water-density
		const double Cp = 4184.0; // J/(kg*K)
		const double DeltaTemp = HeatJoules / FMath::Max(FluidMassKg * Cp, 100.0);

		BoilerPhysics->ThermalState.TemperatureFluidK += DeltaTemp;

		// 2. Closed-vessel overpressure explosion check
		if (!ValidationState.bHasOverpressureVent)
		{
			// Ideal gas law pressure rise
			InternalPressureBar += 0.05 * DeltaTime * (DeltaTemp / 10.0);
			BoilingVessel->StructuralIntegrity.CurrentInternalPressureAtm = static_cast<float>(InternalPressureBar);
			if (InternalPressureBar > 2.5) // Exceeds Pyrex thin wall burst pressure (2.5 atm)
			{
				BoilingVessel->ShatterGlassware(BoilingVessel->GetActorLocation(), 500.0f, TEXT("Closed pneumatic loop overpressure burst"));
				ValidationState.bIsComplete = false;
				ValidationState.DiagnosticMessage = TEXT("CRITICAL: Vessel ruptured due to extreme overpressure!");
				return;
			}
		}

		// 3. Vaporization and condensation transfer
		const double BoilingPointK = 373.15; // Solvent boiling threshold
		if (BoilerPhysics->ThermalState.TemperatureFluidK >= BoilingPointK)
		{
			// Distillation mass transfer
			const double VaporRateL_s = 0.002 * (HeatingPowerWatts / 250.0);
			const double EvaporatedL = FMath::Min(VaporRateL_s * DeltaTime, BoilerPhysics->LiquidVolumeL);

			if (EvaporatedL > 0.0)
			{
				BoilerPhysics->LiquidVolumeL -= EvaporatedL;

				if (ApparatusType == EApparatusType::RefluxApparatus)
				{
					// Reflux returns condensate directly back into boiling vessel
					BoilerPhysics->LiquidVolumeL += EvaporatedL;
				}
				else if (ReceivingVessel && ReceivingVessel->PhysicsComponent)
				{
					// Distillate collects in receiver
					ReceivingVessel->PhysicsComponent->LiquidVolumeL += EvaporatedL;
					AccumulatedDistillateL += EvaporatedL;
				}
			}
		}
	}
}

bool AApparatusAssemblyActor::PackAssemblyToInventory()
{
	// Check temperature before packing to prevent thermal burns
	if (BoilingVessel && BoilingVessel->PhysicsComponent)
	{
		if (BoilingVessel->PhysicsComponent->ThermalState.TemperatureGlassOuterK > 330.0)
		{
			// Too hot to pack into backpack barehanded!
			return false;
		}
	}

	bHeatingActive = false;
	return true;
}
