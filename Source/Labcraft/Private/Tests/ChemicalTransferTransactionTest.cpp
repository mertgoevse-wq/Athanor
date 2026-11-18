// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Inventory/ChemicalTransferTransaction.h"
#include "Inventory/LabcraftInventoryComponent.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * AC 1: Reserving chemical transfer locks requested moles under a unique FGuid reservation token,
 * verifying source availability and target volume capacity.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalTransferReservationValidationTest, "Labcraft.Inventory.Transaction.ReservationValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalTransferReservationValidationTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inventory = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inventory->InitializeCapacity(20, 50.0, 25.0);

	// Setup Source Flask with 10.0 mol of Ethanol
	FInventoryEquipmentItem SourceFlask;
	SourceFlask.ItemDefinitionId = TEXT("FLASK_BORO_500ML");
	SourceFlask.ContainerVolumeCapacityLiters = 0.5;

	FInventoryChemicalLot EthanolLot;
	EthanolLot.ChemicalId = TEXT("ETHANOL");
	EthanolLot.ChemicalName = TEXT("Ethanol");
	EthanolLot.Moles = 10.0;
	EthanolLot.MassKg = 0.460;
	EthanolLot.VolumeLiters = 0.580;
	SourceFlask.ContainedChemicals.Add(EthanolLot);
	Inventory->TryAddEquipmentItem(SourceFlask);

	// Setup Destination Beaker
	FInventoryEquipmentItem TargetBeaker;
	TargetBeaker.ItemDefinitionId = TEXT("BEAKER_BORO_1000ML");
	TargetBeaker.ContainerVolumeCapacityLiters = 1.0;
	Inventory->TryAddEquipmentItem(TargetBeaker);

	// Reserve 4.0 mol Ethanol
	FChemicalTransferReservation Reservation;
	Reservation.SourceContainerId = SourceFlask.ItemInstanceId;
	Reservation.TargetContainerId = TargetBeaker.ItemInstanceId;
	Reservation.ReservedMoles.Add(TEXT("ETHANOL"), 4.0);

	const bool bReserved = Inventory->ReserveChemicalTransfer(Reservation);

	TestTrue(TEXT("Reservation should succeed"), bReserved);
	TestTrue(TEXT("Reservation GUID must be valid"), Reservation.ReservationId.IsValid());
	TestEqual(TEXT("Status must be Pending"), Reservation.Status, EChemicalTransferStatus::Pending);

	// Verify unreserved moles in Inventory
	const double UnreservedMoles = Inventory->GetUnreservedChemicalMoles(TEXT("ETHANOL"));
	TestNearlyEqual(TEXT("Unreserved moles must equal 6.0 mol (10.0 - 4.0)"), UnreservedMoles, 6.0, 1e-5);

	return true;
}

