# Glassware Physics

> **Status:** Approved and written
> **Last Updated:** 2026-11-17
> **Implements Pillars:** Scientific authenticity, Performance, Determinism

## Summary

Glassware physics governs ~200 glassware assets with deterministic breakage, thermal shock, vacuum implosion, and liquid behaviour. The liquid simulation uses an authoritative scalar model (`FLiquidVolume`) rather than full SPH, keeping it cheap and replay-deterministic. Chaos Physics handles only the visual/interaction layer — rigid-body fragments, Geometry Collections for fracture, and vessel kinematics. Gameplay-affecting simulation uses a fixed tick, stable event ordering, fixed seeds, and Chaos `Deterministic` mode. Cross-links target `reaction-engine.md`, `inventory-system.md`, `world-chemistry.md`, and `safety-accidents.md`.

> **Quick reference** — Layer: `Foundation` · Priority: `MVP+1` · Key deps: `Reaction engine`, `Inventory`, `World chemistry`, `Safety & accidents`

## Overview

The system covers approximately 200 glassware assets split into categories: basic equipment (Erlenmeyer, beakers, pipettes, etc.), distillation (Vigreux columns, condensers, Claisen, Kugelrohr, Kurzweg), reaction apparatus (Schlenk line, pressure reactors, microwave reactors, photoreactors, flow reactors, calorimeters), and separation equipment (separating funnels, Soxhlet, chromatography columns, centrifugation tubes). Each asset carries `FLiquidVolume { VolumeL, MassKg, CompositionId, TemperatureC, FillFraction }`. The model is authoritative in C++ and transferred atomically on fracture.

## Player Fantasy

- **Tactile Material Authenticity:** Experience the tangible weight, fragile resonance, and optical clarity of real borosilicate 3.3 laboratory apparatus—from heavy vacuum desiccation chambers to delicate micro-capillaries.
- **Mastery of Complex Assemblies:** Assemble intricate multi-neck distillation rigs, Vigreux columns, and Schlenk lines with airtight ground-glass joints, managing clamping pressure and thermal expansion.
- **Physical Consequence & Danger:** Handle volatile mixtures with genuine care, knowing that a sudden temperature differential or dropped flask will physically shatter into realistic Chaos fragments, instantly dumping chemicals onto the bench.

## Detailed Rules

### Liquid Simulation Model

1. Every glassware instance carries a `FLiquidVolume` struct that is the authoritative state of the liquid it contains. This is deterministic: given the same initial state and the same simulation tick, the outcome is identical.
2. Full SPH or particle-based liquid simulation is not used. Instead, volume and mass are conserved through scalar formulas. This keeps the simulation cheap and deterministic while remaining chemically credible.
3. The `FillFraction` field is `VolumeL / V_capacityL`, clamped to `[0, 1]`.

### Fracture and Breakage

1. Fracture is evaluated per the `P_break` formula (see §5). When breakage occurs, the glassware is replaced by a `GeometryCollection` of rigid-body fragments.
2. On fracture, the contained liquid is transferred atomically: the entire `MassKg` and `CompositionId` move to the largest surviving fragment's `FLiquidVolume`, or to the world-spill system if no fragment can hold it.
3. Hazardous liquid can never disappear. If the liquid cannot be placed in any fragment, it is automatically routed to the `world-chemistry.md` spill system.
4. Non-hazardous liquid may be lost if no fragment can hold it, but this is logged and reported to the player.

### Thermal Shock

1. Thermal shock is evaluated per the `ΔT_limit` formula. If a vessel at temperature `T1` receives contents at temperature `T2`, and `|T1 − T2| > ΔT_limit`, the glass may fracture.
2. `ΔT_limit = ΔT_material × C_thickness × C_condition`, where `ΔT_material` is the glass type's intrinsic limit, `C_thickness` scales with wall thickness, and `C_condition` accounts for surface defects, previous thermal cycles, and stored stress.

### Pressure Vessels

1. Pressure vessels use the `P_allow,d` formula for the maximum allowed pressure differential.
2. `P_allow,d = (2 × σ_allow × t × C_shape × C_condition) / (D × F_safety)`, where `σ_allow` is the material's allowable stress, `t` is wall thickness, `D` is diameter, `C_shape` and `C_condition` are geometric and condition factors, and `F_safety` is the safety factor.
3. Exceeding `P_allow,d` triggers an over-pressure event that may fracture the vessel.

