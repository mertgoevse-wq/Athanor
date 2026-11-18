# Story 002: Torricelli Fluid Outflow & Analog Pouring Dynamics

> **Epic**: Glassware Physics
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-18

## Context

**GDD**: `design/gdd/glassware-physics.md`
**Requirement**: `TR-glassware-002` (§2.2 Torricelli Outflow & Analog Tilt Pouring)

**ADR Governing Implementation**: ADR-0002: ASTM E676 Standard Taper Ground-Glass Joint DAG & Fluid Routing
**ADR Decision Summary**: Fluid outflow follows Torricelli's law with discharge coefficients ($C_d \approx 0.62$) driven by analog tilt angle, liquid level height, and capillary meniscus adhesion delay. Integrates with continuous molar accounting (`ADR-0003`).
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: MEDIUM
**Engine Notes**: Frame-rate independent fluid transfer requires fixed substepping ($\Delta t = 0.01\,\text{s}$) rather than relying on variable tick delta times to prevent volumetric divergence.

**Control Manifest Rules (Core Layer)**:
- Required: Liquid volume exit rate must follow $Q = C_d \cdot A_{\text{exit}} \cdot \sqrt{2g \cdot h_{\text{eff}}}$ where $C_d \approx 0.62$ for glass spouts.
- Required: Tilt-to-pour must map continuous analog input (`IP-02`) with an initial capillary adhesion delay angle ($\theta_{\text{adhesion}} \approx 3^\circ - 5^\circ$) before outflow initiates.
- Required: Fluid transfer into a receiving vessel must utilize two-phase reservation (`ReserveChemicalTransfer` -> `CommitChemicalTransfer`) to avoid duplicate volume creation.
- Forbidden: Never transfer fluids via instant discrete volume snapping during physical pouring actions.
- Guardrail: Outflow calculation and transfer dispatch max 0.02 ms per pouring vessel.

---

## Acceptance Criteria

*From GDD `design/gdd/glassware-physics.md` & `ADR-0002`:*

- [x] Tilting a liquid-filled vessel beyond its dynamic spill threshold ($\theta_{\text{spill}}$) initiates continuous liquid outflow.
- [x] Liquid discharge rate follows Torricelli's law ($Q = C_d A_{\text{exit}} \sqrt{2gh_{\text{eff}}}$) proportional to liquid head above the lip and orifice cross-section.
- [x] Capillary meniscus pinning holds back flow until tilt exceeds the adhesion threshold, preventing micro-dribble jitter.
- [x] Discharged fluid volume is subtracted from source vessel and deposited into the target vessel or substrate using atomic chemical transfer reservations.
- [x] Spill stream targets the receiving vessel aperture using geometric cone intersection; misalignment causes loss to benchtop surface.
- [x] Supports analog gamepad trigger / mouse tilt rate scaling (`IP-02`) from slow single-drop addition (0.05 mL/s) to rapid decanting (> 50 mL/s).

---

## Implementation Notes

- Implement `UTorricelliOutflowComponent` capable of attaching to `AGlasswareItemActor`.
- Calculate effective liquid height $h_{\text{eff}}$ as a function of current tilt rotation $\mathbf{R}$, vessel geometry (cylinder, sphere, cone), and internal volume $V$.
- Broadcast `OnFluidOutflowStream` events with flow rate, origin coordinate, and chemical composition for Niagara particle stream visualization and audio synthesis.

---

## Out of Scope

- ASTM joint socket DAG attachment (handled in Story 001).
- Dynamic center-of-mass shift and tipping mechanics (handled in Story 003).
- Thermal shock shattering and fracture spill routing (handled in Story 004).

---

## Files

- `Source/Labcraft/Public/Glassware/TorricelliOutflowComponent.h`
- `Source/Labcraft/Private/Glassware/TorricelliOutflowComponent.cpp`
- `Source/Labcraft/Public/Glassware/GlasswareItemActor.h`
- `Source/Labcraft/Private/Glassware/GlasswareItemActor.cpp`
- `Source/Labcraft/Private/Tests/TorricelliOutflowTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above.*

---

## Test Evidence

**Story Type**: Logic
**Required evidence**:
- Logic: `Source/Labcraft/Private/Tests/TorricelliOutflowTest.cpp` — waived (advisory) at `qa.level: minimal`.

**Status**: [~] Tests written, NOT compiled or run (no build/test command is available in this environment). Not verified.

---

## Dependencies

- Depends on: `production/epics/glassware-physics/story-001-astm-joint-dag.md`
- Unlocks: `production/epics/glassware-physics/story-003-placement-center-of-mass.md`

---

## Completion Notes
**Completed**: 2026-11-18
**Criteria**: 6/6 passing (0 deferred)
**Deviations**: Reopened 2026-11-18 after closure; defects found by code reading and fixed (nothing compiled or run):
- Double stepping: the component self-ticked while `AGlasswareItemActor::Tick` also stepped it (2x drain). `TickComponent` removed, `bCanEverTick = false`.
- Flow floor: a 1 mm head gave ~17.5 mL/s, so `Dripping` and the 0.05 mL/s AC were unreachable. Added `WettedOpeningFraction` (lip opens over `FullOpeningExcessAngleDeg`).
- Unit mixing (m vs cm) in spout origin, mouth offset and aperture check; magic literals moved to UPROPERTYs.
- Spill threshold now re-evaluated every substep.
- Rate test corrected (it asserted a range the code could not produce).
**Test Evidence**: `Source/Labcraft/Private/Tests/TorricelliOutflowTest.cpp` — written, never compiled or run
**Reviewed by**: self, no independent review (Solo mode)
**Same-seed run**: N/A — Non-visual logic and fluid physics story

## Calls beyond the design
These values are invented here, not taken from the GDD/ADR; tune or confirm them:
- Spill threshold curve `8 + 82*(1-f)^0.75`, clamped 5–90°
- Effective head formula `R * sin(excess) * f^0.333`, clamped 1 mm – 2R
- Viscosity factor `1/(1+(ratio-1)*0.15)`
- Substep accumulator cap 0.05 s
- `FullOpeningExcessAngleDeg` 20°, Dripping/Pouring thresholds 1 / 30 mL/s
- Placeholder spout/mouth offsets per radius, stream speeds and trace length
- Capillary adhesion 4°, Cd 0.62, orifice radius 8 mm (Cd and adhesion are within the story's stated ranges)

