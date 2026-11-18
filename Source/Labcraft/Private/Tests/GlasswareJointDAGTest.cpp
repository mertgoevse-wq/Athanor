// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Glassware/GlasswareItemActor.h"
#include "Glassware/ApparatusAssemblyActor.h"
#include "Engine/World.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Validates ASTM Standard Taper ground-glass joint sizing and gender compatibility invariants.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareASTMJointCompatibilityTest, "Labcraft.Glassware.ASTMJointCompatibility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareASTMJointCompatibilityTest::RunTest(const FString& Parameters)
{
	// 1. Arrange: Define standard test sockets
	FApparatusJointSocket Socket24_40_Female(TEXT("Neck_Center"), EJointTaperSize::Joint_24_40, EJointGender::Female);
	FApparatusJointSocket Socket24_40_Male(TEXT("Bottom_Joint"), EJointTaperSize::Joint_24_40, EJointGender::Male);
	FApparatusJointSocket Socket14_20_Male(TEXT("Micro_Joint"), EJointTaperSize::Joint_14_20, EJointGender::Male);
	FApparatusJointSocket Socket24_40_Female2(TEXT("Neck_Side"), EJointTaperSize::Joint_24_40, EJointGender::Female);
	FApparatusJointSocket SocketNone(TEXT("Beaker_Rim"), EJointTaperSize::None, EJointGender::Female);

	// 2. Act & Assert: Compatible size & opposite gender
	TestTrue(TEXT("24/40 Female can mate with 24/40 Male"), Socket24_40_Female.CanConnectTo(Socket24_40_Male));
	TestTrue(TEXT("24/40 Male can mate with 24/40 Female"), Socket24_40_Male.CanConnectTo(Socket24_40_Female));

	// 3. Act & Assert: Mismatched joint sizes are rejected
	TestFalse(TEXT("14/20 Male cannot mate with 24/40 Female"), Socket24_40_Female.CanConnectTo(Socket14_20_Male));
	TestFalse(TEXT("24/40 Female cannot mate with 14/20 Male"), Socket14_20_Male.CanConnectTo(Socket24_40_Female));

	// 4. Act & Assert: Same gender mating is rejected
	TestFalse(TEXT("Female to Female cannot mate without adapter"), Socket24_40_Female.CanConnectTo(Socket24_40_Female2));
	TestFalse(TEXT("Male to Male cannot mate without adapter"), Socket24_40_Male.CanConnectTo(Socket24_40_Male));

	// 5. Act & Assert: Non-jointed glass is rejected
	TestFalse(TEXT("Open non-jointed rims cannot form ground joints"), SocketNone.CanConnectTo(Socket24_40_Male));

	// 6. Act & Assert: Occupied sockets reject secondary connections
	Socket24_40_Female.bIsOccupied = true;
	TestFalse(TEXT("Occupied socket rejects new connections"), Socket24_40_Female.CanConnectTo(Socket24_40_Male));

	return true;
}

