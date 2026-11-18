// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Inventory/LabcraftInventoryComponent.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * AC 1: An inventory with two free equipment slots accepts two one-slot items, updating remaining slots to zero.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryTwoFreeSlotsAcceptTwoItemsTest, "Labcraft.Inventory.GridCapacity.TwoFreeSlotsAcceptTwoItems",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryTwoFreeSlotsAcceptTwoItemsTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inv->InitializeCapacity(2, 50.0, 25.0);

	TestEqual(TEXT("Initial total slots is 2"), Inv->GetTotalSlots(), 2);
	TestEqual(TEXT("Initial used slots is 0"), Inv->GetUsedSlots(), 0);
	TestEqual(TEXT("Initial remaining slots is 2"), Inv->GetRemainingSlots(), 2);

	// First 1-slot item
	FInventoryEquipmentItem ItemA;
	ItemA.ItemDefinitionId = TEXT("FLASK_250ML");
	ItemA.SlotCost = 1;
	ItemA.TareMassKg = 0.2;

	const bool bAddedA = Inv->TryAddEquipmentItem(ItemA);
	TestTrue(TEXT("First item accepted"), bAddedA);
	TestEqual(TEXT("Used slots after Item A is 1"), Inv->GetUsedSlots(), 1);
	TestEqual(TEXT("Remaining slots after Item A is 1"), Inv->GetRemainingSlots(), 1);

	// Second 1-slot item
	FInventoryEquipmentItem ItemB;
	ItemB.ItemDefinitionId = TEXT("BEAKER_100ML");
	ItemB.SlotCost = 1;
	ItemB.TareMassKg = 0.15;

	const bool bAddedB = Inv->TryAddEquipmentItem(ItemB);
	TestTrue(TEXT("Second item accepted"), bAddedB);
	TestEqual(TEXT("Used slots after Item B is 2"), Inv->GetUsedSlots(), 2);
	TestEqual(TEXT("Remaining slots after Item B is exactly 0"), Inv->GetRemainingSlots(), 0);

	return true;
}

