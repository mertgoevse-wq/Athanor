// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Inventory/InventorySaveInterface.h"
#include "Inventory/LabcraftInventoryComponent.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * AC 1 & 2: Inventory serialization saves and restores stable item/lot IDs, discrete equipment slots,
 * continuous chemical molar quantities, container links, and capacity profiles with deterministic ordering.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryDualResourceSaveLoadTest, "Labcraft.Inventory.Persistence.DualResourceSaveLoad",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryDualResourceSaveLoadTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* SourceInv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	SourceInv->InitializeCapacity(20, 50.0, 25.0);

	// Setup container item with chemicals
	FInventoryEquipmentItem Flask;
	Flask.ItemDefinitionId = TEXT("FLASK_BORO_500ML");
	Flask.DisplayName = TEXT("500mL Borosilicate Flask");
	Flask.TareMassKg = 0.25;
	Flask.ContainerVolumeCapacityLiters = 0.5;
	Flask.ContainerDisplacementVolumeLiters = 0.55;

	FInventoryChemicalLot EthanolLot;
	EthanolLot.ChemicalId = TEXT("ETHANOL");
	EthanolLot.ChemicalName = TEXT("Ethanol");
	EthanolLot.Moles = 8.5;
	EthanolLot.MassKg = 0.391;
	EthanolLot.VolumeLiters = 0.495;
	Flask.ContainedChemicals.Add(EthanolLot);

	SourceInv->TryAddEquipmentItem(Flask);

	// Setup standalone chemical lot
	FInventoryChemicalLot SaltLot;
	SaltLot.ChemicalId = TEXT("NACL");
	SaltLot.ChemicalName = TEXT("Sodium Chloride");
	SaltLot.Moles = 2.0;
	SaltLot.MassKg = 0.1168;
	SaltLot.VolumeLiters = 0.054;
	SourceInv->AddChemicalReagent(SaltLot);

	const double PreSaveTotalMass = SourceInv->CalculateCarriedMass();
	const double PreSaveTotalVolume = SourceInv->CalculateTotalOccupiedVolume();

	// Act: Serialize to save data archive
	const FInventorySaveData SaveArchive = SourceInv->CreateSaveData();

	// Verify Archive content
	TestEqual(TEXT("Archive schema version must be 1"), SaveArchive.SchemaVersion, 1);
	TestEqual(TEXT("Equipment count in archive must be 1"), SaveArchive.EquipmentItems.Num(), 1);
	TestEqual(TEXT("Standalone chemicals count in archive must be 1"), SaveArchive.StandaloneChemicals.Num(), 1);

	// Act: Deserialization into fresh inventory component
	ULabcraftInventoryComponent* RestoredInv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	const bool bLoaded = RestoredInv->LoadFromSaveData(SaveArchive);

	// Assert
	TestTrue(TEXT("LoadFromSaveData must succeed"), bLoaded);
	TestEqual(TEXT("Restored equipment count must match"), RestoredInv->GetEquipmentItems().Num(), 1);
	TestEqual(TEXT("Restored standalone chemicals count must match"), RestoredInv->GetStandaloneChemicals().Num(), 1);

	const FInventoryEquipmentItem* RestoredFlask = RestoredInv->FindItem(Flask.ItemInstanceId);
	TestNotNull(TEXT("Restored flask must be found by stable GUID"), RestoredFlask);
	if (RestoredFlask)
	{
		TestEqual(TEXT("Flask definition ID matches"), RestoredFlask->ItemDefinitionId, Flask.ItemDefinitionId);
		TestEqual(TEXT("Contained chemicals count matches"), RestoredFlask->ContainedChemicals.Num(), 1);
		if (RestoredFlask->ContainedChemicals.Num() > 0)
		{
			TestNearlyEqual(TEXT("Contained Ethanol moles match"), RestoredFlask->ContainedChemicals[0].Moles, 8.5, 1e-6);
			TestNearlyEqual(TEXT("Contained Ethanol mass matches"), RestoredFlask->ContainedChemicals[0].MassKg, 0.391, 1e-6);
		}
	}

	TestNearlyEqual(TEXT("Restored carried mass matches pre-save mass"), RestoredInv->CalculateCarriedMass(), PreSaveTotalMass, 1e-5);
	TestNearlyEqual(TEXT("Restored occupied volume matches pre-save volume"), RestoredInv->CalculateTotalOccupiedVolume(), PreSaveTotalVolume, 1e-5);

	return true;
}

