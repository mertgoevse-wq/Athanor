# World Chemistry

> **Status:** Draft
> **Last Updated:** 2026-11-17
> **Implements Pillars:** Scientific authenticity, Immersion, Recoverable failure

## Summary

World Chemistry extends the reaction engine out of the glassware and into the open world. Any chemical that leaves a vessel — poured, spilled, thrown, leaked, or fired — becomes a persistent world state object with mass, composition, phase, temperature, and hazard profile. It then behaves according to the same chemistry it would follow in reality: it flows, pools, evaporates, reacts with the surface it lands on, reacts with rain, reacts with other spilled chemicals, damages materials and living tissue, and leaves a persistent stain or residue that other characters and instruments can later detect. The player can carry chemicals on their person and apply them anywhere; the world is the bench.

> **Quick reference** — Layer: `Core` · Priority: `MVP+1` · Key deps: `Reaction engine`, `Inventory system`, `Safety & accidents`, `Glassware physics`, `Open world`

## Overview

The system comprises three subsystems. **Spill state** tracks each chemical instance in the world as a `FWorldChemical` actor with authoritative scalar state (mass, moles per species, temperature, phase distribution, surface it rests on, containment state). **Surface interaction** models what happens when a chemical meets a material — metal, concrete, soil, wood, fabric, skin, water body, vegetation, glass — including dissolution, corrosion, staining, gas release, and heat. **Environmental reaction** models what happens next: rain washing a spill into a drain, a puddle evaporating, an acid meeting a base on the floor, an oxidiser meeting organics, a spill reaching a water course.

This is the system that makes "pour potassium permanganate on the ground outside, add sulfuric acid, add something organic" a real, observable, simulated event rather than a canned animation.

## Player Fantasy

- **Immersion:** The world is chemically real. Actions have consequences that persist, are visible, and can be investigated.
- **Understanding:** The player learns chemistry by seeing it happen at street scale, not only behind a bench.
- **Mastery:** An experienced player predicts what a spill will do before they pour it, and uses that knowledge — for good, for cleanup, or for mischief.
- **Bartle alignment:** Explorer (discover what reacts where) and Achiever (learn to exploit the model). Killer motivation is served through sabotage and its consequences, but the game never rewards harming people or animals with a score; it models the outcome and the social cost.

## Detailed Rules

### 1. Authoritative Scalar Model

1. Every chemical in the world is an `FWorldChemical` with: `SpeciesMap` (mol per species), `MassKg`, `TemperatureC`, `PhaseState` (`Solid`, `Liquid`, `Gas`, `Aerosol`), `SurfaceId`, `ContainmentState` (`Free`, `Pooled`, `Absorbed`, `Dissolved`, `Reacting`, `Residue`), and `HazardProfile`.
2. The model is deterministic: given the same initial state and the same environmental conditions, the outcome is identical. This is required for the replay system in `reaction-engine.md`.
3. Full molecular dynamics is not simulated. Where the reaction engine needs a rate, it calls the same thermodynamic core that the bench reaction engine uses.

### 2. Spill Creation

1. A spill is created by any of: pouring from inventory, breaking glassware, a vessel tipping, a deliberate throw, a leak from a container, a vehicle cargo failure, an explosion, or a reaction that over-pressurises its vessel.
2. On creation, the spill inherits the chemical's full state: mass, composition, temperature, phase distribution.
3. The spill is immediately checked against the surface it lands on (see §3).

### 3. Surface Interaction

Each surface type has a data-driven `FSurfaceResponse` asset with these fields, all keyed by chemical hazard class:

| Field | Meaning |
|---|---|
| `DissolutionRate` | How fast the surface absorbs the chemical |
| `CorrosionResistance` | Threshold the chemical must exceed to damage the surface |
| `StainRetention` | How much residue persists after the active chemical is gone |
| `ThermalConductivity` | How fast the surface equalises temperature with the spill |
| `IgnitionThreshold` | Minimum energy for the surface to ignite |
| `ReactivityMap` | Species that react with this surface, and the product |
| `RunoffCoefficient` | How much liquid runs off versus stays |

Surfaces modelled: `Metal`, `Concrete`, `Asphalt`, `Soil`, `Grass`, `Wood`, `Fabric`, `Skin`, `WaterBody`, `Vegetation`, `Glass`, `Plastic`, `Ceramic`, `Sandstone`.

