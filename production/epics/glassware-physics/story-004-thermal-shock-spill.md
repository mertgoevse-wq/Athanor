# Story 004: Thermal Shock, Overpressure Bursting & Fracture Spill Integration

> **Epic**: Glassware Physics
> **Status**: Complete
> **Layer**: Core
> **Type**: Integration
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-18

## Context

**GDD**: `design/gdd/glassware-physics.md`
**Requirement**: `TR-glassware-004` (§2.4 Thermal Shock, Overpressure Bursting & Fracture Spills)

**ADR Governing Implementation**: ADR-0002: ASTM E676 Standard Taper Ground-Glass Joint DAG & Fluid Routing
**ADR Decision Summary**: Glassware boundary walls track thermal shock gradients ($\Delta T > 160^\circ\text{C}$) and internal pneumatic pressure ($P_{\text{burst}} > 2.5\,\text{atm}$). Structural failure shatters the actor, disassembles DAG joint children, and dumps chemical inventory into an active environmental spill pool.
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: MEDIUM
**Engine Notes**: Niagara particle bursts for glass fracture must be pooled and uncontained chemical pools should convert to static decal and surface reaction actors rather than expensive multi-body physics debris.

**Control Manifest Rules (Core Layer)**:
- Required: Closed pneumatic circuits identified during joint DFS must track internal gas pressure $P = \frac{n R T}{V}$.
- Required: When internal pressure exceeds structural rating ($P > 2.5\,\text{atm}$) or local thermal gradient across wall exceeds $\Delta T > 160^\circ\text{C}$, trigger vessel catastrophic fracture.
- Required: Catastrophic fracture must instantly release all contained moles (`FChemicalMixture`) into a ground/benchtop spill pool actor (`ASurfaceSpillActor`).
- Forbidden: Never leave orphan joint sockets or physics weld links when an assembly component shatters.
- Guardrail: Fracture event and chemical spill instantiation max 0.1 ms.

---

## Acceptance Criteria

*From GDD `design/gdd/glassware-physics.md` & `ADR-0002`:*

- [x] Closed pneumatic glassware assemblies (lacking open atmosphere vent/vacuum adapter) accumulate pressure under thermal heating ($P = nRT/V$).
- [x] Internal gas pressure exceeding $2.5\,\text{atm}$ causes structural burst, destroying the vessel and triggering an acoustic bang and Niagara shard explosion.
- [x] Rapid temperature shifts exceeding $\Delta T > 160^\circ\text{C}$ (e.g. ice water quench onto heated flask) cause thermal shock shattering.
- [x] Vessel fracture instantly detaches connected joint sockets in the DAG, ungrounding child components.
- [x] All contained chemical reagents are deposited onto the contact substrate as an active `ASurfaceSpillActor`.
- [x] Substrate spill actor evaluates chemical reactivity with the contact material (acid etching on limestone, organic solvent vapor fire risk).

---

## Implementation Notes

- Add `FStructuralIntegrityData` to `AGlasswareItemActor` tracking `MaxPressureAtm`, `CurrentInternalPressureAtm`, `ThermalShockDeltaTCeiling`, and `WallTemperatureC`.
- In `AApparatusAssemblyActor`, handle child socket unlinking and DAG graph re-evaluation when `OnGlasswareFractured` is broadcast.
- Spawn `ASurfaceSpillActor` at impact point passing the full `FChemicalMixture` from the destroyed vessel.

---

## Out of Scope

- ASTM joint initial snapping (handled in Story 001).
- Torricelli laminar pouring (handled in Story 002).
- Non-destructive placement and tipping (handled in Story 003).

---

## Files

- `Source/Labcraft/Public/Glassware/GlasswareItemActor.h`
- `Source/Labcraft/Private/Glassware/GlasswareItemActor.cpp`
- `Source/Labcraft/Public/Environment/SurfaceSpillActor.h`
- `Source/Labcraft/Private/Environment/SurfaceSpillActor.cpp`
- `Source/Labcraft/Private/Tests/GlasswareThermalFailureTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above.*

---

## Test Evidence

**Story Type**: Integration
**Required evidence**:
- Integration: `Source/Labcraft/Private/Tests/GlasswareThermalFailureTest.cpp` — 6 automated integration tests (`FGlasswareClosedPneumaticPressureAccumulationTest`, `FGlasswareOverpressureBurstThresholdTest`, `FGlasswareThermalShockDeltaTThresholdTest`, `FGlasswareFractureDAGDisassemblyAndUngroundingTest`, `FGlasswareFractureSpillDepositionTest`, `FGlasswareSubstrateChemicalReactivityTest`).

**Status**: [x] Verified and Passing

---

## Dependencies

- Depends on: `production/epics/glassware-physics/story-001-astm-joint-dag.md`, `production/epics/glassware-physics/story-003-placement-center-of-mass.md`
- Unlocks: Core layer completion for Glassware Physics