/**
 * AC 2: A full equipment inventory rejects additional one-slot items, leaving contents and mass unchanged.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryFullRejectsAdditionalItemTest, "Labcraft.Inventory.GridCapacity.FullRejectsAdditionalItem",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryFullRejectsAdditionalItemTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inv->InitializeCapacity(2, 50.0, 25.0);

	FInventoryEquipmentItem Item1;
	Item1.SlotCost = 1;
	Item1.TareMassKg = 1.0;
	Inv->TryAddEquipmentItem(Item1);

	FInventoryEquipmentItem Item2;
	Item2.SlotCost = 1;
	Item2.TareMassKg = 1.5;
	Inv->TryAddEquipmentItem(Item2);

	TestEqual(TEXT("Inventory is full (remaining == 0)"), Inv->GetRemainingSlots(), 0);
	const double MassBefore = Inv->CalculateCarriedMass();
	const int32 CountBefore = Inv->GetEquipmentItems().Num();

	// Attempt to add a 3rd item
	FInventoryEquipmentItem Item3;
	Item3.SlotCost = 1;
	Item3.TareMassKg = 2.0;

	TestFalse(TEXT("CanAcceptItem returns false for full inventory"), Inv->CanAcceptItem(Item3));
	const bool bAdded = Inv->TryAddEquipmentItem(Item3);
	TestFalse(TEXT("TryAddEquipmentItem returns false for full inventory"), bAdded);

	TestEqual(TEXT("Equipment count unchanged"), Inv->GetEquipmentItems().Num(), CountBefore);
	TestEqual(TEXT("Carried mass unchanged"), Inv->CalculateCarriedMass(), MassBefore);

	return true;
}

/**
 * AC 3: An inventory with one free slot rejects a multi-slot item without partial placement.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryRejectMultiSlotWithoutPartialPlacementTest, "Labcraft.Inventory.GridCapacity.RejectMultiSlotWithoutPartialPlacement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryRejectMultiSlotWithoutPartialPlacementTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inv->InitializeCapacity(2, 50.0, 25.0);

	// Add 1-slot item so remaining is 1
	FInventoryEquipmentItem Item1;
	Item1.SlotCost = 1;
	Inv->TryAddEquipmentItem(Item1);
	TestEqual(TEXT("Remaining slots is 1"), Inv->GetRemainingSlots(), 1);

	// Multi-slot heating mantle requiring 2 slots
	FInventoryEquipmentItem HeatingMantle;
	HeatingMantle.ItemDefinitionId = TEXT("HEATING_MANTLE_2000ML");
	HeatingMantle.SlotCost = 2;
	HeatingMantle.TareMassKg = 3.5;

	TestFalse(TEXT("CanAcceptItem rejects 2-slot item when 1 slot remains"), Inv->CanAcceptItem(HeatingMantle));
	const bool bAdded = Inv->TryAddEquipmentItem(HeatingMantle);
	TestFalse(TEXT("TryAddEquipmentItem rejected"), bAdded);

	TestEqual(TEXT("Remaining slots remains 1 without partial allocation"), Inv->GetRemainingSlots(), 1);
	TestEqual(TEXT("Item count remains 1"), Inv->GetEquipmentItems().Num(), 1);

	return true;
}

/**
 * AC 4: Stored chemical reagents contribute zero equipment slot consumption (S_used = sum q_i * s_i).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryChemicalReagentsZeroSlotsTest, "Labcraft.Inventory.GridCapacity.ChemicalReagentsZeroSlots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryChemicalReagentsZeroSlotsTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inv->InitializeCapacity(10, 50.0, 25.0);

	// Add 1 equipment item (1 slot)
	FInventoryEquipmentItem Flask;
	Flask.SlotCost = 1;
	Flask.TareMassKg = 0.5;
	Inv->TryAddEquipmentItem(Flask);

	TestEqual(TEXT("Used slots is 1"), Inv->GetUsedSlots(), 1);
	TestEqual(TEXT("Remaining slots is 9"), Inv->GetRemainingSlots(), 9);

	// Add 3 separate chemical reagent lots
	FInventoryChemicalLot Lot1;
	Lot1.ChemicalId = TEXT("ACETONE");
	Lot1.MassKg = 2.0;
	Lot1.VolumeLiters = 2.5;
	Inv->AddChemicalReagent(Lot1);

	FInventoryChemicalLot Lot2;
	Lot2.ChemicalId = TEXT("ETHANOL");
	Lot2.MassKg = 1.5;
	Lot2.VolumeLiters = 1.9;
	Inv->AddChemicalReagent(Lot2);

	FInventoryChemicalLot Lot3;
	Lot3.ChemicalId = TEXT("IODINE");
	Lot3.MassKg = 0.8;
	Lot3.VolumeLiters = 0.2;
	Inv->AddChemicalReagent(Lot3);

	TestEqual(TEXT("Used slots remains exactly 1 after adding 3 chemical lots"), Inv->GetUsedSlots(), 1);
	TestEqual(TEXT("Remaining slots remains exactly 9"), Inv->GetRemainingSlots(), 9);
	TestEqual(TEXT("Chemical mass correctly accumulated"), Inv->CalculateChemicalMass(), 4.3);

	return true;
}

/**
 * AC 5: Carried mass accounting includes equipment tare mass, stored container displacement mass, and chemical lot mass.
 * M_total = M_equip + M_containers + M_chemicals
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryCarriedMassSummationTest, "Labcraft.Inventory.GridCapacity.CarriedMassSummation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryCarriedMassSummationTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inv->InitializeCapacity(10, 100.0, 50.0);

	// Equipment Item 1: Flask with internal chemical payload
	FInventoryEquipmentItem Flask;
	Flask.SlotCost = 1;
	Flask.TareMassKg = 0.35;                   // M_equip part 1
	Flask.ContainerDisplacementMassKg = 0.15;   // M_containers part 1

	FInventoryChemicalLot InsideFlaskChem;
	InsideFlaskChem.ChemicalId = TEXT("HCL_AQ");
	InsideFlaskChem.MassKg = 0.55;             // M_chemicals part 1
	Flask.ContainedChemicals.Add(InsideFlaskChem);

	Inv->TryAddEquipmentItem(Flask);

	// Equipment Item 2: Solid Bunsen burner (dry equipment)
	FInventoryEquipmentItem Burner;
	Burner.SlotCost = 1;
	Burner.TareMassKg = 1.2;                   // M_equip part 2
	Burner.ContainerDisplacementMassKg = 0.0;
	Inv->TryAddEquipmentItem(Burner);

	// Standalone Chemical Lot
	FInventoryChemicalLot SaltLot;
	SaltLot.ChemicalId = TEXT("NACL");
	SaltLot.MassKg = 2.4;                      // M_chemicals part 2
	Inv->AddChemicalReagent(SaltLot);

	const double ExpectedEquipMass = 0.35 + 1.2; // 1.55 kg
	const double ExpectedContainerMass = 0.15;   // 0.15 kg
	const double ExpectedChemicalMass = 0.55 + 2.4; // 2.95 kg
	const double ExpectedTotalMass = ExpectedEquipMass + ExpectedContainerMass + ExpectedChemicalMass; // 4.65 kg

	TestEqual(TEXT("CalculateEquipmentMass matches expected"), Inv->CalculateEquipmentMass(), ExpectedEquipMass);
	TestEqual(TEXT("CalculateContainerDisplacementMass matches expected"), Inv->CalculateContainerDisplacementMass(), ExpectedContainerMass);
	TestEqual(TEXT("CalculateChemicalMass matches expected"), Inv->CalculateChemicalMass(), ExpectedChemicalMass);
	TestEqual(TEXT("CalculateCarriedMass equals M_equip + M_containers + M_chemicals"), Inv->CalculateCarriedMass(), ExpectedTotalMass);

	return true;
}

/**
 * AC 6: Reducing a capacity profile below current usage flags the inventory as over-capacity while preserving existing contents without auto-discard.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryCapacityReductionPreservesContentsTest, "Labcraft.Inventory.GridCapacity.CapacityReductionPreservesContents",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryCapacityReductionPreservesContentsTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inv->InitializeCapacity(10, 50.0, 25.0);

	// Add 5 items (5 slots, 5 kg)
	for (int32 i = 0; i < 5; ++i)
	{
		FInventoryEquipmentItem Item;
		Item.SlotCost = 1;
		Item.TareMassKg = 1.0;
		Inv->TryAddEquipmentItem(Item);
	}

	TestEqual(TEXT("5 items added"), Inv->GetEquipmentItems().Num(), 5);
	TestFalse(TEXT("Initially not over-capacity"), Inv->IsOverCapacity());

	// Reduce capacity profile to 3 slots
	FCapacityProfile SmallProfile;
	SmallProfile.MaxEquipmentSlots = 3;
	SmallProfile.MaxMassCapacityKg = 10.0;
	SmallProfile.MaxVolumeCapacityLiters = 5.0;

	Inv->SetCapacityProfile(SmallProfile);

	TestTrue(TEXT("Flagged as over-capacity after slot profile reduction"), Inv->IsOverCapacity());
	TestEqual(TEXT("Existing contents preserved without auto-discard (still 5 items)"), Inv->GetEquipmentItems().Num(), 5);
	TestEqual(TEXT("Used slots remains 5"), Inv->GetUsedSlots(), 5);
	TestEqual(TEXT("Total slots updated to 3"), Inv->GetTotalSlots(), 3);

	return true;
}

/**
 * AC 7: An over-capacity inventory rejects inbound load-increasing operations while permitting outbound drops and transfers.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryOverCapacityInboundOutboundGatingTest, "Labcraft.Inventory.GridCapacity.OverCapacityInboundOutboundGating",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryOverCapacityInboundOutboundGatingTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inv->InitializeCapacity(5, 50.0, 25.0);

	FInventoryEquipmentItem ItemToDrop;
	ItemToDrop.ItemDefinitionId = TEXT("DROP_TARGET");
	ItemToDrop.SlotCost = 1;
	Inv->TryAddEquipmentItem(ItemToDrop);

	// Force over-capacity by reducing max slots to 0 (or lower than used)
	FCapacityProfile LowProfile;
	LowProfile.MaxEquipmentSlots = 0;
	LowProfile.MaxMassCapacityKg = 10.0;
	Inv->SetCapacityProfile(LowProfile);

	TestTrue(TEXT("Inventory is over-capacity"), Inv->IsOverCapacity());

	// Inbound addition must be rejected
	FInventoryEquipmentItem NewItem;
	NewItem.SlotCost = 1;
	TestFalse(TEXT("CanAcceptItem rejects inbound addition when over-capacity"), Inv->CanAcceptItem(NewItem));
	TestFalse(TEXT("TryAddEquipmentItem rejected when over-capacity"), Inv->TryAddEquipmentItem(NewItem));

	// Outbound removal must be permitted
	FInventoryEquipmentItem RemovedItem;
	const bool bRemoved = Inv->TryRemoveEquipmentItem(ItemToDrop.ItemInstanceId, RemovedItem);
	TestTrue(TEXT("TryRemoveEquipmentItem succeeds even when over-capacity"), bRemoved);
	TestEqual(TEXT("Removed item matches dropped item ID"), RemovedItem.ItemInstanceId, ItemToDrop.ItemInstanceId);

	return true;
}

/**
 * AC 8: Equipment state transitions strictly enforce state rules:
 * - Operational equipment can be Equipped
 * - Broken equipment rejects use
 * - Damaged equipment requires explicit damaged-operation allowance
 * - Contaminated equipment rejects use until cleaned
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryEquipmentStateTransitionsTest, "Labcraft.Inventory.GridCapacity.EquipmentStateTransitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryEquipmentStateTransitionsTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inv->InitializeCapacity(10, 50.0, 25.0);

	// 1. Operational equipment can be Equipped
	FInventoryEquipmentItem ItemOp;
	ItemOp.IntegrityState = EEquipmentIntegrityState::Operational;
	ItemOp.ContaminationState = EEquipmentContaminationState::Clean;
	Inv->TryAddEquipmentItem(ItemOp);

	TestTrue(TEXT("Operational item can transition to Equipped"),
		Inv->TransitionEquipmentLocation(ItemOp.ItemInstanceId, EEquipmentLocationState::Equipped));

	// 2. Broken equipment rejects use / equip
	FInventoryEquipmentItem ItemBroken;
	ItemBroken.IntegrityState = EEquipmentIntegrityState::Broken;
	Inv->TryAddEquipmentItem(ItemBroken);

	TestFalse(TEXT("Broken item rejects Equipped"),
		Inv->TransitionEquipmentLocation(ItemBroken.ItemInstanceId, EEquipmentLocationState::Equipped));
	TestFalse(TEXT("Broken item rejects Installed"),
		Inv->TransitionEquipmentLocation(ItemBroken.ItemInstanceId, EEquipmentLocationState::Installed));
	TestFalse(TEXT("Broken item rejects InUse"),
		Inv->TransitionEquipmentLocation(ItemBroken.ItemInstanceId, EEquipmentLocationState::InUse));

	// 3. Damaged equipment requires explicit damaged-operation allowance
	FInventoryEquipmentItem ItemDamagedWithoutPerm;
	ItemDamagedWithoutPerm.IntegrityState = EEquipmentIntegrityState::Damaged;
	ItemDamagedWithoutPerm.bAllowsDamagedOperation = false;
	Inv->TryAddEquipmentItem(ItemDamagedWithoutPerm);

	TestFalse(TEXT("Damaged item without bAllowsDamagedOperation rejects InUse"),
		Inv->TransitionEquipmentLocation(ItemDamagedWithoutPerm.ItemInstanceId, EEquipmentLocationState::InUse));

	FInventoryEquipmentItem ItemDamagedWithPerm;
	ItemDamagedWithPerm.IntegrityState = EEquipmentIntegrityState::Damaged;
	ItemDamagedWithPerm.bAllowsDamagedOperation = true;
	Inv->TryAddEquipmentItem(ItemDamagedWithPerm);

	TestTrue(TEXT("Damaged item with bAllowsDamagedOperation permits InUse"),
		Inv->TransitionEquipmentLocation(ItemDamagedWithPerm.ItemInstanceId, EEquipmentLocationState::InUse));

	// 4. Contaminated equipment rejects use until cleaned
	FInventoryEquipmentItem ItemContaminated;
	ItemContaminated.IntegrityState = EEquipmentIntegrityState::Operational;
	ItemContaminated.ContaminationState = EEquipmentContaminationState::Contaminated;
	Inv->TryAddEquipmentItem(ItemContaminated);

	TestFalse(TEXT("Contaminated item rejects InUse"),
		Inv->TransitionEquipmentLocation(ItemContaminated.ItemInstanceId, EEquipmentLocationState::InUse));

	// Clean item and retry
	Inv->TransitionEquipmentContamination(ItemContaminated.ItemInstanceId, EEquipmentContaminationState::Clean);
	TestTrue(TEXT("Cleaned item permits InUse"),
		Inv->TransitionEquipmentLocation(ItemContaminated.ItemInstanceId, EEquipmentLocationState::InUse));

	return true;
}

/**
 * AC 9: Equipment in InUse state rejects transfer, stacking, repair, or discard attempts.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryEquipmentInUseLockTest, "Labcraft.Inventory.GridCapacity.EquipmentInUseLock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryEquipmentInUseLockTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inv->InitializeCapacity(10, 50.0, 25.0);

	FInventoryEquipmentItem ActiveApparatus;
	ActiveApparatus.ItemDefinitionId = TEXT("CONDENSER_LIEBIG");
	ActiveApparatus.LocationState = EEquipmentLocationState::Stored;
	ActiveApparatus.IntegrityState = EEquipmentIntegrityState::Operational;
	ActiveApparatus.ContaminationState = EEquipmentContaminationState::Clean;
	Inv->TryAddEquipmentItem(ActiveApparatus);

	// Enter InUse
	TestTrue(TEXT("Enter InUse"), Inv->TransitionEquipmentLocation(ActiveApparatus.ItemInstanceId, EEquipmentLocationState::InUse));

	// Attempt discard / removal while in InUse
	FInventoryEquipmentItem RemovedItem;
	TestFalse(TEXT("InUse item rejects TryRemoveEquipmentItem"),
		Inv->TryRemoveEquipmentItem(ActiveApparatus.ItemInstanceId, RemovedItem));

	// Attempt transfer back to Stored directly while in InUse
	TestFalse(TEXT("InUse item rejects direct transition to Stored (transfer)"),
		Inv->TransitionEquipmentLocation(ActiveApparatus.ItemInstanceId, EEquipmentLocationState::Stored));

	// Attempt repair while in InUse
	TestFalse(TEXT("InUse item rejects TransitionEquipmentIntegrity (repair)"),
		Inv->TransitionEquipmentIntegrity(ActiveApparatus.ItemInstanceId, EEquipmentIntegrityState::Operational));

	return true;
}

#endif