### 4. Environmental Reactions

The world is not inert. These reactions happen continuously and are evaluated on the same tick as the bench reaction engine:

1. **Rain** — falling water dilutes, washes, and transports dissolved species into drains and water bodies. A spill that reaches a drain creates a downstream water-quality event in the `Environmental Zone`.
2. **Evaporation** — volatile species leave the liquid phase and become a vapour cloud. The cloud has a concentration field and a dispersion model driven by wind.
3. **Acid + base on the ground** — neutralisation with heat and gas production.
4. **Oxidiser + organic** — combustion or deflagration, with fire propagation to nearby combustible surfaces.
5. **Water-reactive metals** — e.g. sodium, potassium — produce hydrogen and heat; ignition is evaluated per the fire model.
6. **Permanganate + concentrated sulfuric acid + organic matter** — a violent oxidation reaction producing heat, gas, and residue. The exact mechanism is modelled as a generic strong-oxidation reaction class, not as a named recipe.
7. **Light-sensitive species** — degrade under sunlight per a photolysis rate.
8. **Biological uptake** — spilled material on soil is taken up by vegetation or enters groundwater over long time scales.

### 5. Living Tissue Contact

1. Skin, eye, and respiratory exposure are handled by `safety-accidents.md`'s injury track; this system supplies the exposure event and the chemical's `FExposureResponse`.
2. Contact with a player character, an NPC, or an animal produces: an immediate severity event, a contamination event on that creature, and a persistent stain on any clothing.
3. **The game does not describe, animate, or reward realistic injury detail.** The outcome is modelled as a severity index, a debuff, a treatment path, and a social/legal consequence. This is a design decision, not a simplification.
4. Harming a person or animal with a chemical is a modelled action with modelled consequences — reputation loss, legal consequences, NPC avoidance, storyline branching. It is never the optimal strategy and never grants XP.

### 6. Detection and Evidence

1. Spills leave `Residue` that persists after the active chemical is gone.
2. Instruments from `analytical-instruments.md` can detect and identify residue: portable Raman, FTIR, ion mobility, colourimetric test kits, and the environmental lab's ICP-MS.
3. The `forensics` lab can link a residue to its source vessel, batch, or player through `ChainOfCustody` records.
4. NPCs (regulators, police, mentors) react to visible spills, odours, and damage.

### 7. Cleanup

1. Cleanup is a player skill action: absorb, neutralise, contain, dispose.
2. Improper cleanup creates secondary contamination (e.g. neutralising an acid with a base that is itself corrosive, or absorbing a solvent into a combustible material).
3. Cleanup quality is scored; incomplete cleanup leaves residue that persists in the save.

### 8. Persistence

1. Spills are part of the save. A spill left on a floor is still there next session.
2. World-state spills are culled only when fully evaporated, fully absorbed, fully reacted, or fully cleaned. Culling is logged.
3. Region streaming unloads inactive spills to a simplified persistent state; their chemistry continues to evolve on region load.

### 9. Atmospheric & Altitude Physics

1. **Barometric Pressure Variation:** Ambient pressure $P_{atm}(z)$ scales dynamically across world elevation $z$ according to the barometric formula:
   $$P_{atm}(z) = P_0 \cdot \exp\left(-\frac{M \cdot g \cdot z}{R \cdot T_{ambient}}\right)$$
   where $P_0 = 101,325\text{ Pa}$, $M = 0.02896\text{ kg/mol}$, $g = 9.80665\text{ m/s}^2$.
2. **Boiling Point Depression (Clausius-Clapeyron):** Solvents boiled in high-altitude clandestine retreats boil at substantially reduced temperatures according to:
   $$\frac{1}{T_b(P)} = \frac{1}{T_{b,0}} - \frac{R \cdot \ln(P / P_0)}{\Delta H_{vap}}$$
   For water at $z = 2500\text{ m}$ ($P \approx 74.7\text{ kPa}$), $T_b = 364.6\text{ K}$ ($91.5\ ^\circ\text{C}$). Distillation cuts and reflux ratios automatically adapt to altitude.
