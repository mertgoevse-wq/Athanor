# Epic: Glassware Physics

> **Layer**: Core
> **GDD**: design/gdd/glassware-physics.md
> **Architecture Module**: Labcraft
> **Status**: Ready
> **Stories**: 4 stories

## Overview

Physical placement, slope resting, Torricelli fluid outflow, dynamic center-of-mass shifts, and modular ASTM E676 standard taper ground-glass joint DAG network architecture. Manages apparatus assembly, vapor loop tracing, coolant circuit routing, and catastrophic overpressure bursting under physical constraints.

## Governing ADRs

| ADR | Decision Summary | Engine Risk |
|-----|------------------|-------------|
| ADR-0002: ASTM E676 Standard Taper Ground-Glass Joint DAG & Fluid Routing | Explicit Directed Acyclic Graph under AApparatusAssemblyActor with 3-color DFS cycle detection and 10 Hz throttled composite CoM | MEDIUM |

## Scope

- Modular ASTM Standard Taper ground-glass joint snapping (14/20, 24/40) with size and opposite gender matching (`IP-01`)
- 3-color DFS cycle validation rejecting physical fluid loops or tagging closed pneumatic pressure systems
- Chaos physics simulation disabling on clamped child glassware with 10 Hz aggregate center-of-mass updates
- Torricelli fluid outflow calculation ($Q = C_d A_{\text{exit}} \sqrt{2gh_{\text{eff}}}$) and analog pour tilt handling (`IP-02`)
- Surface spill processing and substrate chemical corrosion reactions

## Definition of Done

- Every story implemented, reviewed and closed with `/story-done`
- Every acceptance criterion of design/gdd/glassware-physics.md verified
- Logic and Integration stories have passing tests in the test root (`Source/Labcraft/Private/Tests/`)
- Visual/Feel and UI stories have retained screenshots in `production/qa/evidence/`

## Stories

| # | Story | Type | Status | ADR |
|---|-------|------|--------|-----|
| 001 | [ASTM Ground-Glass Joint DAG & Assembly Network](story-001-astm-joint-dag.md) | Logic | Complete | ADR-0002 |
| 002 | [Torricelli Fluid Outflow & Analog Pouring Dynamics](story-002-torricelli-outflow.md) | Logic | Complete | ADR-0002 |
| 003 | [Physical Placement, Slope Stabilization & Throttled Center-of-Mass](story-003-placement-center-of-mass.md) | Integration | Complete | ADR-0002 |
| 004 | [Thermal Shock, Overpressure Bursting & Fracture Spill Integration](story-004-thermal-shock-spill.md) | Integration | Complete | ADR-0002 |