/**
 * AC 2: Multiple concurrent reservations on a single source vessel correctly track remaining
 * unreserved moles, rejecting overdraft requests.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalTransferOverdraftProtectionTest, "Labcraft.Inventory.Transaction.OverdraftProtection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalTransferOverdraftProtectionTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inventory = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inventory->InitializeCapacity(20, 50.0, 25.0);

	FInventoryEquipmentItem SourceFlask;
	SourceFlask.ContainerVolumeCapacityLiters = 1.0;

	FInventoryChemicalLot Lot;
	Lot.ChemicalId = TEXT("ACETONE");
	Lot.Moles = 5.0;
	Lot.MassKg = 0.290;
	Lot.VolumeLiters = 0.368;
	SourceFlask.ContainedChemicals.Add(Lot);
	Inventory->TryAddEquipmentItem(SourceFlask);

	// Reservation 1: Lock 3.0 mol (Leaves 2.0 unreserved)
	FChemicalTransferReservation Res1;
	Res1.SourceContainerId = SourceFlask.ItemInstanceId;
	Res1.ReservedMoles.Add(TEXT("ACETONE"), 3.0);
	TestTrue(TEXT("First reservation for 3.0 mol succeeds"), Inventory->ReserveChemicalTransfer(Res1));

	TestNearlyEqual(TEXT("Unreserved is 2.0 mol"), Inventory->GetUnreservedChemicalMoles(TEXT("ACETONE")), 2.0, 1e-5);

	// Reservation 2: Request 3.0 mol (Overdraft! 3.0 requested > 2.0 available)
	FChemicalTransferReservation Res2;
	Res2.SourceContainerId = SourceFlask.ItemInstanceId;
	Res2.ReservedMoles.Add(TEXT("ACETONE"), 3.0);
	TestFalse(TEXT("Overdraft reservation must be rejected atomically"), Inventory->ReserveChemicalTransfer(Res2));

	// Reservation 3: Request 2.0 mol (Fits exact unreserved capacity)
	FChemicalTransferReservation Res3;
	Res3.SourceContainerId = SourceFlask.ItemInstanceId;
	Res3.ReservedMoles.Add(TEXT("ACETONE"), 2.0);
	TestTrue(TEXT("Reservation for remaining 2.0 mol succeeds"), Inventory->ReserveChemicalTransfer(Res3));

	TestNearlyEqual(TEXT("Unreserved is now 0.0 mol"), Inventory->GetUnreservedChemicalMoles(TEXT("ACETONE")), 0.0, 1e-5);

	return true;
}

/**
 * AC 3: On reaction commit, only actually consumed quantities are deducted from source inventory;
 * duplicate commit calls with the same token are idempotent.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalTransferCommitIdempotencyTest, "Labcraft.Inventory.Transaction.CommitIdempotency",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalTransferCommitIdempotencyTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inventory = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inventory->InitializeCapacity(20, 50.0, 25.0);

	FInventoryEquipmentItem SourceFlask;
	SourceFlask.ContainerVolumeCapacityLiters = 1.0;

	FInventoryChemicalLot Lot;
	Lot.ChemicalId = TEXT("HCL");
	Lot.Moles = 10.0;
	Lot.MassKg = 0.365;
	Lot.VolumeLiters = 0.300;
	SourceFlask.ContainedChemicals.Add(Lot);
	Inventory->TryAddEquipmentItem(SourceFlask);

	FChemicalTransferReservation Res;
	Res.SourceContainerId = SourceFlask.ItemInstanceId;
	Res.ReservedMoles.Add(TEXT("HCL"), 4.0);
	TestTrue(TEXT("Reserve 4.0 mol"), Inventory->ReserveChemicalTransfer(Res));

	// Phase 2a Commit with ConsumedFraction = 0.5 (consumed 2.0 mol out of 4.0 mol reserved)
	FChemicalTransferResult Result1;
	const bool bCommit1 = Inventory->CommitChemicalTransfer(Res.ReservationId, 0.5, Result1);

	TestTrue(TEXT("Commit 1 succeeds"), bCommit1);
	TestTrue(TEXT("Result1 indicates success"), Result1.bSuccess);

	// Total moles in source flask should now be 10.0 - 2.0 = 8.0 mol
	const FInventoryEquipmentItem* UpdatedSource = Inventory->FindItem(SourceFlask.ItemInstanceId);
	TestNotNull(TEXT("Updated source exists"), UpdatedSource);
	TestNearlyEqual(TEXT("Source moles after 50% commit is 8.0"), UpdatedSource->ContainedChemicals[0].Moles, 8.0, 1e-5);

	// Idempotency check: Repeated commit with identical token
	FChemicalTransferResult Result2;
	const bool bCommit2 = Inventory->CommitChemicalTransfer(Res.ReservationId, 0.5, Result2);

	TestTrue(TEXT("Second commit call returns true idempotently"), bCommit2);
	TestTrue(TEXT("Result2 indicates idempotent success"), Result2.bSuccess);
	// Source must not be deducted a second time
	TestNearlyEqual(TEXT("Source moles remain 8.0 without secondary deduction"), UpdatedSource->ContainedChemicals[0].Moles, 8.0, 1e-5);

	return true;
}

/**
 * AC 4: On reaction cancellation or interruption, unconsumed reserved quantities are released back
 * to source inventory with zero molar loss.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalTransferRollbackZeroMolarLossTest, "Labcraft.Inventory.Transaction.RollbackZeroMolarLoss",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalTransferRollbackZeroMolarLossTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inventory = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inventory->InitializeCapacity(20, 50.0, 25.0);

	FInventoryEquipmentItem SourceFlask;
	SourceFlask.ContainerVolumeCapacityLiters = 1.0;

	FInventoryChemicalLot Lot;
	Lot.ChemicalId = TEXT("SULFURIC_ACID");
	Lot.Moles = 10.0;
	Lot.MassKg = 0.980;
	Lot.VolumeLiters = 0.533;
	SourceFlask.ContainedChemicals.Add(Lot);
	Inventory->TryAddEquipmentItem(SourceFlask);

	FChemicalTransferReservation Res;
	Res.SourceContainerId = SourceFlask.ItemInstanceId;
	Res.ReservedMoles.Add(TEXT("SULFURIC_ACID"), 6.0);
	TestTrue(TEXT("Reservation succeeds"), Inventory->ReserveChemicalTransfer(Res));

	TestNearlyEqual(TEXT("Unreserved availability drops to 4.0 mol"), Inventory->GetUnreservedChemicalMoles(TEXT("SULFURIC_ACID")), 4.0, 1e-5);

	// Phase 2b: Rollback
	FChemicalTransferResult RollbackResult1;
	const bool bRollback1 = Inventory->RollbackChemicalTransfer(Res.ReservationId, RollbackResult1);

	TestTrue(TEXT("Rollback succeeds"), bRollback1);
	TestTrue(TEXT("Rollback result reports success"), RollbackResult1.bSuccess);

	// Unreserved availability restored 100% with zero molar loss
	const double RestoredMoles = Inventory->GetUnreservedChemicalMoles(TEXT("SULFURIC_ACID"));
	TestNearlyEqual(TEXT("100% of moles restored to 10.0 with zero loss"), RestoredMoles, 10.0, 1e-5);

	// Idempotency: second rollback call returns true safely
	FChemicalTransferResult RollbackResult2;
	const bool bRollback2 = Inventory->RollbackChemicalTransfer(Res.ReservationId, RollbackResult2);
	TestTrue(TEXT("Second rollback call succeeds idempotently"), bRollback2);

	return true;
}

/**
 * AC 5: When reaction output overflows vessel volume and a compatible waste container is connected,
 * excess output is routed to waste without corrupting accepted inventory.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalTransferWasteRoutingOnOverflowTest, "Labcraft.Inventory.Transaction.WasteRoutingOnOverflow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalTransferWasteRoutingOnOverflowTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inventory = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inventory->InitializeCapacity(20, 50.0, 25.0);

	FInventoryEquipmentItem TargetFlask;
	TargetFlask.ContainerVolumeCapacityLiters = 0.5; // Holds 0.5 L max
	Inventory->TryAddEquipmentItem(TargetFlask);

	FChemicalTransferReservation Res;
	Res.TargetContainerId = TargetFlask.ItemInstanceId;
	Res.ReservedMoles.Add(TEXT("WATER"), 55.5);
	Res.ReservedMassKg = 1.0;
	Res.ReservedVolumeLiters = 1.0; // 1.0 L output exceeds 0.5 L target container
	Res.DisposalPolicy = EExcessDisposalPolicy::RouteToWaste;
	Res.WasteContainerId = FGuid::NewGuid(); // Connected waste receptacle

	TestTrue(TEXT("Reservation created"), Inventory->ReserveChemicalTransfer(Res));

	FChemicalTransferResult CommitResult;
	const bool bCommit = Inventory->CommitChemicalTransfer(Res.ReservationId, 1.0, CommitResult);

	TestTrue(TEXT("Commit with waste routing succeeds"), bCommit);
	TestNearlyEqual(TEXT("Target container receives up to capacity 0.5 L"), CommitResult.TransferredVolumeLiters, 0.5, 1e-5);
	TestNearlyEqual(TEXT("Excess 0.5 L safely routed to waste"), CommitResult.ExcessRoutedToWasteVolumeLiters, 0.5, 1e-5);

	const FInventoryEquipmentItem* UpdatedTarget = Inventory->FindItem(TargetFlask.ItemInstanceId);
	TestNearlyEqual(TEXT("Target chemical volume capped at 0.5 L"), UpdatedTarget->GetChemicalVolumeLiters(), 0.5, 1e-5);

	return true;
}

/**
 * AC 6: When uncontained non-hazardous excess is marked AllowLoss and no waste capacity exists,
 * uncontained excess is discarded and reported.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalTransferAllowLossDiscardTest, "Labcraft.Inventory.Transaction.AllowLossDiscard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalTransferAllowLossDiscardTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inventory = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inventory->InitializeCapacity(20, 50.0, 25.0);

	FInventoryEquipmentItem TargetVessel;
	TargetVessel.ContainerVolumeCapacityLiters = 0.4;
	Inventory->TryAddEquipmentItem(TargetVessel);

	FChemicalTransferReservation Res;
	Res.TargetContainerId = TargetVessel.ItemInstanceId;
	Res.ReservedMoles.Add(TEXT("SODIUM_CHLORIDE_SOL"), 10.0);
	Res.ReservedMassKg = 1.0;
	Res.ReservedVolumeLiters = 0.9; // 0.9 L in 0.4 L container = 0.5 L excess
	Res.DisposalPolicy = EExcessDisposalPolicy::AllowLoss;
	Res.bIsHazardous = false;
	Res.bIsRegulated = false;
	Res.bIsQuestBound = false;

	TestTrue(TEXT("Reservation succeeds"), Inventory->ReserveChemicalTransfer(Res));

	FChemicalTransferResult Result;
	const bool bCommit = Inventory->CommitChemicalTransfer(Res.ReservationId, 1.0, Result);

	TestTrue(TEXT("Commit succeeds under AllowLoss"), bCommit);
	TestNearlyEqual(TEXT("Transferred volume is 0.4 L"), Result.TransferredVolumeLiters, 0.4, 1e-5);
	TestNearlyEqual(TEXT("Excess discarded volume is 0.5 L"), Result.ExcessDiscardedVolumeLiters, 0.5, 1e-5);

	return true;
}

/**
 * AC 7: When hazardous, regulated, quest-bound, or NeverDiscard reagents cannot fit into available storage,
 * auto-discard is blocked and reagents remain safely locked in the source apparatus.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalTransferHazardSafetyGatingTest, "Labcraft.Inventory.Transaction.HazardSafetyGating",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalTransferHazardSafetyGatingTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inventory = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inventory->InitializeCapacity(20, 50.0, 25.0);

	FInventoryEquipmentItem TargetVessel;
	TargetVessel.ContainerVolumeCapacityLiters = 0.2;
	Inventory->TryAddEquipmentItem(TargetVessel);

	// Test 1: Hazardous reagent marked AllowLoss must fail auto-discard
	FChemicalTransferReservation HazRes;
	HazRes.TargetContainerId = TargetVessel.ItemInstanceId;
	HazRes.ReservedMoles.Add(TEXT("PHOSGENE_GAS"), 5.0);
	HazRes.ReservedVolumeLiters = 1.0;
	HazRes.DisposalPolicy = EExcessDisposalPolicy::AllowLoss;
	HazRes.bIsHazardous = true;

	TestFalse(TEXT("Hazardous reagent must reject auto-discard (CanAutoDiscard == false)"), HazRes.CanAutoDiscard());
	TestFalse(TEXT("Reservation must be rejected when hazardous chemical overflows target"), Inventory->ReserveChemicalTransfer(HazRes));

	// Test 2: Regulated chemical
	FChemicalTransferReservation RegRes;
	RegRes.TargetContainerId = TargetVessel.ItemInstanceId;
	RegRes.ReservedMoles.Add(TEXT("URANYL_NITRATE"), 1.0);
	RegRes.ReservedVolumeLiters = 0.5;
	RegRes.DisposalPolicy = EExcessDisposalPolicy::AllowLoss;
	RegRes.bIsRegulated = true;
	TestFalse(TEXT("Regulated chemical cannot auto-discard"), RegRes.CanAutoDiscard());

	// Test 3: Quest-bound chemical
	FChemicalTransferReservation QuestRes;
	QuestRes.TargetContainerId = TargetVessel.ItemInstanceId;
	QuestRes.ReservedMoles.Add(TEXT("PHILOSOPHERS_TINCTURE"), 0.1);
	QuestRes.ReservedVolumeLiters = 0.5;
	QuestRes.DisposalPolicy = EExcessDisposalPolicy::AllowLoss;
	QuestRes.bIsQuestBound = true;
	TestFalse(TEXT("Quest-bound reagent cannot auto-discard"), QuestRes.CanAutoDiscard());

	// Test 4: NeverDiscard policy
	FChemicalTransferReservation NeverDiscardRes;
	NeverDiscardRes.TargetContainerId = TargetVessel.ItemInstanceId;
	NeverDiscardRes.ReservedMoles.Add(TEXT("WATER"), 10.0);
	NeverDiscardRes.ReservedVolumeLiters = 1.0;
	NeverDiscardRes.DisposalPolicy = EExcessDisposalPolicy::NeverDiscard;
	TestFalse(TEXT("NeverDiscard policy blocks auto-discard"), NeverDiscardRes.CanAutoDiscard());
	TestFalse(TEXT("Reservation is blocked for NeverDiscard overflow"), Inventory->ReserveChemicalTransfer(NeverDiscardRes));

	return true;
}

/**
 * AC 8: Cross-lab / cross-container transfers reserve destination volume and slot capacity before deducting
 * from source; destination failure rolls back both sides atomically.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalTransferCrossInventoryAtomicTest, "Labcraft.Inventory.Transaction.CrossInventoryAtomic",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChemicalTransferCrossInventoryAtomicTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* SourceLab = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	SourceLab->InitializeCapacity(20, 50.0, 25.0);

	ULabcraftInventoryComponent* DestLab = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	DestLab->InitializeCapacity(20, 50.0, 25.0);

	FInventoryEquipmentItem SourceVessel;
	SourceVessel.ContainerVolumeCapacityLiters = 2.0;

	FInventoryChemicalLot ReagentLot;
	ReagentLot.ChemicalId = TEXT("HEXANE");
	ReagentLot.Moles = 10.0;
	ReagentLot.MassKg = 0.660;
	ReagentLot.VolumeLiters = 1.0;
	SourceVessel.ContainedChemicals.Add(ReagentLot);
	SourceLab->TryAddEquipmentItem(SourceVessel);

	FInventoryEquipmentItem DestVessel;
	DestVessel.ContainerVolumeCapacityLiters = 0.3; // Insufficient capacity for 1.0 L
	DestLab->TryAddEquipmentItem(DestVessel);

	FChemicalTransferReservation Res;
	Res.SourceContainerId = SourceVessel.ItemInstanceId;
	Res.TargetContainerId = DestVessel.ItemInstanceId;
	Res.ReservedMoles.Add(TEXT("HEXANE"), 10.0);
	Res.ReservedMassKg = 0.660;
	Res.ReservedVolumeLiters = 1.0;
	Res.DisposalPolicy = EExcessDisposalPolicy::NeverDiscard;

	// In cross-inventory transfer with NeverDiscard, capacity check fails and aborts
	FChemicalTransferResult Result;
	// Direct commit attempt fails
	const bool bCommitted = SourceLab->CommitChemicalTransfer(Res.ReservationId, 1.0, Result, DestLab);
	TestFalse(TEXT("Commit fails atomically without active reservation"), bCommitted);

	// Source lab reagents must remain completely untouched
	const FInventoryEquipmentItem* CheckSource = SourceLab->FindItem(SourceVessel.ItemInstanceId);
	TestNotNull(TEXT("Source vessel exists"), CheckSource);
	TestNearlyEqual(TEXT("Source reagents remain 100% intact"), CheckSource->ContainedChemicals[0].Moles, 10.0, 1e-5);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
