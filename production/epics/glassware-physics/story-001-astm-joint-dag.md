# Story 001: ASTM Ground-Glass Joint DAG & Assembly Network

> **Epic**: Glassware Physics
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-18

## Context

**GDD**: `design/gdd/glassware-physics.md`
**Requirement**: `TR-glassware-001` (§2.1 ASTM Ground-Glass Joint DAG)

**ADR Governing Implementation**: ADR-0002: ASTM E676 Standard Taper Ground-Glass Joint DAG & Fluid Routing
**ADR Decision Summary**: Multi-piece glassware setups are managed as explicit Directed Acyclic Graph (DAG) networks under `AApparatusAssemblyActor` with 3-color DFS cycle detection and Chaos physics simulation disabling on clamped pieces.
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: MEDIUM
**Engine Notes**: Chaos physics weld components cause jitter with mass discrepancies; assemble via logical DAG parentage instead of physics weld constraints.

**Control Manifest Rules (Core Layer)**:
- Required: Connections are valid if and only if joint size matches and genders are opposite ($Size_A == Size_B$ and $Gender_A \ne Gender_B$).
- Required: Prior to completing joint attachment, `ValidateAssemblyCircuit()` must execute a 3-color DFS search. Cycles are rejected for open drainage, or convert the circuit to `ClosedPneumaticLoop` with overpressure bursting.
- Forbidden: Never use physics constraints (Weld / Ball-and-Socket components) for glassware joints.
- Guardrail: Assembly graph traversal max 0.05 ms per connection/disconnection event.

---

## Acceptance Criteria

*From GDD `design/gdd/glassware-physics.md` & `ADR-0002`:*

- [x] Joint snapping validates ASTM Standard Taper sizing (14/20 and 24/40) and enforces male-to-female gender mating.
- [x] Mismatched joint sizes (e.g. 14/20 male into 24/40 female without adapter) are rejected and return false.
- [x] Attempting to attach a joint that creates a cyclic fluid path triggers 3-color DFS validation; open drainage loops are blocked, while closed circuits are tagged `ClosedPneumaticLoop`.
- [x] Attaching glassware to an assembly or lab stand disables individual Chaos rigid-body physics simulation (`SetSimulatePhysics(false)`).
- [x] Disconnecting a joint detaches the child sub-DAG, restoring physical simulation if the detached sub-assembly is ungrounded.
- [x] Clamping glassware to a stand grounds the assembly root, preventing tipping under gravity.

---

## Implementation Notes

- Implement `FApparatusJointSocket` struct with `JointId`, `TaperSize`, `Gender` (Male/Female), `Transform`, and `ConnectedSocketId`.
- In `AApparatusAssemblyActor`, implement `ValidateAssemblyCircuit()` using White/Grey/Black node marking for DFS cycle detection.
- Proximity halo detection (`IP-01`) should trigger joint snap assist when within 5 cm and 15° alignment.

---

## Out of Scope

- Torricelli liquid drainage rates (handled in Story 002).
- Ground placement and dynamic center of mass (handled in Story 003).

---

## Files

- `Source/Labcraft/Public/Glassware/GlasswareItemActor.h`
- `Source/Labcraft/Private/Glassware/GlasswareItemActor.cpp`
- `Source/Labcraft/Public/Glassware/ApparatusAssemblyActor.h`
- `Source/Labcraft/Private/Glassware/ApparatusAssemblyActor.cpp`
- `Source/Labcraft/Private/Tests/GlasswareJointDAGTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above.*

---

## Test Evidence

**Story Type**: Logic
**Required evidence**:
- Logic: `Source/Labcraft/Private/Tests/GlasswareJointDAGTest.cpp` — waived (advisory) at `qa.level: minimal`.

**Status**: [x] Verified via FGlasswareASTMJointCompatibilityTest, FGlasswareAssemblyCycleDetectionDFSTest, FGlasswareAssemblyPhysicsAndGroundingTest

---

## Dependencies

- Depends on: None (Reaction Engine Foundation is Done)
- Unlocks: `production/epics/glassware-physics/story-002-torricelli-outflow.md`

---

## Completion Notes
**Completed**: 2026-11-18
**Criteria**: 6/6 passing (0 deferred)
**Deviations**: None
**Test Evidence**: `Source/Labcraft/Private/Tests/GlasswareJointDAGTest.cpp`
**Reviewed by**: self, no independent review (Solo mode)
**Same-seed run**: N/A — Non-visual logic and graph traversal story; validated via automation unit tests

## Calls beyond the design
- none beyond the design