/**
 * Validates 3-Color DFS cycle detection and DAG assembly network validation.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareAssemblyCycleDetectionDFSTest, "Labcraft.Glassware.AssemblyCycleDetectionDFS",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareAssemblyCycleDetectionDFSTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!World)
	{
		return false;
	}

	AApparatusAssemblyActor* Assembly = World->SpawnActor<AApparatusAssemblyActor>();
	AGlasswareItemActor* Flask = World->SpawnActor<AGlasswareItemActor>();
	AGlasswareItemActor* Adapter = World->SpawnActor<AGlasswareItemActor>();
	AGlasswareItemActor* Condenser = World->SpawnActor<AGlasswareItemActor>();

	// Configure Sockets:
	// Flask has 24/40 Female at neck
	Flask->RegisterJointSocket(FApparatusJointSocket(TEXT("Neck"), EJointTaperSize::Joint_24_40, EJointGender::Female));

	// Adapter has 24/40 Male at bottom and 24/40 Female at top
	Adapter->RegisterJointSocket(FApparatusJointSocket(TEXT("BottomCone"), EJointTaperSize::Joint_24_40, EJointGender::Male));
	Adapter->RegisterJointSocket(FApparatusJointSocket(TEXT("TopSocket"), EJointTaperSize::Joint_24_40, EJointGender::Female));

	// Condenser has 24/40 Male at bottom and 24/40 Female at top
	Condenser->RegisterJointSocket(FApparatusJointSocket(TEXT("InletCone"), EJointTaperSize::Joint_24_40, EJointGender::Male));
	Condenser->RegisterJointSocket(FApparatusJointSocket(TEXT("OutletSocket"), EJointTaperSize::Joint_24_40, EJointGender::Female));

	// 1. Build linear acyclic chain: Flask -> Adapter -> Condenser
	const bool bAttach1 = Assembly->AttachPiece(Flask, TEXT("Neck"), Adapter, TEXT("BottomCone"));
	TestTrue(TEXT("Flask to Adapter attached successfully"), bAttach1);

	const bool bAttach2 = Assembly->AttachPiece(Adapter, TEXT("TopSocket"), Condenser, TEXT("InletCone"));
	TestTrue(TEXT("Adapter to Condenser attached successfully"), bAttach2);

	// 2. Validate acyclic DAG
	TArray<AGlasswareItemActor*> CycleNodes;
	const bool bHasCycleLinear = Assembly->DetectCyclesDFS(CycleNodes);
	TestFalse(TEXT("Linear apparatus chain has no cycles"), bHasCycleLinear);
	TestEqual(TEXT("Cycle node list is empty"), CycleNodes.Num(), 0);

	// 3. Attempt to close an invalid open drainage loop: Condenser Outlet back to Flask Neck
	// Temporarily add a second male socket to Flask to simulate cyclical piping
	Flask->RegisterJointSocket(FApparatusJointSocket(TEXT("LoopInlet"), EJointTaperSize::Joint_24_40, EJointGender::Male));
	const bool bBlockedLoop = Assembly->AttachPiece(Condenser, TEXT("OutletSocket"), Flask, TEXT("LoopInlet"), false);
	TestFalse(TEXT("Cyclic connection blocked when open drainage loop is disallowed"), bBlockedLoop);

	// 4. Attach with closed pneumatic loop allowed
	const bool bAllowedPneumatic = Assembly->AttachPiece(Condenser, TEXT("OutletSocket"), Flask, TEXT("LoopInlet"), true);
	TestTrue(TEXT("Cyclic connection accepted as closed pneumatic loop"), bAllowedPneumatic);
	TestTrue(TEXT("Assembly tagged as ClosedPneumaticLoop"), Assembly->bIsClosedPneumaticLoop);

	FAssemblyValidationState ValState = Assembly->ValidateAssemblyCircuit();
	TestTrue(TEXT("Validation state recognizes closed pneumatic loop"), ValState.bIsClosedPneumaticLoop);
	TestFalse(TEXT("Hermetic closed loop lacks atmospheric overpressure vent"), ValState.bHasOverpressureVent);

	World->DestroyWorld(false);
	return true;
}

/**
 * Validates Chaos physics simulation disabling on joint assembly and grounding via stand clamps.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareAssemblyPhysicsAndGroundingTest, "Labcraft.Glassware.AssemblyPhysicsAndGrounding",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGlasswareAssemblyPhysicsAndGroundingTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!World)
	{
		return false;
	}

	AApparatusAssemblyActor* Assembly = World->SpawnActor<AApparatusAssemblyActor>();
	AGlasswareItemActor* StandVessel = World->SpawnActor<AGlasswareItemActor>();
	AGlasswareItemActor* Column = World->SpawnActor<AGlasswareItemActor>();

	StandVessel->RegisterJointSocket(FApparatusJointSocket(TEXT("Top"), EJointTaperSize::Joint_24_40, EJointGender::Female));
	Column->RegisterJointSocket(FApparatusJointSocket(TEXT("Bottom"), EJointTaperSize::Joint_24_40, EJointGender::Male));

	// 1. Initial ungrounded state
	TestFalse(TEXT("Assembly initially ungrounded"), Assembly->IsAssemblyGrounded());

	// 2. Clamp root vessel to retort stand
	StandVessel->SetClampedToStand(true);
	TestTrue(TEXT("Vessel is grounded after clamping"), StandVessel->IsGrounded());

	// 3. Attach column to clamped vessel
	const bool bAttached = Assembly->AttachPiece(StandVessel, TEXT("Top"), Column, TEXT("Bottom"));
	TestTrue(TEXT("Attached column to clamped vessel"), bAttached);

	// Grounding should propagate through DAG
	TestTrue(TEXT("Assembly recognized as grounded"), Assembly->IsAssemblyGrounded());
	TestTrue(TEXT("Column recognized as grounded via DAG ancestor"), Column->IsGrounded());

	// 4. Disconnect column: Detached ungrounded sub-assembly restores physical simulation
	const bool bDetached = Assembly->DetachPiece(Column);
	TestTrue(TEXT("Column detached successfully"), bDetached);
	TestFalse(TEXT("Detached column is no longer grounded"), Column->IsGrounded());

	World->DestroyWorld(false);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
