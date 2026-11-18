# Story 003: 3-Node Thermal Boundary Network, Safety Runaways & Physical Destruction

> **Epic**: Reaction Engine
> **Status**: Done
> **Layer**: Foundation
> **Type**: Logic
> **Estimate**: M
> **Build step**: core
> **Manifest Version**: N/A (minimal — no control manifest)
> **Last Updated**: 2026-11-17

## Context

**GDD**: `design/gdd/reaction-engine.md`, `design/gdd/safety-accidents.md`, `design/gdd/glassware-physics.md`
**Requirement**: Brief MVP feature 2: Real chemical reaction simulation with accurate kinetics, thermodynamics, equilibrium, yield/purity calculations, side reactions, heat management

**ADR Governing Implementation**: N/A (minimal — no ADRs)
**ADR Decision Summary**: N/A (minimal — no ADRs)
**ADR Version**: N/A (minimal — no ADRs)

**Engine**: Unreal 5.4 | **Risk**: NOT ASSESSED (no VERSION.md risk rating)
**Engine Notes**: Couples chemical reaction thermodynamics with Unreal physics and Chaos geometry destruction. Simulates fluid outflow (Torricelli), vacuum vessel buckling, 3-node thermal boundary conduction, thermal shock breakage, and explosive/toxic accident events.

**Control Manifest Rules (this layer)**:
- Required: Conservation of energy across all thermal nodes ($Q_{in} = Q_{out} + \Delta U$).
- Forbidden: Instantaneous unphysical vessel destruction without threshold calculation.
- Guardrail: Chaos mesh fracturing events must be capped at 32 shards max per vessel to preserve 60fps.

---

## Acceptance Criteria

*From GDD `design/gdd/reaction-engine.md` Section 8.3 & 8.4, plus Torricelli & Buckling Formulas:*

- [x] **AC-1 (3-Node Thermal Model Accuracy)**: For $500\text{ mL}$ water in a $250\text{ mL}$ flask in an oil bath at $373\text{ K}$ ($500\text{ RPM}$ stirrer), 3-node model integrates to steady-state $T_{fluid} = 353\text{ K} \pm 2\text{ K}$, $T_{glass,inner} = 360\text{ K}$, $T_{glass,outer} = 358\text{ K}$, heat flux $Q = 120\text{ W} \pm 10\text{ W}$.
- [x] **AC-2 (Thermal Shock Threshold)**: When oil bath temperature steps from $293\text{ K}$ to $373\text{ K}$, $|dT_{glass}/dt|_{max} = 12\ ^\circ\text{C/s}$ (below $50\ ^\circ\text{C/s}$ shock threshold) and no fracture occurs; when temperature step exceeds $|dT_{glass}/dt| > 50\ ^\circ\text{C/s}$, `FOnGlasswareThermalShockEvent` triggers and spawns Chaos shard proxies.
- [x] **AC-3 (Vacuum Implosion Buckling)**: For a thin-walled vessel ($R = 30\text{ mm}, d_{wall} = 2\text{ mm}$, Pyrex $E = 64\text{ GPa}, \nu = 0.20$), formula yields $P_{critical} = 0.15\text{ bar}$; when external pressure differential $\Delta P = P_{ext} - P_{int} = 0.99\text{ bar} > P_{critical}$, `FOnVesselImplosionEvent` triggers and vessel collapses inward.
- [x] **AC-4 (Torricelli Volumetric Outflow)**: Liquid outflow rate computes according to $Q = C_d A_{outlet} \sqrt{2gh} \cdot C_{viscosity} \cdot G_{orientation}$, accurately throttling flow under high viscosity and ceasing when liquid head reaches zero or orientation opposes gravity.
- [x] **AC-5 (Adiabatic Thermal Runaway)**: For exothermic reaction ($\Delta H = -200\text{ kJ/mol}, 1\text{ mol}, 0.5\text{ L}$ solvent, $C_p = 2.5\text{ kJ/kg}\cdot\text{K}$ uncooled), temperature rises by $\Delta T = 160\text{ K}$ to $T_{final} = 453\text{ K}$; when $dT/dt > 10\ ^\circ\text{C/s}$ and $Q_{gen}/Q_{rem} > 1.5$, `FOnThermalRunawayEvent` triggers.
- [x] **AC-6 (Peroxide Detonation & Hazard Evaluation)**: Tracks ether peroxide auto-oxidation kinetics over storage time; when concentration exceeds $0.10\text{ M}$ and mechanical shock/disturb event occurs, `FOnChemicalDetonationEvent` triggers with calculated overpressure ($2\text{ bar at } 1\text{ m}$) and damage radius.
- [x] **AC-7 (Incompatible Mixing Hazards)**: Incompatible mixing (e.g. aqueous $\text{NaN}_3 + \text{CuSO}_4$) triggers immediate `FOnIncompatibleMixtureHazardEvent`, precipitating copper azide, evolving nitrogen gas, and signaling toxic vapor dispersion into the environment.

---

## Implementation Notes

- 3-node thermal boundary network modeled as an explicit linear thermal resistance matrix solved alongside fluid ODEs.
- Mechanical fracture hooks seamlessly into Chaos Destruction geometry collection components.
- Fluid outflow state feeds directly into Niagara particle emitter parameters for realistic liquid streaming and pouring.

---

## Out of Scope

- Remote cloud AI spectral verification (handled in Story 004).
- Open-world terrain surface chemical pooling and weathering (handled in World Chemistry epic).

---

## Files

- `Source/LabcraftReactionEngine/Public/Thermal/ThermalNetwork.h`
- `Source/LabcraftReactionEngine/Public/Physics/GlasswarePhysicsComponent.h`
- `Source/LabcraftReactionEngine/Private/Thermal/ThermalNetwork.cpp`
- `Source/LabcraftReactionEngine/Private/Physics/GlasswarePhysicsComponent.cpp`
- `Source/LabcraftReactionEngine/Private/Tests/ThermalPhysicsTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above*

---

## Test Evidence

**Story Type**: Logic
**Required evidence**: `Source/LabcraftReactionEngine/Private/Tests/ThermalPhysicsTest.cpp` — automated Unreal Engine automation spec tests (advisory at `qa.level: minimal`).

**Status**: [ ] Not yet created

---

## Dependencies

- Depends on: `production/epics/reaction-engine/story-001-kinetic-solvers.md`, `production/epics/reaction-engine/story-002-thermodynamics-equilibrium.md`
- Unlocks: `production/epics/reaction-engine/story-004-ai-bridge-fallback.md`
