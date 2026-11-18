# Story 004: Dual-Resource Persistence, Encumbrance & Decoupled GAS Hazard Triggers

> **Epic**: Inventory System
> **Status**: Ready
> **Layer**: Core
> **Type**: Integration
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-18

## Context

**GDD**: `design/gdd/inventory-system.md`
**Requirement**: `TR-inventory-009` (§1.7 Persistence and cross-lab transfer)

**ADR Governing Implementation**: ADR-0003: Dual-Resource Inventory & Continuous Molar Accounting
**ADR Decision Summary**: Decouple high-frequency chemical mass and volume changes from the Gameplay Ability System (GAS). Character attributes (`CurrentHealth`, `CurrentStamina`, `Dexterity`, `ScientificHonor`) derive from `UAttributeSet`. Inventory mass exceeding carrying capacity applies encumbrance gameplay effects. Discrete saving and loading serializes split chemical lots, container links, and quarantine states.
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Gameplay Ability System `UAbilitySystemComponent` integration for discrete status effects; binary/JSON archive serialization for inventory persistence.

**Control Manifest Rules (Core Layer)**:
- Required: High-frequency chemical kinetics must never broadcast GAS Gameplay Effects per frame; status effects must trigger only on crossing threshold concentrations (e.g. $C_{\text{vapor}} > \text{IDLH}$) or mass encumbrance boundaries.
- Required: Serialization must retain stable lot IDs, transaction tokens, and quarantine flags for unknown or corrupt property records.
- Guardrail: Full inventory serialization and deserialization max 5.0 ms.

---

## Acceptance Criteria

*From GDD `design/gdd/inventory-system.md` & `ADR-0003`:*

- [ ] Inventory serialization saves stable item/lot IDs, discrete equipment slots, continuous chemical molar quantities, container links, and capacity profiles.
- [ ] Inventory deserialization restores exact molar numbers, mass totals, equipment states, and ordering deterministically.
- [ ] Active transaction reservations serialize sufficient token state to allow exact single commit or rollback resolution after game load.
- [ ] Corrupt or unknown records (missing density without mass, invalid IDs) are isolated into a quarantine state rather than discarded or made usable.
- [ ] Calculating inventory total mass against player carrying capacity triggers `GE_Encumbrance` on `UAbilitySystemComponent` when $M_{\text{total}} > M_{\text{carry_limit}}$, reducing movement speed by configured percent ($35\%$).
- [ ] Dropping or transferring items below $M_{\text{carry_limit}}$ cleanly removes `GE_Encumbrance` without leftover attribute offsets.
- [ ] Non-finite numbers (NaN, infinity) or numeric overflows in mass or volume trigger atomic transaction rejection and error logging without corrupting saved records.

---

## Implementation Notes

- Create `FInventorySaveData` struct with `TArray<FInventorySlotSaveData>` and `TArray<FChemicalLotSaveData>`.
- Implement `SaveInventoryToArchive` and `LoadInventoryFromArchive`.
- Implement encumbrance threshold listener checking `M_total` against `BaseCarryMassKg + (Tier * TierMassIncrementKg)`.
- Connect to `ULabcraftCharacterAttributes` to apply/remove encumbrance status effects.

---

## Out of Scope

- Equipment slot placement and state transitions (handled in Story 001).
- Dynamic thermal expansion formulas (handled in Story 002).
- Two-phase transaction commit logic (handled in Story 003).

---

## Files

- `Source/Labcraft/Public/Inventory/InventorySaveInterface.h`
- `Source/Labcraft/Private/Inventory/InventorySaveInterface.cpp`
- `Source/Labcraft/Public/Inventory/LabcraftInventoryComponent.h`
- `Source/Labcraft/Private/Inventory/LabcraftInventoryComponent.cpp`
- `Source/Labcraft/Private/Tests/InventoryPersistenceEncumbranceTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above.*

---

## Test Evidence

**Story Type**: Integration
**Required evidence**:
- Integration: `Source/Labcraft/Private/Tests/InventoryPersistenceEncumbranceTest.cpp` — waived (advisory) at `qa.level: minimal`.

**Status**: [ ] Not yet created