3. **Ambient Humidity & Hygroscopic Moisture Absorption:** Anhydrous reagents ($\text{P}_2\text{O}_5, \text{AlCl}_3, \text{Na}$, absolute ethanol) exposed to open-air humidity ($RH\%$) absorb atmospheric moisture at rate $dm_{H_2O}/dt = k_{hygro} \cdot A_{exposed} \cdot (P_{H_2O,sat} \cdot RH - P_{H_2O,reagent})$, causing gradual deactivation or hydrolytic fuming.

### 10. Natural & Primitive Substance Harvesting

1. **Bio-Nitrate Leaching & Saltpeter Formation:**
   - Nitrogenous biological deposition (e.g. livestock dung, urea waste) on calcareous soil undergoes natural enzymatic and bacterial nitrification:
     $$\text{CO(NH}_2)_2 + \text{H}_2\text{O} \to 2\text{NH}_3 + \text{CO}_2$$
     $$\text{NH}_4^+ + 2\text{O}_2 \to \text{NO}_3^- + 2\text{H}^+ + \text{H}_2\text{O}$$
   - Lixiviation (water extraction) of aged niter-beds filtered through wood ash ($\text{K}_2\text{CO}_3$) converts calcium nitrate into potassium nitrate:
     $$\text{Ca(NO}_3)_2 + \text{K}_2\text{CO}_3 \to 2\text{KNO}_3\text{(aq)} + \text{CaCO}_3\text{(s)}\downarrow$$
   - Concentration by boiling and fractional crystallization recovers pure crystalline $\text{KNO}_3$ (saltpeter) for energetic compositions, pyrotechnics, and nitric acid synthesis.
2. **Phytochemical Plant Extraction & Maceration:**
   - Players can harvest wild botanicals (willow bark, citrus peel, conifers, nightshades, solanaceae) and perform classical laboratory extractions in the field:
     - *Maceration & Percolation:* Solid-liquid solvent extraction of secondary metabolites (terpenes, polyphenols, organic acids) into ethanol/water.
     - *Acid-Base Partitioning:* Adjusting plant extract pH ($\text{pH} > pK_a + 2$ for freebase, $\text{pH} < pK_a - 2$ for salts) enabling organic solvent extraction of alkaloids.
     - *Field Steam Distillation:* Generating high-purity essential oils (limonene, pinene, eugenol) using outdoor condenser rigs.

### 11. Deployable Field Apparatus & Clandestine Rigs

1. **Open-World Placement (`AGlasswareItemActor`):** Every glassware item (Erlenmeyer flasks, boiling flasks, Liebig condensers, Soxhlet extractors, separatory funnels) can be placed directly on any physical surface in the open world (benches, rocks, forest ground, clandestine barns).
2. **Environmental Coupling:** Field apparatuses respond to local wind (which can blow out alcohol burners), ambient rain (which cools distillation columns or contaminates unsealed vessels), and solar thermal flux (heating dark flasks).
3. **Portable Clandestine Infrastructure:** Players can construct and operate clandestine processing stations, makeshift fume scrubbers (bubblers through aqueous $\text{NaOH}$), and wood-fired retort distillation assemblies anywhere outside municipal jurisdiction.

## Formulas

### Pool Radius

The `pool_radius` formula is defined as:

`R_pool = sqrt(V_spill / (π × h_eq))`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `R_pool` | float64 | `0–R_max` | calculated | Pool radius in m |
| `V_spill` | float64 | `0–V_spill_max` | spill event | Spilled volume in L |
| `h_eq` | float64 | `h_min–h_max` | surface data | Equilibrium pool depth in m |
| `π` | constant | 3.14159265358979 | — | Pi |

**Output Range:** `R_pool ≥ 0`; a zero-volume spill produces a zero-radius pool.

### Evaporation Rate

The `evaporation_rate` formula is defined as:

`dm/dt = k_evap × A_pool × P_vap(T) / (R_specific × T)`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `dm/dt` | float64 | `≥ 0` | calculated | Mass loss rate in kg/s |
| `k_evap` | float64 | `0–1` | surface data | Mass-transfer coefficient |
| `A_pool` | float64 | `0–A_max` | calculated | Pool surface area in m² |
| `P_vap(T)` | float64 | `≥ 0` | chemical data | Vapour pressure at current temperature in Pa |
| `R_specific` | float64 | positive | chemical data | Specific gas constant |
| `T` | float64 | chemical model range | environment | Temperature in K |

