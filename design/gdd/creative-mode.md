# Creative Mode

> **Status:** Draft
> **Last Updated:** 2026-11-17
> **Implements Pillars:** Discovery, Mastery, Scientific authenticity, Sandbox freedom

## Summary

Creative Mode provides an unconstrained sandbox environment accessible from the main menu from day one. Players possess unlimited financial capital, instantaneous access to all 50,000+ chemical compounds, complete glassware inventories, all 66 analytical instrument archetypes, and immediate operational clearance across all 14 lab facilities. Physical chemistry, thermodynamics, and fluid dynamics remain 100% physically authentic, allowing unbounded experimentation without arbitrary economic or regulatory constraints. An optional "God Mode" toggle completely mitigates bodily harm, chemical toxicity, and legal scrutiny.

> **Quick reference** — Layer: `Core` · Priority: `MVP` · Key deps: `Reaction Engine`, `Inventory System`, `Lab Types`, `Safety & Accidents`

---

## 1. Overview

Creative Mode decouples Labcraft's rigorous simulation backend from the economic, progression, and narrative gates of Story Mode. Every reagent, solvent, catalyst, and enzyme is available in infinite quantities via the Universal Reagent Dispenser HUD. All 14 lab types across the 6 world regions are pre-commissioned with all signature instruments operational. While reaction kinetics, thermal spikes, explosion overpressures, and toxic vapor dispersals are computed with identical fidelity to Story Mode, players can toggle God Mode to eliminate personal HP damage, equipment degradation, and regulatory sanctions.

---

## 2. Player Fantasy

- **Sandbox Freedom:** Test radical, high-energy synthetic hypotheses without worrying about budget bankruptcies, supply chain delays, or regulatory raids.
- **Scientific Exploration:** Use the simulator as a pure computational chemistry sandbox—recreating complex natural product total syntheses, extreme high-pressure/temperature regimes, or novel polymerizations.
- **Mastery Without Penalty:** Master intricate multi-step procedures (e.g., Grignard reactions, moisture-sensitive Schlenk line manipulations) before risking scarce resources in Story Mode.
- **Stress-Testing:** Deliberately induce thermal runaways, phase explosions, and vacuum vessel implosions to observe fluid dynamics and structural fracture mechanics safely.

---

## 3. Detailed Rules

### 3.1 Initial State & Global Unlock
1. **Instantaneous Availability:** Creative Mode is selectable immediately upon launching the game, requiring no Story Mode completion or tutorial prerequisites.
2. **Global Facility Commissioning:** All 14 lab facilities across the six regions (`University_District`, `Industrial_Park`, `Underground_Network`, `Research_Campus`, `Environmental_Zone`, `Cosmetic_Valley`) initialize in the `Operational` state.
3. **Master Credential Grants:** The player character possesses Grandmaster credentials across all 14 discipline skill trees with all 5 tiers of active/passive abilities unlocked.
4. **Infinite Balance & Zero Costs:** Financial accounts are locked at $\infty$; purchase, calibration, utility, and maintenance transactions execute at zero cost.

### 3.2 Reagent & Equipment Access
1. **Universal Reagent Dispenser:** An integrated UI overlay allows searching the entire 50,000+ molecule database by Name, SMILES, InChIKey, CAS number, or molecular formula.
2. **Custom Mixture Spawner:** Players can instantiate containers with arbitrary volume, temperature, pressure, concentration profiles, and enantiomeric excess ($ee$).
3. **Glassware & Apparatus Catalog:** Unlimited instances of all 200+ glassware items, heating mantles, Schlenk lines, gloveboxes, and autosamplers can be spawned into any workspace.
4. **Instant Instrument Calibration:** Analytical instruments can be force-calibrated to ideal state with zero calibration drift with a single UI toggle.