### Outlet Flow (Torricelli with Corrections)

1. Outlet flow uses the `Q` formula with viscosity and orientation corrections: `Q = C_d × A_outlet × sqrt(2gh) × C_viscosity × G_orientation`.
2. `C_d` is the discharge coefficient (geometry-specific), `A_outlet` is the outlet cross-sectional area, `g` is gravitational acceleration, `h` is the head height above the outlet, `C_viscosity` is the viscosity correction factor, and `G_orientation` is the orientation correction factor.
3. The flow rate is evaluated per simulation tick and updated accordingly.

### Overflow Conservation

1. Overflow is conserved: `V_overflow = max(0, V_current + V_admitted − V_capacity)`.
2. If a vessel is full and more liquid is admitted, the excess is either: (a) lost and reported, (b) routed to a compatible waste container, or (c) in Creative Mode, the new admission is clamped to the remaining capacity.

### Fragment State

1. Each fragment retains its own `FLiquidVolume`. The sum of all fragments' volumes equals the original volume (within tolerance).
2. Fragments may further fracture if subjected to additional breakage events, but each event is evaluated independently against the `P_break` formula.

## Formulas

### Fracture Probability

The `P_break` formula is defined as:

`P_break = 1 − exp(−K)`

where `K = (E_impact / E_threshold) × (1 + C_flaw) × S_shape`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `P_break` | float64 | 0–1 | calculated | Fracture probability per impact |
| `E_impact` | float64 | `≥ 0` | simulation | Impact energy in joules |
| `E_threshold` | float64 | `> 0` | glass data | Energy threshold for this glass type |
| `C_flaw` | float64 | `≥ 0` | glass data | Pre-existing flaw severity |
| `S_shape` | float64 | `≥ 1` | impact data | Shape factor (sphere = 1, corner = ~3) |

**Output Range:** 0 to 1. A random roll `< P_break` triggers fracture.

### Thermal Shock Threshold

The `ΔT_limit` formula is defined as:

`ΔT_limit = ΔT_material × C_thickness × C_condition`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `ΔT_limit` | float64 | `> 0` | calculated | Maximum allowable temperature difference |
| `ΔT_material` | float64 | glass-type-specific | glass data | Material's intrinsic thermal-shock limit |
| `C_thickness` | float64 | `0–1` | calculated | Wall-thickness correction |
| `C_condition` | float64 | `0–1` | calculated | Surface-condition correction |

**Output Range:** Positive; the glass fractures if the actual `|ΔT| > ΔT_limit`.

### Pressure Differential

The `P_allow,d` formula is defined as:

`P_allow,d = (2 × σ_allow × t × C_shape × C_condition) / (D × F_safety)`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `P_allow,d` | float64 | `> 0` | calculated | Maximum allowed pressure differential in Pa |
| `σ_allow` | float64 | `> 0` | material data | Allowable stress in Pa |
| `t` | float64 | `≥ 0` | vessel data | Wall thickness in m |
| `D` | float64 | `> 0` | vessel data | Diameter in m |
| `C_shape` | float64 | geometry-specific | vessel data | Shape factor |
| `C_condition` | float64 | condition-specific | vessel data | Condition factor |
| `F_safety` | float64 | `≥ 1` | design choice | Safety factor |

**Output Range:** Positive; exceeding this triggers an over-pressure event.

### Torricelli Outflow

The `Q` formula is defined as:

`Q = C_d × A_outlet × sqrt(2 × g × h) × C_viscosity × G_orientation`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `Q` | float64 | `≥ 0` | calculated | Volume flow rate in L/s |
| `C_d` | float64 | `0–1` | glass data | Discharge coefficient |
| `A_outlet` | float64 | `> 0` | glass data | Outlet cross-sectional area in m² |
| `g` | constant | 9.81 | — | Gravitational acceleration in m/s² |
| `h` | float64 | `≥ 0` | simulation | Head height above outlet in m |
| `C_viscosity` | float64 | `> 0` | chemical data | Viscosity correction factor |
| `G_orientation` | float64 | `> 0` | geometry data | Orientation correction factor |

**Output Range:** Non-negative; zero when `h = 0`.

### Overflow Conservation

The `V_overflow` formula is defined as:

`V_overflow = max(0, V_current + V_admitted − V_capacity)`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `V_overflow` | float64 | `≥ 0` | calculated | Excess volume in L |
| `V_current` | float64 | `≥ 0` | simulation | Current volume in L |
| `V_admitted` | float64 | `≥ 0` | admission event | Admitted volume in L |
| `V_capacity` | float64 | `> 0` | glass data | Total capacity in L |