**Output Range:** Non-negative; zero for non-volatile species.

### Reaction Progress on Surfaces

The `surface_reaction_progress` formula is defined as:

`ξ = k_surf × A_contact × [A]^α × [B]^β × exp(−Ea / (R × T)) × dt`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `ξ` | float64 | `≥ 0` | calculated | Extent of reaction in mol |
| `k_surf` | float64 | positive | reaction data | Surface rate constant |
| `A_contact` | float64 | `0–A_max` | calculated | Contact area in m² |
| `[A]`, `[B]` | float64 | `≥ 0` | spill state | Reactant concentrations |
| `α`, `β` | float64 | `0–3` | reaction data | Reaction orders |
| `Ea` | float64 | positive | chemical data | Activation energy |
| `R` | constant | 8.314 | — | Gas constant |
| `T` | float64 | chemical model range | environment | Temperature in K |
| `dt` | float64 | positive | simulation tick | Time step in s |

### Corrosion Depth

The `corrosion_depth` formula is defined as:

`D_corr = k_corr × t_exposure × f(pH, T)`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `D_corr` | float64 | `0–D_max` | calculated | Corrosion depth in mm |
| `k_corr` | float64 | `≥ 0` | surface data | Corrosion rate in mm/s |
| `t_exposure` | float64 | `≥ 0` | spill state | Exposure time in s |
| `f(pH, T)` | float64 | `0–5` | calculated | pH and temperature multiplier |

**Output Range:** Clamped at the material's total thickness; at that point the surface is `Breached`.

### Vapour Cloud Concentration

The `vapour_concentration` formula is defined as:

`C(x, y, z) = m_rel / (2π σ_y σ_z u) × exp(−y² / (2σ_y²)) × exp(−z² / (2σ_z²))`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `C` | float64 | `0–C_sat` | calculated | Concentration at point in kg/m³ |
| `m_rel` | float64 | `≥ 0` | spill state | Released mass in kg |
| `σ_y`, `σ_z` | float64 | positive | dispersion data | Dispersion coefficients in m |
| `u` | float64 | `> 0` | environment | Wind speed in m/s |
| `x`, `y`, `z` | float64 | world bounds | environment | Position in m |

### Hazard Persistence

The `residue_persistence` formula is defined as:

`M_residue(t) = M_0 × exp(−k_res × t) + M_stain`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `M_residue(t)` | float64 | `M_stain–M_0` | calculated | Residue mass at time t in kg |
| `M_0` | float64 | `≥ 0` | spill state | Initial residue mass |
| `k_res` | float64 | `≥ 0` | surface data | Decay rate in 1/s |
| `M_stain` | float64 | `≥ 0` | surface data | Permanent stain mass |
| `t` | float64 | `≥ 0` | simulation | Elapsed time in s |

**Output Range:** Never below `M_stain`; a permanent stain persists indefinitely.

### Barometric Pressure with Elevation

The `barometric_pressure` formula is defined as:

`P_atm(z) = P_0 × exp(−(M_air × g × z) / (R × T_ambient))`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `P_atm(z)` | float64 | `50,000–105,000` | calculated | Atmospheric pressure at elevation z in Pa |
| `P_0` | constant | 101325.0 | physical constant | Sea-level standard atmospheric pressure in Pa |
| `M_air` | constant | 0.0289644 | physical constant | Molar mass of dry air in kg/mol |
| `g` | constant | 9.80665 | physical constant | Gravitational acceleration in m/s² |
| `z` | float64 | `-500–5000` | open-world elevation | Altitude above sea level in m |
| `R` | constant | 8.3144626 | physical constant | Universal gas constant in J/(mol·K) |
| `T_ambient` | float64 | `250–330` | environment | Local ambient temperature in K |

### Boiling Point Elevation / Depression (Clausius-Clapeyron)

The `boiling_point_altitude` formula is defined as:

`T_boil(P) = 1 / (1 / T_boil0 − (R × ln(P_atm(z) / P_0)) / ΔH_vap)`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `T_boil(P)` | float64 | `270–600` | calculated | Effective boiling point at local ambient pressure in K |
| `T_boil0` | float64 | positive | chemical data | Standard boiling point at 101.325 kPa in K |
| `P_atm(z)` | float64 | positive | calculated | Current local ambient barometric pressure in Pa |
| `P_0` | constant | 101325.0 | physical constant | Standard reference pressure in Pa |
| `ΔH_vap` | float64 | positive | chemical data | Enthalpy of vaporization in J/mol |
| `R` | constant | 8.3144626 | physical constant | Universal gas constant in J/(mol·K) |

