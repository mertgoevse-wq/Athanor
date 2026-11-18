# Epic: Inventory System

> **Layer**: Core
> **GDD**: design/gdd/inventory-system.md
> **Architecture Module**: Labcraft
> **Status**: Complete
> **Stories**: 4 stories

## Overview

Dual-resource inventory management reconciling discrete integer equipment slots (10 to 40 slots with backpack upgrades) with continuous thermodynamic molar mixtures. Implements atomic two-phase chemical reservations, temperature-dependent dynamic volume expansion checks, double-precision stoichiometry, and decoupled Gameplay Ability System (GAS) hazard triggers.

## Governing ADRs

| ADR | Decision Summary | Engine Risk |
|-----|------------------|-------------|
| ADR-0003: Dual-Resource Inventory & Continuous Molar Accounting | Strict two-tier resource separation with atomic reservation/commit protocol (FChemicalTransferReservation) and double-precision molar tracking | LOW |

## Scope

- Tier 1 discrete inventory grid (10–40 slots) for glassware, reagents bottles, tools, and accessories
- Tier 2 continuous thermodynamic chemical mixture tracking (`FChemicalMixture`) within active vessels
- Atomic two-phase reagent transfers (`ReserveChemicalTransfer` -> `CommitChemicalTransfer` / `RollbackChemicalTransfer`)
- Dynamic liquid density and temperature-dependent thermal expansion accounting ($V(T) = \frac{m}{\rho(T)}$)
- Container overfill safety checks and discrete Gameplay Effect event broadcasting on IDLH hazard threshold crossing

## Definition of Done

- Every story implemented, reviewed and closed with `/story-done`
- Every acceptance criterion of design/gdd/inventory-system.md verified
- Logic and Integration stories have passing tests in the test root (`Source/Labcraft/Private/Tests/`)
- Visual/Feel and UI stories have retained screenshots in `production/qa/evidence/`

## Stories

| # | Story | Type | Status | ADR |
|---|-------|------|--------|-----|
| 001 | [Discrete Equipment Slot Grid, Capacity Profiles & Equipment States](story-001-discrete-grid-equipment-slots.md) | Logic | Complete | ADR-0003 |
| 002 | [Continuous Density Math, Thermal Expansion & Volume Displacement](story-002-continuous-density-thermal-volume.md) | Logic | Complete | ADR-0003 |
| 003 | [Two-Phase Transactional Reagent Transfers & Reaction Integration](story-003-two-phase-reagent-transfers.md) | Integration | Complete | ADR-0003 |
| 004 | [Dual-Resource Persistence, Encumbrance & Decoupled GAS Hazard Triggers](story-004-persistence-encumbrance-gas.md) | Integration | Complete | ADR-0003 |