### 3.3 Physics & Simulation Integrity
1. **Unmodified Reaction Kinetics:** The Reaction Engine calculates Arrhenius/Eyring kinetics, CVODE/LSODA integration, and Gillespie stochastic events using exact physical formulas.
2. **Realistic Boundary Extrapolation:** Extreme user inputs (e.g., $T = 10,000\text{ K}$, $P = 1,000\text{ bar}$) bypass Story Mode safety clamps and extrapolate via equation-of-state physics rather than artificial clipping.
3. **Dynamic Glassware Fracture:** Glassware vessels subjected to excessive overpressure or thermal shock ($|dT/dt| > 50\ ^\circ\text{C/s}$) still physically shatter, generating Chaos physics fragments and fluid spills.

### 3.4 God Mode & Safety Controls
1. **God Mode Toggle:** When enabled, the player character is immune to chemical burns, toxic inhalation, radiation exposure, and explosive shrapnel (HP clamped to 100%).
2. **Facility Immunity:** Explosions destroy local glassware and generate spills, but do not trigger structural facility suspension or fire interlock shutdowns.
3. **Zero Regulatory Scrutiny:** Regulatory inspection teams, DEA/academic oversight agents, and clandestine reputation penalties are completely disabled.
4. **Hazard Clear Tool:** A single-click environmental remediation tool instantly vaporizes or neutralizes all open-world chemical spills, toxic gas clouds, and glass fragments.

### 3.5 Save/Load & Mode Transition
1. **Dedicated Creative Save Slot:** Saves authored in Creative Mode are stamped with `GameMode = CreativeMode`.
2. **Story Mode Conversion Protection:** Attempting to load a Creative save in Story Mode triggers `ModeMismatchEvent`, prompting a confirmation modal. If confirmed:
   - Unlimited reagent dispensers are permanently disabled.
   - Unearned quest flags and Story-restricted items are quarantined or removed.
   - Skill tiers revert to the player's legitimate Story progression profile.

---

## 4. Formulas

### 4.1 God Mode Damage Mitigation
$$HP_{effective}(t) = \begin{cases} 
HP_{max} & \text{if } \text{GodMode} = \text{true} \\ 
\max(0, HP(t) - D_{total}(t)) & \text{if } \text{GodMode} = \text{false} 
\end{cases}$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $HP_{effective}$ | float64 | $0.0 - 100.0$ | GAS Attribute | Net player character health points |
| $\text{GodMode}$ | bool | $\text{true} / \text{false}$ | Player Setting | Active state of invulnerability toggle |
| $D_{total}$ | float64 | $\ge 0.0$ | Safety Engine | Aggregate incoming damage (thermal, chemical, shrapnel) |

### 4.2 Parameter Extrapolation Scale
When simulating conditions outside standard tables:
$$k_{extrap}(T) = A_{base} \cdot \exp\left(-\frac{E_a}{R \cdot \max(T_{abs}, 1.0)}\right)$$
$$P_{vessel}(T, V) = \frac{n R T}{V - n b} - \frac{a n^2}{V^2}$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $k_{extrap}$ | float64 | $> 0.0\text{ s}^{-1}$ | Solver | Extrapolated rate constant under extreme $T$ |
| $P_{vessel}$ | float64 | $0.0 - 100,000\text{ bar}$ | Thermo Engine | Van der Waals pressure under extreme confinement |
| $a, b$ | float64 | $\ge 0.0$ | Fluid Constants | Real gas correction parameters |
| $T$ | float64 | $0.1 - 20,000\text{ K}$ | Thermal Model | Unbounded temperature in Creative Mode |

---

## 5. Edge Cases

- **Infinite Reaction Divergence:** If an extreme user reaction condition causes kinetic integration step sizes to drop below $10^{-12}\text{ s}$, the engine flags `NumericalDivergence`, pauses the reaction, and presents an educational diagnostics overlay rather than crashing the process.
- **Massive Glassware Spawning:** If a player spawns $> 500$ physical items in a single room, the spatial partitioner enters instanced static mesh pooling to preserve 60 FPS rendering.
- **Accidental Spill Flooding:** If open-world fluid volumes exceed $1,000\text{ L}$ in an enclosed lab space, the engine auto-engages volumetric culling for stagnant non-reactive pools while maintaining active reaction fronts.
- **Toggling God Mode Mid-Explosion:** If God Mode is toggled off during an active detonation frame, damage calculation applies only to residual blast waves and toxic vapors, avoiding retroactive death.

