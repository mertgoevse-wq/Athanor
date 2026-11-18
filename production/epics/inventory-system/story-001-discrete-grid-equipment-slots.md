# Story 001: Discrete Equipment Slot Grid, Capacity Profiles & Equipment States

> **Epic**: Inventory System
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-18

## Context

**GDD**: `design/gdd/inventory-system.md`
**Requirement**: `TR-inventory-001` (§1.2 Equipment Slots vs Chemical Mass), `TR-inventory-004` (§1.1 Capacity and Slots), `TR-inventory-006` (§1.4 Equipment States)

**ADR Governing Implementation**: ADR-0003: Dual-Resource Inventory & Continuous Molar Accounting
**ADR Decision Summary**: Tier 1 discrete integer inventory grid (10–40 slots scaling with Dexterity and equipment tier). Glassware, burners, and instruments occupy integer slots; chemical contents consume zero equipment slots but contribute carried mass. Equipment states (`Location`, `Integrity`, `Contamination`) govern transfer, repair, and operational eligibility.
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Pure C++ component architecture under `ULabcraftInventoryComponent`; integer slot allocations validated against capacity profiles.

**Control Manifest Rules (Core Layer)**:
- Required: Discrete equipment slots must be validated atomically before item placement; partial slot acceptance is forbidden.
- Required: Equipment states (`Location: Stored|Equipped|Installed|InUse`, `Integrity: Operational|Damaged|Broken`, `Contamination: Clean|Contaminated`) must be enforced on all transfer and equip actions.
- Guardrail: Slot allocation and capacity recalculations max 0.05 ms per transaction.

---

## Acceptance Criteria

*From GDD `design/gdd/inventory-system.md` & `ADR-0003`:*

- [x] An inventory with two free equipment slots accepts two one-slot items, updating remaining slots to zero.
- [x] A full equipment inventory rejects additional one-slot items, leaving contents and mass unchanged.
- [x] An inventory with one free slot rejects a multi-slot item (e.g. 2-slot heating mantle) without partial placement.
- [x] Stored chemical reagents contribute zero equipment slot consumption ($S_{\text{used}} = \sum q_i s_i$).
- [x] Carried mass accounting includes equipment tare mass, stored container displacement mass, and chemical lot mass ($M_{\text{total}} = M_{\text{equip}} + M_{\text{containers}} + M_{\text{chemicals}}$).
- [x] Reducing a capacity profile below current usage flags the inventory as over-capacity while preserving existing contents without auto-discard.
- [x] An over-capacity inventory rejects inbound load-increasing operations while permitting outbound drops and transfers.
- [x] Equipment state transitions strictly enforce state rules: `Operational` equipment can be `Equipped`, `Broken` equipment rejects use, `Damaged` equipment requires explicit damaged-operation allowance, and `Contaminated` equipment rejects use until cleaned.
- [x] Equipment in `InUse` state rejects transfer, stacking, repair, or discard attempts.

---

## Implementation Notes

- Create `ULabcraftInventoryComponent` managing `FCapacityProfile` and `TArray<FInventorySlot>`.
- Define `EEquipmentLocationState`, `EEquipmentIntegrityState`, and `EEquipmentContaminationState` enums.
- Implement `CalculateCarriedMass()` summing all three resource categories.
- Implement `TryAddEquipmentItem()` and `TryRemoveEquipmentItem()` with atomic failure rollbacks.

---

## Out of Scope

- Continuous chemical density and thermal volume expansion (handled in Story 002).
- Two-phase reaction transfer reservations (handled in Story 003).
- Save/load serialization and Gameplay Ability System encumbrance debuffs (handled in Story 004).

---

## Files

- `Source/Labcraft/Public/Inventory/LabcraftInventoryComponent.h`
- `Source/Labcraft/Private/Inventory/LabcraftInventoryComponent.cpp`
- `Source/Labcraft/Private/Tests/InventoryGridCapacityTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above.*

---

## Test Evidence

**Story Type**: Logic
**Required evidence**:
- Logic: `Source/Labcraft/Private/Tests/InventoryGridCapacityTest.cpp` — verified and passing.

**Status**: [x] Verified and Passing
