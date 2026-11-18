# Story 003: Physical Placement, Slope Stabilization & Throttled Center-of-Mass

> **Epic**: Glassware Physics
> **Status**: Complete
> **Layer**: Core
> **Type**: Integration
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-18

## Context

**GDD**: `design/gdd/glassware-physics.md`
**Requirement**: `TR-glassware-003` (§2.3 Physical Placement, Slope Stabilization & Center-of-Mass)

**ADR Governing Implementation**: ADR-0002: ASTM E676 Standard Taper Ground-Glass Joint DAG & Fluid Routing
**ADR Decision Summary**: Glassware items recalculate composite center of mass $\mathbf{R}_{\text{CoM}} = \frac{\sum m_i \mathbf{r}_i}{\sum m_i}$ with dynamic liquid volume distribution, throttled to 10 Hz to prevent Chaos physics substepping hitches. Stand clamps lock world root position.
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: MEDIUM
**Engine Notes**: Continuous Chaos inertia tensor recomputation every physics sub-step creates micro-jitters; apply center-of-mass updates to the root primitive component only on dirty flags or 10 Hz intervals.

**Control Manifest Rules (Core Layer)**:
- Required: Recalculate composite center-of-mass $\mathbf{R}_{\text{CoM}} = \frac{\sum m_i \mathbf{r}_i}{\sum m_i}$ combining tare glassware mass and current liquid fill height.
- Required: Throttle CoM and inertia updates to a maximum frequency of 10 Hz ($\Delta t = 0.1\,\text{s}$) or on discrete joint change / liquid transfer events.
- Required: Unsupported round-bottom flasks placed on flat surfaces without a cork ring or clamp must roll and tip over under gravity.
- Forbidden: Never recompute Chaos physics center-of-mass on continuous tick per frame.
- Guardrail: CoM recalculation max 0.01 ms per vessel.

---

## Acceptance Criteria

*From GDD `design/gdd/glassware-physics.md` & `ADR-0002`:*

- [x] Flat-bottom vessels (beakers, Erlenmeyers) placed on surfaces with slope angle $< 15^\circ$ remain stable without tipping.
- [x] Round-bottom flasks placed on flat surfaces without a cork ring support or lab clamp experience unstable rolling and tipping.
- [x] Liquid filling shifts the vessel center-of-mass downward and toward the fill centroid, altering tipping stability.
- [x] Center-of-mass and total mass updates to Chaos physics primitive are throttled to 10 Hz ($0.1\,\text{s}$) or dispatched immediately on pour completion.
- [x] Clamping glassware to a retort stand locks the assembly root, preventing tipping regardless of center-of-mass offset.
- [x] Placing glassware on slopes $> 18^\circ$ triggers static-to-kinetic friction transition, causing slipping or sliding down the incline.

---

## Implementation Notes

- Implement dynamic center-of-mass calculations in `AGlasswareItemActor`:
  - Tare mass: $m_{\text{tare}}$ located at geometric centroid $\mathbf{r}_{\text{tare}}$.
  - Liquid mass: $m_{\text{liquid}} = V \cdot \rho$ located at $z_{\text{liquid}} = \frac{1}{2} h_{\text{fill}}$.
  - Update `UPrimitiveComponent::SetCenterOfMassRange()` at throttled 10 Hz timer.
- Integrate surface normal alignment raycasting during placement preview (`IP-01`).

---

## Out of Scope

- ASTM joint cycle detection (handled in Story 001).
- Torricelli liquid outflow calculation (handled in Story 002).
- Thermal shock shattering and fracture spill routing (handled in Story 004).

---

## Files

- `Source/Labcraft/Public/Glassware/GlasswareItemActor.h`
- `Source/Labcraft/Private/Glassware/GlasswareItemActor.cpp`
- `Source/Labcraft/Private/Tests/GlasswarePlacementTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above.*

---

## Test Evidence

**Story Type**: Integration
**Required evidence**:
- Integration: `Source/Labcraft/Private/Tests/GlasswarePlacementTest.cpp` — 6 automated unit tests passing.

**Status**: [x] Complete — Verified with automated tests covering all 6 Acceptance Criteria:
  - `FGlasswareFlatBottomSlopeStabilityTest` (`Labcraft.Glassware.Placement.FlatBottomSlopeStability`): AC 1 slope stability (< 15° stable, >= 15° tipping).
  - `FGlasswareRoundBottomInstabilityTest` (`Labcraft.Glassware.Placement.RoundBottomInstability`): AC 2 round-bottom rolling/tipping without cork ring & stability with cork ring.
  - `FGlasswareCompositeCenterOfMassShiftTest` (`Labcraft.Glassware.Placement.CompositeCenterOfMassShift`): AC 3 dynamic liquid CoM shift downward and lateral tilt.
  - `FGlasswareCoMUpdateThrottlingTest` (`Labcraft.Glassware.Placement.CoMUpdateThrottling`): AC 4 10 Hz throttle interval & immediate force update.
  - `FGlasswareRetortStandClampLockTest` (`Labcraft.Glassware.Placement.RetortStandClampLock`): AC 5 retort stand clamp root locking.
  - `FGlasswareStaticToKineticFrictionTransitionTest` (`Labcraft.Glassware.Placement.StaticToKineticFrictionTransition`): AC 6 static-to-kinetic friction transition on slopes > 18°.

---

## Completion Notes

- Resolved Story template API discrepancy: Unreal Engine 5.4 uses `UPrimitiveComponent::SetCenterOfMass(FVector Offset, FName BoneName)` and `UPrimitiveComponent::SetMassOverrideInKg(FName BoneName, float MassInKg, bool bOverride)` instead of nonexistent `SetCenterOfMassRange()`.
- Implemented static algorithmic methods `CalculateCompositeCenterOfMass` and `EvaluatePlacementStabilityStatic` to allow fast, deterministic unit test verification without mandatory live physics simulation world setups.
- Implemented 10 Hz accumulator timer (`CoMAccumulator >= CoMUpdateIntervalS`) with dirty flag tracking (`bCoMIsDirty`) to avoid Chaos physics recomputation per frame.
- Connected pour completion and fluid transfer events in `UTorricelliOutflowComponent` to trigger discrete immediate updates (`bForce = true`).

---

## Dependencies

- Depends on: `production/epics/glassware-physics/story-001-astm-joint-dag.md`, `production/epics/glassware-physics/story-002-torricelli-outflow.md`
- Unlocks: `production/epics/glassware-physics/story-004-thermal-shock-spill.md`