### Bio-Nitrate Leaching & Crystallization Yield

The `bionitrate_yield` formula is defined as:

`M_KNO3 = M_feedstock × w_nitrogen × η_nitrification × (M_mol_KNO3 / M_mol_N) × η_lixiviation × η_cryst`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `M_KNO3` | float64 | `≥ 0` | calculated | Recovered pure potassium nitrate mass in kg |
| `M_feedstock` | float64 | `> 0` | player action | Mass of cured organic nitrogenous feedstock in kg |
| `w_nitrogen` | float64 | `0.01–0.15` | material data | Mass fraction of elemental nitrogen in feedstock |
| `η_nitrification` | float64 | `0.40–0.90` | bacterial kinetics | Aerobic bacterial conversion efficiency ($NH_4^+ \to NO_3^-$) |
| `M_mol_KNO3` | constant | 101.1032 | physical constant | Molar mass of $KNO_3$ in g/mol |
| `M_mol_N` | constant | 14.0067 | physical constant | Molar mass of elemental $N$ in g/mol |
| `η_lixiviation` | float64 | `0.60–0.95` | process tuning | Water leaching extraction efficiency through wood ash |
| `η_cryst` | float64 | `0.50–0.88` | solubility curves | Fractional crystallization yield from cooling saturated solution |

## Edge Cases

- **Permanganate + acid + organic outside:** The oxidation reaction class fires, producing heat, gas, and a persistent brown residue on the surface. The surface is scorched; nearby combustibles may ignite per the fire model. The player is accountable for the event.
- **Spill on a slope:** The pool model adds a `RunoffCoefficient` term; liquid travels downhill and can enter drains, water bodies, or other players' spaces.
- **Spill into a water body:** A plume model dilutes and transports the species; downstream water-quality sensors register the event.
- **Spill on skin:** Handled by `safety-accidents.md`. This system supplies the event and the chemical's `FExposureResponse`; the injury track owns the outcome.
- **Spill on an animal:** Animals have their own exposure model (simpler, fewer organ targets). The consequence is modelled, not rewarded.
- **Spill in a fume hood:** The hood's containment captures vapour; the liquid still reacts with the hood's surface.
- **Spill in rain:** Dilution and runoff happen per the water model; the spill shrinks and may create a downstream event.
- **Spill on a live electrical system:** Conductivity data determines whether a short or fire is triggered.
- **Simultaneous spills of incompatible chemicals:** They react where they meet, per the same reaction engine.
- **Save during an active spill event:** The spill's full state is serialised. On load, the event resumes from the same state.
- **Creative Mode:** All world chemistry remains active; God Mode protects the player character only, not the world.

## Dependencies

- **Upstream (Depends on):**
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — kinetic rates, Arrhenius/Eyring parameters, enthalpy of reaction, and thermodynamic equilibrium on open surfaces.
  - `Glassware Physics` (`design/gdd/glassware-physics.md`) — breakage events release liquid volumes into the world as `FWorldChemical`.
  - `Inventory System` (`design/gdd/inventory-system.md`) — pouring, dropping, or discarding chemicals from player inventory.
  - `Open World` (`design/gdd/open-world.md`) — terrain materials, physical surfaces, weather (rain, wind), water bodies, and region streaming boundaries.
- **Downstream (Depended on by):**
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — skin contact, inhalation of vapour clouds, chemical burns, contamination tracks.
  - `Storyline & Quests` (`design/gdd/storyline-quests.md`) — forensic evidence, environmental compliance investigations, contamination cleanup objectives.

## Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `SurfaceTensionDamping` | float64 | $0.05$ | $0.01 - 0.20$ | Resistance factor opposing liquid radial spread across rough substrates |
| `RainDilutionRatePerMm` | float64 | $0.15\text{ s}^{-1}$ | $0.05 - 0.50\text{ s}^{-1}$ | Concentration reduction per mm/hr of precipitation falling on outdoor pools |
| `AcidCorrosionRateConcrete` | float64 | $0.02\text{ mm/min}$ | $0.005 - 0.100\text{ mm/min}$ | Physical depth erosion rate of concrete floor tiles under concentrated acids |
| `MaxActiveWorldSpills` | int32 | $256$ | $64 - 1024$ | Maximum number of concurrent simulated chemical spill instances across streamed regions |
| `VaporCloudDissipationRate` | float64 | $0.08\text{ s}^{-1}$ | $0.02 - 0.30\text{ s}^{-1}$ | Rate at which airborne toxic plumes disperse into the ambient atmosphere |

## Acceptance Criteria

Implement as deterministic Unreal Automation Specs under `Labcraft.WorldChemistry.*`.

1. **GIVEN** 1 L of water spilled on flat concrete, **WHEN** the pool model runs, **THEN** `R_pool` is within 5% of the analytical value for `h_eq`.
2. **GIVEN** a volatile solvent spilled indoors at 20 °C, **WHEN** evaporation runs for 60 s, **THEN** the remaining mass matches the analytical integral to within 1%.
3. **GIVEN** an acid spilled on concrete, **WHEN** the corrosion model runs, **THEN** `D_corr` increases monotonically and the surface reaches `Breached` at the predicted time.
4. **GIVEN** a strong oxidiser spilled with an organic fuel, **WHEN** the oxidation class fires, **THEN** heat, gas, and residue are produced and the surface is scorched.
5. **GIVEN** a permanganate + concentrated sulfuric acid + organic spill on outdoor pavement, **WHEN** the event resolves, **THEN** the outcome is a violent oxidation with heat, gas, and persistent brown residue — and no named recipe is stored in the save.
6. **GIVEN** a sodium spill on wet ground, **WHEN** the water-reactive class fires, **THEN** hydrogen is produced and ignition is evaluated per the fire model.
7. **GIVEN** a rain event over a spill, **WHEN** the water model runs, **THEN** the spill dilutes, shrinks, and produces a downstream water-quality event.
8. **GIVEN** a spill on a slope, **WHEN** the runoff model runs, **THEN** the pool migrates downhill at the predicted rate.
9. **GIVEN** a spill reaching a drain, **WHEN** the transport model runs, **THEN** a water-body plume event is created downstream.
10. **GIVEN** a skin contact event, **WHEN** the exposure is delivered, **THEN** `safety-accidents.md`'s injury track receives the event and this system does not duplicate the injury calculation.
11. **GIVEN** an animal contact event, **WHEN** the exposure is delivered, **THEN** the animal's simplified exposure model runs and the consequence is applied.
12. **GIVEN** a spill in a fume hood, **WHEN** the event resolves, **THEN** vapour is contained and the liquid still reacts with the hood surface.
13. **GIVEN** two incompatible spills that meet, **WHEN** the reaction engine runs, **THEN** they react per the same rules as a bench reaction.
14. **GIVEN** a save made during an active spill, **WHEN** the save is loaded, **THEN** the spill resumes from identical state and the outcome is deterministic.
15. **GIVEN** a cleaned spill, **WHEN** the surface is inspected, **THEN** residue matches the cleanup quality score.
16. **GIVEN** a permanent-stain chemical, **WHEN** the residue model runs to equilibrium, **THEN** `M_residue` converges to `M_stain` and never below it.
17. **GIVEN** a vapour cloud, **WHEN** a character enters it, **WHEN** the concentration exceeds the exposure threshold, **THEN** a respiratory exposure event is generated.
18. **GIVEN** a spill on a live electrical panel, **WHEN** the conductivity model runs, **THEN** a short or fire is triggered per the data.
19. **GIVEN** a region streaming boundary, **WHEN** a spill crosses it, **THEN** the spill's state is preserved and continues to evolve on load.
20. **GIVEN** Creative Mode with God Mode on, **WHEN** the player spills a corrosive on themselves, **THEN** the player takes no injury but the world still reacts.
21. **GIVEN** a forensic investigation, **WHEN** residue is sampled, **THEN** the instrument identifies the species and the chain-of-custody links it to the source batch.
22. **GIVEN** an NPC witness, **WHEN** a visible spill occurs, **THEN** the NPC's reaction (alarm, avoidance, report) is driven by the reputation system.
23. **GIVEN** a spill that fully evaporates, **WHEN** the cull rule runs, **THEN** the actor is removed and the event is logged.
24. **GIVEN** a spill that fully reacts, **WHEN** the cull rule runs, **THEN** the products are tracked as new world chemicals.
25. **GIVEN** a spill that is fully absorbed, **WHEN** the cull rule runs, **THEN** the absorbent becomes a hazardous waste item.
26. **GIVEN** a spill on vegetation, **WHEN** the uptake model runs, **THEN** the plant's health declines per the data.
27. **GIVEN** a spill on soil, **WHEN** the groundwater model runs over long time, **THEN** the contamination migrates per the data.
28. **GIVEN** a light-sensitive spill, **WHEN** the photolysis model runs, **THEN** the species degrades at the predicted rate.
29. **GIVEN** a spill in a cold environment, **WHEN** the temperature model runs, **THEN** the evaporation rate drops per the formula.
30. **GIVEN** a spill in a hot environment, **WHEN** the temperature model runs, **THEN** the evaporation rate rises and ignition may be evaluated.
31. **GIVEN** a spill on fabric, **WHEN** the absorption model runs, **THEN** the fabric retains contamination that transfers on contact.
32. **GIVEN** a spill on skin that is then washed, **WHEN** the decontamination runs, **THEN** the skin's contamination decreases per the model.
33. **GIVEN** a spill on glass, **WHEN** the surface model runs, **THEN** glass is inert unless the chemical is HF or a strong base, per data.
34. **GIVEN** a spill on plastic, **WHEN** the surface model runs, **THEN** swelling or attack is evaluated per the plastic's data.
35. **GIVEN** a spill on ceramic, **WHEN** the surface model runs, **THEN** the ceramic resists most acids but is attacked by HF, per data.
36. **GIVEN** a spill on sandstone, **WHEN** the surface model runs, **THEN** the stone stains and etches per data.
37. **GIVEN** a spill on grass, **WHEN** the vegetation model runs, **THEN** the grass dies back per the data.
38. **GIVEN** a spill on wood, **WHEN** the surface model runs, **THEN** the wood absorbs and may ignite if the chemical is flammable.
39. **GIVEN** a spill on asphalt, **WHEN** the surface model runs, **THEN** the asphalt is attacked by solvents per data.
40. **GIVEN** a spill on metal, **WHEN** the surface model runs, **THEN** corrosion is evaluated per the metal's data.
41. **GIVEN** a spill in a river, **WHEN** the plume model runs, **THEN** dilution and transport follow the dispersion formula.
42. **GIVEN** a spill in a storm drain, **WHEN** the transport model runs, **THEN** the event reaches the water body within the predicted time.
43. **GIVEN** a spill in a confined space, **WHEN** the vapour model runs, **THEN** concentration builds until ventilation or explosion limits are reached.
44. **GIVEN** a spill that is ignited, **WHEN** the fire model runs, **THEN** fire spreads to adjacent combustibles per the data.
45. **GIVEN** a spill that is extinguished, **WHEN** the fire model runs, **THEN** residue and smoke damage persist.
46. **GIVEN** a spill on a player's clothing, **WHEN** the clothing is removed, **THEN** the contamination transfers to the clothing item, not to the player's clean state.
47. **GIVEN** a spill on a player's skin under gloves, **WHEN** the gloves are removed, **WHEN** the contamination is revealed, **THEN** the injury track runs.
48. **GIVEN** a spill on a tool, **WHEN** the tool is used on another surface, **THEN** cross-contamination is tracked.
49. **GIVEN** a spill on a vehicle, **WHEN** the vehicle moves, **THEN** the spill is transported and may drip onto new surfaces.
50. **GIVEN** a spill on a floor in a lab, **WHEN** the facility damage model runs, **THEN** the lab may be suspended until cleanup.
51. **GIVEN** a spill that produces gas, **WHEN** the gas model runs, **THEN** the gas disperses and may trigger a detector or an alarm.
52. **GIVEN** a spill that produces an odour, **WHEN** an NPC is downwind, **THEN** the NPC notices and reacts.
53. **GIVEN** a spill that is reported, **WHEN** the legal system runs, **THEN** the player faces consequences per the reputation and storyline systems.
54. **GIVEN** a spill that is cleaned by a skilled player, **WHEN** the cleanup is scored, **THEN** the player gains skill XP and the surface returns to its prior state.