**Output Range:** Non-negative finite value.

## Edge Cases

- **Fracture while containing hazardous liquid:** The liquid must transfer to the spill system per `world-chemistry.md`; it must never vanish.
- **Vacuum implosion during rotary evaporation:** The pressure differential is evaluated per `P_allow,d`; if exceeded, the vessel fractures and the liquid is handled per the fracture rules.
- **Thermal shock from hot liquid into cold glass:** The `ΔT_limit` model evaluates the actual `|ΔT|` and triggers fracture if it exceeds the limit.
- **Glassware dropped on a sloped surface:** The impact energy `E_impact` is computed from the drop height, mass, and surface angle; `P_break` is evaluated per the formula.
- **Stacking glassware:** Stacked glassware uses the same breakage rules; the topmost item is evaluated first, then any items beneath it.
- **Breakage inside a fume hood:** The liquid transfers to the hood's containment volume, which is modelled as a larger `FLiquidVolume` that feeds the spill system if it overflows.
- **Save during fracture:** The full `FLiquidVolume` state and the fragment geometry are serialised. On load, the fragments and liquid state resume deterministically from the checkpoint.
- **Creative Mode:** All glassware physics remain active; God Mode protects the player character from injury but does not prevent glassware from breaking.
- **Determinism requirement:** Fixed simulation tick, stable event ordering, fixed seeds. Chaos fragments that affect only visuals may remain non-deterministic; gameplay-affecting state (liquid mass, composition) is always deterministic.

## Dependencies

- **Upstream (Depends on):**
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — fluid temperatures, gas pressure, reaction thermal runaway, and chemical volume changes.
  - `Inventory System` (`design/gdd/inventory-system.md`) — vessel inventory representations, tare mass, displacement, and damaged/broken equipment states.
- **Downstream (Depended on by):**
  - `World Chemistry` (`design/gdd/world-chemistry.md`) — vessel fracture triggers `FWorldChemical` spill creation with full contents.
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — glass shrapnel, thermal shock burns, implosion overpressure injuries.
  - `Tutorial System` (`design/gdd/tutorial-system.md`) — teaches glassware assembly, clamp torque, and thermal handling.

## Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `ThermalShockLimitC` | float64 | $50.0\ ^\circ\text{C}$ | $20.0 - 100.0\ ^\circ\text{C}$ | Instantaneous thermal differential causing catastrophic glass fracture |
| `DropBreakageVelocityThreshold`| float64 | $3.5\text{ m/s}$ | $1.5 - 7.0\text{ m/s}$ | Impact velocity threshold initiating probabilistic fracture calculations |
| `TorricelliDischargeCoefficient`| float64 | $0.62$ | $0.50 - 0.85$ | Empirical liquid discharge coefficient for burette nozzles and stopcocks |
| `MaxChaosGlassShards` | int32 | $32$ | $8 - 64$ | Target count of physics-driven glass fragments spawned upon shattering |
| `GroundGlassJointFriction` | float64 | $0.25$ | $0.05 - 0.60$ | Resistance to detachment for standard taper 14/20 and 24/40 joints |

## Acceptance Criteria

Implement as deterministic Unreal Automation Specs under `Labcraft.Glassware.*`.