---

## 6. Dependencies

- **Upstream (Depends on):**
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — executes unconstrained kinetic and thermodynamic solvers.
  - `Glassware Physics` (`design/gdd/glassware-physics.md`) — handles unconstrained vessel spawning and Chaos destruction.
  - `Lab Types` (`design/gdd/lab-types.md`) — sets all 14 lab facilities and credentials to operational state.
- **Downstream (Depended on by):**
  - `Inventory System` (`design/gdd/inventory-system.md`) — supplies the Universal Reagent Dispenser and infinite stack sizes.
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — accepts God Mode damage override and inspection suppression.
  - `Analytical Instruments` (`design/gdd/analytical-instruments.md`) — bypasses credential gates and unlocks instant calibration.

---

## 7. Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `GodModeDefaultState` | bool | `true` | `true / false` | Initial invulnerability state upon launching Creative Mode |
| `MaxCreativeSpawnCount` | int32 | `1000` | `100 - 10000` | Maximum active spawned items allowed per cell before pooling |
| `AutoRemediateSpillsOnClear`| bool | `true` | `true / false` | Whether the Clear tool removes all ambient fluid surfaces |
| `AllowExtremeExtrapolation` | bool | `true` | `true / false` | Enables temperature and pressure values beyond standard database bounds |
| `InstantInstrumentTuning` | bool | `true` | `true / false` | Forces analytical instruments to zero-drift ideal baselines |

---

## Acceptance Criteria

Implement as deterministic Unreal Automation Specs under `Labcraft.CreativeMode.*`.

1. `Labcraft.CreativeMode.Launch.AllLabsOperational` — **GIVEN** a new Creative Mode session, **WHEN** facility statuses are checked across all 6 regions, **THEN** all 14 lab facilities are in `Operational` state.
2. `Labcraft.CreativeMode.Launch.AllCredentialsGranted` — **GIVEN** Creative Mode initialization, **WHEN** character credentials are read, **THEN** all 14 discipline credentials are at Grandmaster tier.
3. `Labcraft.CreativeMode.Dispenser.InfiniteReagents` — **GIVEN** the Universal Reagent Dispenser, **WHEN** any compound in the 50,000+ catalog is requested, **THEN** it is spawned with zero currency deduction and infinite stock.
4. `Labcraft.CreativeMode.Physics.AuthenticKinetics` — **GIVEN** an organic reaction in Creative Mode, **WHEN** the kinetic ODE solver executes, **THEN** rate constants, yields, and purities match standard reaction engine formulas within 1e-6 error.
5. `Labcraft.CreativeMode.GodMode.DamageImmunity` — **GIVEN** God Mode enabled, **WHEN** a 2-bar explosion or 18M acid splash occurs on the player, **THEN** player character HP remains at 100.0%.
6. `Labcraft.CreativeMode.GodMode.ToggleOff` — **GIVEN** God Mode toggled off, **WHEN** hazardous chemical exposure occurs, **THEN** standard safety damage and contamination effects are applied.
7. `Labcraft.CreativeMode.Regulatory.NoInspections` — **GIVEN** clandestine or dangerous radiochemical syntheses running, **WHEN** regulatory timers tick, **THEN** zero inspection events, police raids, or lab suspensions are triggered.
8. `Labcraft.CreativeMode.SaveLoad.ModeStamp` — **GIVEN** a saved game in Creative Mode, **WHEN** save metadata is inspected, **THEN** `GameMode` is `CreativeMode`.
9. `Labcraft.CreativeMode.SaveLoad.StoryConversionWarning` — **GIVEN** a Creative save loaded in Story Mode, **WHEN** load begins, **THEN** `ModeMismatchEvent` is dispatched and infinite dispensers are disabled.
10. `Labcraft.CreativeMode.ClearTool.InstantRemediation` — **GIVEN** a room contaminated with toxic gas and chemical pools, **WHEN** the environmental clear action is invoked, **THEN** all spills, gas actors, and shards are deleted within 1 frame.