/**
 * AC 3: Active transaction reservations serialize sufficient token state to allow exact single commit
 * or rollback resolution after game load.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryReservationPersistenceTest, "Labcraft.Inventory.Persistence.ReservationPersistence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryReservationPersistenceTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* SourceInv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	SourceInv->InitializeCapacity(20, 50.0, 25.0);

	FInventoryEquipmentItem SourceFlask;
	SourceFlask.ItemDefinitionId = TEXT("FLASK_BORO_500ML");
	SourceFlask.ContainerVolumeCapacityLiters = 0.5;

	FInventoryChemicalLot EthanolLot;
	EthanolLot.ChemicalId = TEXT("ETHANOL");
	EthanolLot.Moles = 10.0;
	EthanolLot.MassKg = 0.460;
	EthanolLot.VolumeLiters = 0.580;
	SourceFlask.ContainedChemicals.Add(EthanolLot);
	SourceInv->TryAddEquipmentItem(SourceFlask);

	FInventoryEquipmentItem TargetFlask;
	TargetFlask.ItemDefinitionId = TEXT("FLASK_BORO_500ML");
	TargetFlask.ContainerVolumeCapacityLiters = 0.5;
	SourceInv->TryAddEquipmentItem(TargetFlask);

	// Create and register an active transfer reservation
	FChemicalTransferReservation Reservation;
	Reservation.SourceContainerId = SourceFlask.ItemInstanceId;
	Reservation.TargetContainerId = TargetFlask.ItemInstanceId;
	Reservation.ReservedMoles.Add(TEXT("ETHANOL"), 4.0);
	Reservation.ReservedMassKg = 0.184;
	Reservation.ReservedVolumeLiters = 0.232;
	SourceInv->ReserveChemicalTransfer(Reservation);

	TestTrue(TEXT("Reservation is active pre-save"), SourceInv->IsReservationActive(Reservation.ReservationId));

	// Save and Restore
	const FInventorySaveData SaveData = SourceInv->CreateSaveData();
	ULabcraftInventoryComponent* RestoredInv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	RestoredInv->LoadFromSaveData(SaveData);

	// Assert reservation preserved
	TestTrue(TEXT("Reservation must be active post-load"), RestoredInv->IsReservationActive(Reservation.ReservationId));
	const FChemicalTransferReservation* RestoredRes = RestoredInv->FindActiveReservation(Reservation.ReservationId);
	TestNotNull(TEXT("Restored reservation must be accessible"), RestoredRes);
	if (RestoredRes)
	{
		TestEqual(TEXT("Reserved source container ID matches"), RestoredRes->SourceContainerId, SourceFlask.ItemInstanceId);
		TestEqual(TEXT("Reserved target container ID matches"), RestoredRes->TargetContainerId, TargetFlask.ItemInstanceId);
		const double* ResMoles = RestoredRes->ReservedMoles.Find(TEXT("ETHANOL"));
		TestNotNull(TEXT("Reserved Ethanol moles present"), ResMoles);
		if (ResMoles)
		{
			TestNearlyEqual(TEXT("Reserved Ethanol moles match exactly"), *ResMoles, 4.0, 1e-6);
		}
	}

	// Act: Rollback restored reservation
	FChemicalTransferResult RollbackResult;
	const bool bRolledBack = RestoredInv->RollbackChemicalTransfer(Reservation.ReservationId, RollbackResult);
	TestTrue(TEXT("Restored reservation can be rolled back successfully"), bRolledBack);
	TestFalse(TEXT("Reservation is no longer active after rollback"), RestoredInv->IsReservationActive(Reservation.ReservationId));

	return true;
}

/**
 * AC 4: Corrupt or unknown records (missing density without mass/volume, non-finite values)
 * are isolated into a quarantine state rather than discarded or made usable.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryQuarantineIsolationTest, "Labcraft.Inventory.Persistence.QuarantineIsolation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryQuarantineIsolationTest::RunTest(const FString& Parameters)
{
	FInventorySaveData CorruptSaveData;

	// 1. Valid item
	FInventorySlotSaveData ValidSlot;
	ValidSlot.ItemInstanceId = FGuid::NewGuid();
	ValidSlot.ItemDefinitionId = TEXT("VALID_ITEM");
	ValidSlot.TareMassKg = 1.0;
	CorruptSaveData.EquipmentItems.Add(ValidSlot);

	// 2. Corrupt item: invalid GUID and negative tare mass
	FInventorySlotSaveData CorruptSlot;
	CorruptSlot.ItemInstanceId = FGuid(); // Invalid GUID
	CorruptSlot.ItemDefinitionId = TEXT("CORRUPT_ITEM");
	CorruptSlot.TareMassKg = -5.0; // Negative mass
	CorruptSaveData.EquipmentItems.Add(CorruptSlot);

	// 3. Corrupt chemical lot: missing volume with zero density
	FInventoryChemicalLotSaveData CorruptLot;
	CorruptLot.ChemicalId = TEXT("UNKNOWN_CHEM");
	CorruptLot.Moles = 1.0;
	CorruptLot.MassKg = 1.0;
	CorruptLot.VolumeLiters = 0.0;
	CorruptLot.DensityKgPerL = 0.0; // Cannot derive volume
	CorruptSaveData.StandaloneChemicals.Add(CorruptLot);

	// 4. Recoverable chemical lot: missing volume BUT valid mass & density (AC 36 derivation)
	FInventoryChemicalLotSaveData RecoverableLot;
	RecoverableLot.ChemicalId = TEXT("WATER");
	RecoverableLot.Moles = 55.5;
	RecoverableLot.MassKg = 1.0;
	RecoverableLot.VolumeLiters = 0.0;
	RecoverableLot.DensityKgPerL = 1.0; // V = 1.0 / 1.0 = 1.0 L
	CorruptSaveData.StandaloneChemicals.Add(RecoverableLot);

	// Act: Deserialization into component
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	Inv->LoadFromSaveData(CorruptSaveData);

	// Assert
	TestEqual(TEXT("Only valid equipment should enter active inventory"), Inv->GetEquipmentItems().Num(), 1);
	TestEqual(TEXT("Corrupt equipment must be isolated in QuarantinedEquipment"), Inv->GetQuarantinedEquipment().Num(), 1);

	TestEqual(TEXT("Only recoverable chemical should enter active inventory"), Inv->GetStandaloneChemicals().Num(), 1);
	TestEqual(TEXT("Corrupt chemical must be isolated in QuarantinedChemicals"), Inv->GetQuarantinedChemicals().Num(), 1);

	if (Inv->GetStandaloneChemicals().Num() > 0)
	{
		TestEqual(TEXT("Recovered chemical is Water"), Inv->GetStandaloneChemicals()[0].ChemicalId, TEXT("WATER"));
		TestNearlyEqual(TEXT("Derived volume is 1.0 Liter (m/rho)"), Inv->GetStandaloneChemicals()[0].VolumeLiters, 1.0, 1e-5);
	}

	return true;
}

/**
 * AC 5 & 6: Calculating inventory total mass against player carrying capacity triggers
 * encumbrance when M_total > M_carry_limit (35% speed penalty) and overburdened at 1.5x limit (75% penalty).
 * Dropping/removing items restores 1.0 speed multiplier without leftover attribute offsets.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryEncumbranceMovementPenaltyTest, "Labcraft.Inventory.Encumbrance.MovementSpeedPenalties",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryEncumbranceMovementPenaltyTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());
	// Base capacity: Tier 1 -> CarryLimit = 25.0 kg, OverburdenLimit = 37.5 kg
	Inv->InitializeCapacity(20, 100.0, 100.0);
	Inv->SetEquipmentTier(1);

	TestEqual(TEXT("Tier 1 carry limit must be 25.0 kg"), Inv->GetCarryMassLimitKg(), 25.0);
	TestFalse(TEXT("Initially not encumbered"), Inv->IsEncumbered());
	TestFalse(TEXT("Initially not overburdened"), Inv->IsOverburdened());
	TestNearlyEqual(TEXT("Initial move speed multiplier is 1.0"), Inv->GetEffectiveMoveSpeedMultiplier(), 1.0, 1e-5);

	// Add 20.0 kg reagent -> Total 20.0 kg <= 25.0 kg (Normal)
	FInventoryChemicalLot Lot1;
	Lot1.ChemicalId = TEXT("LEAD_POWDER");
	Lot1.MassKg = 20.0;
	Lot1.VolumeLiters = 2.0;
	Inv->AddChemicalReagent(Lot1);

	TestFalse(TEXT("20kg carried mass is not encumbered"), Inv->IsEncumbered());
	TestNearlyEqual(TEXT("Speed multiplier remains 1.0"), Inv->GetEffectiveMoveSpeedMultiplier(), 1.0, 1e-5);

	// Add 10.0 kg equipment -> Total 30.0 kg > 25.0 kg (Encumbered, <= 37.5 kg)
	FInventoryEquipmentItem HeavyApparatus;
	HeavyApparatus.ItemDefinitionId = TEXT("HEAVY_CENTRIFUGE");
	HeavyApparatus.TareMassKg = 10.0;
	Inv->TryAddEquipmentItem(HeavyApparatus);

	TestTrue(TEXT("30kg carried mass triggers encumbrance"), Inv->IsEncumbered());
	TestFalse(TEXT("30kg is not yet overburdened"), Inv->IsOverburdened());
	// AC 5: 35% speed penalty -> 0.65 multiplier
	TestNearlyEqual(TEXT("Speed multiplier is 0.65 (35% penalty)"), Inv->GetEffectiveMoveSpeedMultiplier(), 0.65, 1e-5);

	// Add 15.0 kg equipment -> Total 45.0 kg > 37.5 kg (Overburdened)
	FInventoryEquipmentItem Autoclave;
	Autoclave.ItemDefinitionId = TEXT("HEAVY_AUTOCLAVE");
	Autoclave.TareMassKg = 15.0;
	Inv->TryAddEquipmentItem(Autoclave);

	TestTrue(TEXT("45kg triggers overburdened state"), Inv->IsOverburdened());
	// Overburdened: 75% speed penalty -> 0.25 multiplier
	TestNearlyEqual(TEXT("Speed multiplier is 0.25 (75% penalty)"), Inv->GetEffectiveMoveSpeedMultiplier(), 0.25, 1e-5);

	// Upgrade tier to Tier 3 -> Carry limit = 25.0 + 2 * 15.0 = 55.0 kg
	Inv->SetEquipmentTier(3);
	TestEqual(TEXT("Tier 3 carry limit must be 55.0 kg"), Inv->GetCarryMassLimitKg(), 55.0);
	TestFalse(TEXT("45kg under 55kg carry limit is no longer encumbered"), Inv->IsEncumbered());
	TestFalse(TEXT("No longer overburdened"), Inv->IsOverburdened());
	TestNearlyEqual(TEXT("Speed multiplier cleanly returns to 1.0"), Inv->GetEffectiveMoveSpeedMultiplier(), 1.0, 1e-5);

	// Reset to Tier 1 and test item removal recovery (AC 6)
	Inv->SetEquipmentTier(1);
	TestTrue(TEXT("Back to Tier 1, 45kg is overburdened"), Inv->IsOverburdened());

	FInventoryEquipmentItem RemovedItem;
	Inv->TryRemoveEquipmentItem(Autoclave.ItemInstanceId, RemovedItem);
	Inv->TryRemoveEquipmentItem(HeavyApparatus.ItemInstanceId, RemovedItem);

	// Carried mass is back to 20.0 kg <= 25.0 kg
	TestNearlyEqual(TEXT("Carried mass back to 20kg"), Inv->CalculateCarriedMass(), 20.0, 1e-5);
	TestFalse(TEXT("Cleanly removed encumbrance upon dropping items"), Inv->IsEncumbered());
	TestFalse(TEXT("Cleanly removed overburdened upon dropping items"), Inv->IsOverburdened());
	TestNearlyEqual(TEXT("Speed multiplier cleanly returns to 1.0 with no residual offset"), Inv->GetEffectiveMoveSpeedMultiplier(), 1.0, 1e-5);

	return true;
}

/**
 * AC 7 & Core Control Manifest: Decoupled edge-triggered GAS hazard threshold evaluation
 * triggers event only on boundary crossing (hysteresis) without per-frame GAS spam.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryDecoupledGASHazardTest, "Labcraft.Inventory.GAS.DecoupledHazardTriggers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryDecoupledGASHazardTest::RunTest(const FString& Parameters)
{
	ULabcraftInventoryComponent* Inv = NewObject<ULabcraftInventoryComponent>(GetTransientPackage());

	int32 EventBroadcastCount = 0;
	FString LastHazardTag;
	bool bLastActiveState = false;

	Inv->OnHazardThresholdCrossed.AddLambda([&](const FString& Tag, bool bActive, double Value)
	{
		EventBroadcastCount++;
		LastHazardTag = Tag;
		bLastActiveState = bActive;
	});

	const FString ToxicGasTag = TEXT("Hazard.Toxic.ChlorineVapor");
	const double ToxicThresholdPPM = 10.0;

	// 1. Below threshold: no event broadcast
	Inv->EvaluateHazardThreshold(TEXT("CL2"), 5.0, ToxicThresholdPPM, ToxicGasTag);
	TestEqual(TEXT("No event when concentration is below threshold"), EventBroadcastCount, 0);

	// 2. Crossing threshold upward: single edge-triggered event
	Inv->EvaluateHazardThreshold(TEXT("CL2"), 15.0, ToxicThresholdPPM, ToxicGasTag);
	TestEqual(TEXT("Event broadcast exactly once on upward threshold cross"), EventBroadcastCount, 1);
	TestEqual(TEXT("Broadcast tag matches"), LastHazardTag, ToxicGasTag);
	TestTrue(TEXT("Hazard state is active"), bLastActiveState);

	// 3. Repeated evaluations while above threshold: NO delegate spam (decoupled per Control Manifest)
	Inv->EvaluateHazardThreshold(TEXT("CL2"), 18.0, ToxicThresholdPPM, ToxicGasTag);
	Inv->EvaluateHazardThreshold(TEXT("CL2"), 22.0, ToxicThresholdPPM, ToxicGasTag);
	TestEqual(TEXT("Delegate is not spammed while remaining above threshold"), EventBroadcastCount, 1);

	// 4. Dropping below threshold: single edge-triggered deactivation event
	Inv->EvaluateHazardThreshold(TEXT("CL2"), 4.0, ToxicThresholdPPM, ToxicGasTag);
	TestEqual(TEXT("Event broadcast once on downward threshold cross"), EventBroadcastCount, 2);
	TestFalse(TEXT("Hazard state is deactivated"), bLastActiveState);

	// 5. Non-finite values rejected without crashing or firing events
	Inv->EvaluateHazardThreshold(TEXT("CL2"), NAN, ToxicThresholdPPM, ToxicGasTag);
	Inv->EvaluateHazardThreshold(TEXT("CL2"), INFINITY, ToxicThresholdPPM, ToxicGasTag);
	TestEqual(TEXT("Non-finite numbers ignored safely"), EventBroadcastCount, 2);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