1. **GIVEN** a glassware vessel filled to 80% capacity, **WHEN** it is dropped from 1.5 m onto a hard surface, **THEN** `P_break` is evaluated and the vessel either remains intact or fractures per the probability.
2. **GIVEN** a vessel containing liquid at 20 °C that receives contents at 80 °C, **WHEN** `|ΔT|` is computed, **THEN** fracture is triggered if `|ΔT| > ΔT_limit`.
3. **GIVEN** a pressure vessel at 1.5× its rated pressure, **WHEN** the pressure is held, **THEN** the over-pressure event fires per `P_allow,d`.
4. **GIVEN** a vessel with an outlet at the bottom, **WHEN** liquid is admitted above the outlet, **THEN** flow rate follows the `Q` formula with the correct `C_d`, `C_viscosity`, and `G_orientation`.
5. **GIVEN** a full vessel that receives additional liquid, **WHEN** the overflow model runs, **THEN** `V_overflow = max(0, V_current + V_admitted − V_capacity)` and the excess is handled per data (lost, routed, or Creative-Mode clamped).
6. **GIVEN** a vessel that fractures, **WHEN** the fragments are evaluated, **THEN** the sum of all fragments' `FLiquidVolume` equals the original volume within tolerance.
7. **GIVEN** a fracture of a hazardous-liquid vessel, **WHEN** the liquid is transferred, **THEN** it is routed to the spill system and never disappears.
8. **GIVEN** two identical vessels filled to the same level, **WHEN** both are dropped from the same height, **THEN** the fracture outcome is deterministic (same seed, same result).
9. **GIVEN** a vessel subjected to thermal shock, **WHEN** the event resolves, **THEN** the outcome is consistent with `ΔT_limit` and the glass type's intrinsic limit.
10. **GIVEN** a vessel that has been previously thermally cycled, **WHEN** `C_condition` is reduced, **THEN** `ΔT_limit` is reduced and fracture is more likely.
11. **GIVEN** a non-hazardous liquid admitted to a full vessel in Creative Mode, **WHEN** the clamping runs, **THEN** the admission is limited to the remaining capacity and no loss is reported.
12. **GIVEN** a vessel that has fractured once, **WHEN** it is subjected to a second breakage event, **THEN** the `P_break` formula is re-evaluated independently.
13. **GIVEN** a vessel fragment with liquid, **WHEN** it is moved to a new surface, **THEN** the `FLiquidVolume` transfers atomically and the surface interaction is evaluated.
14. **GIVEN** a vessel containing HF (hydrofluoric acid), **WHEN** it fractures on most surfaces, **THEN** the liquid reacts with the surface per `world-chemistry.md`'s reactivity model.
15. **GIVEN** a vessel containing a non-reactive liquid, **WHEN** it fractures on concrete, **THEN** the liquid pools and does not react with the concrete.
16. **GIVEN** a vessel that has been repaired, **WHEN** it is re-evaluated for fracture, **THEN** the repair does not restore the original `E_threshold`; the vessel is more prone to fracture.
17. **GIVEN** a vessel in a fume hood during fracture, **WHEN** the liquid transfers, **THEN** the hood's containment volume is updated and any overflow feeds the spill system.
18. **GIVEN** a vessel containing a volatile liquid, **WHEN** it fractures and the liquid is exposed to air, **THEN** the evaporation model begins immediately.
19. **GIVEN** a save made during an active fracture event, **WHEN** the save is loaded, **THEN** the fragments and liquid state resume deterministically from the checkpoint.
20. **GIVEN** Creative Mode with God Mode on, **WHEN** a vessel fractures, **THEN** the vessel still breaks and the liquid still transfers; only the player character is protected from injury.
21. **GIVEN** a vessel with a crack from a previous event, **WHEN** it is subjected to a new impact, **THEN** `C_flaw` is increased and `P_break` is higher.
22. **GIVEN** a vessel containing a non-Newtonian fluid simulation, **WHEN** the flow model runs, **THEN** the fluid's viscosity is evaluated per the data and `C_viscosity` is applied.
23. **GIVEN** a vessel that is partially filled and then heated, **WHEN** the headspace expands, **THEN** `V_capacity` is unchanged but `FillFraction` decreases if the liquid expands more than the vessel.
24. **GIVEN** a vessel containing a liquid with temperature-dependent density, **WHEN** the temperature changes, **THEN** `MassKg` is conserved but `VolumeL` is recalculated per the density formula.
25. **GIVEN** two vessels connected by a tube, **WHEN** one is tilted, **THEN** the liquid redistributes per the pool model until the levels equalise.
26. **GIVEN** a vessel on a vehicle that encounters a collision, **WHEN** the impact energy is computed, **THEN** `P_break` is evaluated and the vessel may fracture.
27. **GIVEN** a vessel in a laboratory bench scenario, **WHEN** a reagent is poured out, **THEN** the remaining liquid's `FillFraction` is updated and the pour is recorded in the transfer log.
28. **GIVEN** a vessel that is inspected after a spill, **WHEN** the residue is checked, **THEN** the `StainRetention` field from the surface data is applied.
29. **GIVEN** a vessel that has been stored in a cold environment, **WHEN** it is brought to a warm environment, **THEN** thermal shock is evaluated per the `ΔT_limit` model.
30. **GIVEN** a vessel with a manufacturing defect, **WHEN** `C_flaw` is set to its maximum, **THEN** `P_break` is essentially 1 for any non-trivial impact and fracture is virtually guaranteed.
31. **GIVEN** a vessel that has been in use for many reaction cycles, **WHEN** `C_condition` is degraded, **THEN** `ΔT_limit` decreases and `P_break` increases per the data.
32. **GIVEN** a vessel containing a gas-producing reaction, **WHEN** the pressure builds, **THEN** `P_allow,d` is evaluated and the vessel may fracture if the pressure exceeds the allowable limit.
33. **GIVEN** a vessel that is dropped into a body of water, **WHEN** the impact occurs, **THEN** `E_impact` includes the water's damping effect and `P_break` is adjusted accordingly.
34. **GIVEN** a vessel containing a light-sensitive chemical, **WHEN** the vessel is transparent and exposed to sunlight, **THEN** the chemical degrades per the photolysis model, not the fracture model.
35. **GIVEN** a vessel containing a cryogenic liquid, **WHEN** the vessel is warmed, **THEN** thermal shock is evaluated and the phase change is handled per the state model.
36. **GIVEN** a vessel that has been autoclaved, **WHEN** the pressure is released, **THEN** the rapid depressurisation is evaluated per `P_allow,d`.
37. **GIVEN** a vessel that is stored under a fume hood, **WHEN** a spill occurs, **THEN** the hood's containment volume is the first recipient before the spill system.
38. **GIVEN** a vessel containing a liquid with suspended particles, **WHEN** the liquid is at rest, **THEN** the particles settle per their density and the `FillFraction` reflects the settled volume.
39. **GIVEN** a vessel that is subjected to vibration, **WHEN** the vibration frequency and amplitude are within the resonance range, **THEN** fatigue fracture may occur after N cycles per the material data.
40. **GIVEN** a vessel containing a liquid with a known boiling point, **WHEN** the vessel is heated past that point, **THEN** the liquid flashes to vapour and the pressure is evaluated per `P_allow,d`.
41. **GIVEN** a vessel containing a liquid with a known freezing point, **WHEN** the vessel is cooled past that point, **THEN** the liquid solidifies and the volume is recalculated per the solid density.
42. **GIVEN** a vessel containing a supercritical fluid, **WHEN** the pressure and temperature are within the critical point, **THEN** the fluid's properties are evaluated per the real-gas model.
43. **GIVEN** a vessel containing a radioactive liquid, **WHEN** the vessel fractures, **THEN** the radioactivity is transferred to the spill system and tracked per the safety model.
44. **GIVEN** a vessel that is part of a larger apparatus, **WHEN** one component fractures, **THEN** the cascade failure is evaluated and dependent components are checked.
45. **GIVEN** a vessel that has been used for a failed reaction, **WHEN** it is cleaned, **THEN** the cleaning model evaluates residue and the `StainRetention` field is applied.
46. **GIVEN** a vessel that is inspected for a safety audit, **WHEN** the audit runs, **THEN** all `FLiquidVolume` records, fracture history, and surface interactions are available for review.
47. **GIVEN** a vessel that is modeled in the inventory system, **WHEN** the player drops it, **THEN** the breakage model runs and the fragments become items in the player's inventory.
48. **GIVEN** a vessel that is modeled in the world-chemistry system, **WHEN** it breaks in the world, **THEN** the spill state is created and the liquid's hazard profile is evaluated.
49. **GIVEN** a vessel that is used in a teaching scenario, **WHEN** the student performs an experiment, **THEN** the breakage and liquid behaviour are deterministic and the outcome is reproducible.
50. **GIVEN** a vessel that is used in a research scenario, **WHEN** the experiment runs, **THEN** the breakage and liquid behaviour are recorded and can be analysed per the save's event log.
51. **GIVEN** Creative Mode, **WHEN** the player experiments with glassware, **WHEN** all breakage and liquid behaviour remains active and deterministic; only God Mode protects the player character.
52. **GIVEN** a vessel that is used in a multiplayer scenario, **WHEN** the breakage and liquid state are replicated, **THEN** the deterministic model ensures all clients see identical outcomes from the same initial state.
53. **GIVEN** a vessel that is used in a co-op scenario, **WHEN** multiple players interact with the same vessel, **THEN** the deterministic model ensures consistent outcomes and the load-bearing responsibilities are clear.
54. **GIVEN** a vessel that is used in a speedrun scenario, **WHEN** the player optimises their interactions, **THEN** the deterministic model allows consistent practise and the outcome is always the same from the same initial state.