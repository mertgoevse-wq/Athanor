# Story 003: Two-Phase Transactional Reagent Transfers & Reaction Integration

> **Epic**: Inventory System
> **Status**: Ready
> **Layer**: Core
> **Type**: Integration
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-18

## Context

**GDD**: `design/gdd/inventory-system.md`
**Requirement**: `TR-inventory-002` (§2.1 Two-Phase Reaction Reservation), `TR-inventory-007` (§1.5 Reaction Integration), `TR-inventory-008` (§1.6 Transfer and Discard)

**ADR Governing Implementation**: ADR-0003: Dual-Resource Inventory & Continuous Molar Accounting
**ADR Decision Summary**: Atomic two-phase reservation protocol (`FChemicalTransferReservation`, `ReserveChemicalTransfer`, `CommitChemicalTransfer`, `RollbackChemicalTransfer`). All reagent transfers between containers or between inventory lots and reaction apparatus lock requested moles during phase 1; phase 2a commits actual consumption while phase 2b cleanly rolls back unconsumed reagents on cancellation, container fracture, or interruption.
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Transaction tokens use GUIDs (`FGuid TransactionID`); duplicate commits or rollbacks with identical transaction tokens must be strictly idempotent.

**Control Manifest Rules (Core Layer)**:
- Required: All chemical transfer between inventory containers and apparatus must use two-phase reservation tokens; direct deduction without reservation is forbidden.
- Required: Hazardous, regulated, unique, or quest-bound chemical excess must never be auto-discarded.
- Guardrail: Transaction reservation, commit, or rollback max 0.1 ms.

---

## Acceptance Criteria

*From GDD `design/gdd/inventory-system.md` & `ADR-0003`:*

- [ ] Reserving chemical transfer locks requested moles under a unique `FGuid` reservation token, verifying source availability and target volume capacity.
- [ ] Multiple concurrent reservations on a single source vessel correctly track remaining unreserved moles, rejecting overdraft requests.
- [ ] On reaction commit, only actually consumed quantities are deducted from source inventory; duplicate commit calls with the same token are idempotent.
- [ ] On reaction cancellation or interruption, unconsumed reserved quantities are released back to source inventory with zero molar loss.
- [ ] When reaction output overflows vessel volume and a compatible waste container is connected, excess output is routed to waste without corrupting accepted inventory.
- [ ] When uncontained non-hazardous excess is marked `AllowLoss` and no waste capacity exists, uncontained excess is discarded and reported.
- [ ] When hazardous, regulated, quest-bound, or `NeverDiscard` reagents cannot fit into available storage, auto-discard is blocked and reagents remain safely locked in the source apparatus.
- [ ] Cross-lab / cross-container transfers reserve destination volume and slot capacity before deducting from source; destination failure rolls back both sides atomically.

---

## Implementation Notes

- Define `FChemicalTransferReservation` structure in `ChemicalTransferTransaction.h`.
- Add transaction API to `ULabcraftInventoryComponent`:
  - `FChemicalTransferReservation ReserveChemicalTransfer(AGlasswareItemActor* Source, AGlasswareItemActor* Target, const TMap<FString, double>& Moles)`
  - `bool CommitChemicalTransfer(const FChemicalTransferReservation& Reservation, double ConsumedFraction = 1.0)`
  - `void RollbackChemicalTransfer(const FChemicalTransferReservation& Reservation)`
- Connect transfer transactions with `AApparatusAssemblyActor` and `APrimitiveChemistryBedActor`.

---

## Out of Scope

- Discrete slot UI rendering (handled in Presentation layer).
- Dynamic thermal density formulas (handled in Story 002).
- Save/load serialization of active transaction tokens (handled in Story 004).

---

## Files

- `Source/Labcraft/Public/Inventory/ChemicalTransferTransaction.h`
- `Source/Labcraft/Private/Inventory/ChemicalTransferTransaction.cpp`
- `Source/Labcraft/Public/Inventory/LabcraftInventoryComponent.h`
- `Source/Labcraft/Private/Inventory/LabcraftInventoryComponent.cpp`
- `Source/Labcraft/Private/Tests/ChemicalTransferTransactionTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above.*

---

## Test Evidence

**Story Type**: Integration
**Required evidence**:
- Integration: `Source/Labcraft/Private/Tests/ChemicalTransferTransactionTest.cpp` — waived (advisory) at `qa.level: minimal`.

**Status**: [ ] Not yet created
