# Safety & Accidents

## Summary

Safety & Accidents turns laboratory hazards into recoverable, legible simulation consequences across three independent tracks: contamination carried by people, equipment and surfaces; injuries that temporarily change player capability; and persistent facility incidents or component damage. It rewards preparation, correct containment and verification without collapsing the experience into a single health bar or a punitive fail state. Every exposure is species-aware, every protection layer is hazard-specific, and even the most severe outcome leads to treatment, recovery and continued play rather than death or game over.

> **Quick reference** — Layer: `Feature` · Priority: `MVP` · Key dependencies: [Glassware Physics](glassware-physics.md), [Reaction Engine](reaction-engine.md), [World Chemistry](world-chemistry.md), [Inventory System](inventory-system.md)

## Overview

The system consumes hazard events from reactions, broken apparatus, spills and environmental simulation, then resolves them through three independent state tracks. **Contamination** records chemical residue, biological contamination and radioactive contamination by species or class on player body zones, PPE layers, equipment and world surfaces. **Injury** records thermal burns, chemical burns/corrosion, inhalation injury, eye injury, glassware lacerations and acute systemic toxicity as separate conditions with severity, debuffs and recovery. **Facility damage** records damaged or broken equipment, fume-hood degradation or failure, floor spills, fires and pressure-vessel failures on the affected world objects. There is no aggregate health value and no conversion of these tracks into one another. A player may be uninjured but contaminated, injured in a clean room, or safe while a remote facility fire remains active.

The system depends on the following ownership boundaries:

- [Glassware Physics](glassware-physics.md) owns impact, fracture, shard and vessel-integrity results. Safety & Accidents converts those results into laceration, spill and facility-damage candidates.
- [Reaction Engine](reaction-engine.md) owns reaction state, temperature, pressure, species quantities and reaction hazard emission. Safety & Accidents snapshots protection and resolves consequences without changing reaction chemistry.
- [World Chemistry](world-chemistry.md), being authored in parallel, owns spatial chemical fields, floor and surface spill geometry, plume movement, environmental persistence and chemistry within a spill. Safety & Accidents owns exposure, contamination transfer, injury and response-state consequences produced by those fields.
- [Inventory System](inventory-system.md) owns equipment location, integrity and contamination axes, containers and atomic transfers. Safety & Accidents requests state changes but does not duplicate inventory records.

## Player Fantasy

The player is a capable laboratory practitioner who learns to read risk, choose appropriate controls and recover intelligently when an experiment goes wrong. Good preparation should feel like expertise rather than armour stacking: gloves may protect against one contact hazard but not another, a fume hood changes inhalation risk rather than making the room universally safe, and a contaminated glove can become the source of a later transfer. Accidents create stories, altered plans and visible consequences without deleting progress. A severe exposure may interrupt an experiment, require a hospital visit, reduce unbanked skill experience and leave a small scar penalty, but the player always returns and can rebuild.

Mastery comes from breaking positive feedback loops before they compound. The novice reacts to a visible spill; the expert notices a degraded hood, isolates the source, tracks secondary contamination and verifies the workspace before resuming. The simulation remains a game mechanic, not medical guidance: response choices are abstract verbs, chemical toxicity is communicated in qualitative tiers, and the system never presents real-world dosage or first-aid procedures.

## Detailed Rules

### 1. Independent State Tracks

Every `SafetyEvent` has a stable event ID, source entity ID, source-system event ID, simulation timestamp, location, hazard tags, species IDs or class IDs, exposure routes and deterministic random-stream position. One event may write to multiple tracks, but each write is an independent, auditable result.

| Track | Authoritative records | Required state | Prohibited shortcut |
|---|---|---|---|
| Contamination | One deposit per carrier, carrier zone and contaminant species/class | Contaminant category, species/class ID, abstract load `0–100`, outer/inner layer, persistence profile, discovery state | Subtracting from injury, representing all contaminants with one meter, or treating PPE as permanently clean |
| Injury | One condition per injury type, tissue/body zone and source event | Current and peak severity `0–100`, onset time, active exposure flag, debuffs, treatment/observation/verification state, scar eligibility | A shared health bar, hit points, death, or facility damage expressed as bodily damage |
| Facility damage | One component condition or incident entity per affected object or spatial region | Incident type, component state, propagation state, source, containment state, repair state, verification state | A single facility-health bar or automatic repair when a player recovers |

Track values never substitute for one another. Decontaminating a player does not heal an existing injury. Completing treatment does not clean PPE or repair a hood. Repairing a vessel does not remove its leaked surface deposit. Cross-track actions must name each intended mutation explicitly.

### 2. Safety Event Resolution Order

All consequences from one source event resolve as one ordered transaction:

1. Validate the source payload and resolve every chemical species to an exposure-response record.
2. Snapshot player position, contact zones, equipped PPE, engineering controls, PPE integrity and zone containment. Later breakage cannot retroactively change this snapshot.
3. Create or update facility incidents, including spills, fire nodes and failed components.
4. Deposit contamination on contacted player zones, PPE layers, equipment and surfaces.
5. Evaluate each injury candidate by exposure route and species using the snapshotted protection.
6. Apply inventory integrity and contamination requests atomically through the Inventory System.
7. Publish separate track notifications and persist the deterministic random-stream position.

If any payload field is invalid, the transaction is quarantined as a diagnostic event: no partial injury or contamination writes occur. Valid consequences from other source events continue normally.

Simultaneous source events are ordered by simulation timestamp, then source entity ID, then source-system event ID. This ordering is retained across save/load so repeated runs cannot reverse which event contaminated or broke an object first.

### 3. Contamination

Contamination is a transferable material state rather than damage. The three categories are:

- **Chemical residue:** keyed to exact chemical species or mixture composition where available. It may be corrosive, systemically toxic, reactive or inert.
- **Biological contamination:** keyed to biological agent or gameplay class, with persistence and transfer data supplied by its hazard profile.
- **Radioactive contamination:** keyed to radionuclide or radioactive class, with world-field movement and decay supplied by World Chemistry.

A carrier can be the player, a body zone, the outer or inner face of a PPE layer, an equipment item, a container, or a world surface. Multiple contaminants coexist as separate deposits. UI bands may summarise loads as `Trace`, `Present`, `Heavy` and `Saturated`, but simulation retains the underlying `0–100` load for each deposit. The summary bands never merge unlike species.

Contact transfer uses the source contaminant's data-defined transfer profile, contact route, material pair and carrier states. The transaction moves load from source to destination without creating material. Creation is allowed only from a declared reaction, leak or world-field source; destruction is allowed only through a declared neutralisation, decay, disposal or decontamination result. Failed or incompatible cleaning actions leave the deposit unchanged and explain why.

Gloves and other PPE have distinct outer and inner contamination faces. Contact first deposits on the outer face. Permeation, a breach, incompatible material or incorrect removal can create an inner-face deposit and then expose the player. A glove's protection fraction reduces risk but never erases the contaminant record. Handling another object with a contaminated outer face can transfer contamination even while the player remains uninjured.

A contamination record can be hidden from the player until detected by a suitable sensor, visible evidence or symptom event. Hidden state affects presentation only; transfer and persistence continue. Verification is a separate action from cleaning and is required before a carrier is marked `VerifiedClean`.

### 4. Species-Specific Chemical Exposure

Every chemical species that can reach the player requires an `FExposureResponse` data asset. A chemical-class asset is permitted only as a declared fallback for species without a bespoke record.

| `FExposureResponse` field | Type | Rule |
|---|---|---|
| `ChemicalSpeciesId` | stable ID | Exact-match key; empty only on a class fallback asset |
| `ChemicalClassId` | stable ID | Fallback key and validation category |
| `CorrosivityProfile` | curve/profile reference | Supplies game coefficients for pH, concentration, contact-time and tissue response |
| `SystemicToxicityTier` | enum | `Negligible`, `Low`, `Moderate`, `High`, or `Extreme`; an LD50 band is represented only by this coarse qualitative tier |
| `TargetOrgans` | gameplay-tag set | Selects debuff channels; it does not display a diagnosis |
| `ExposureRoutes` | gameplay-tag set | Contact, eye, inhalation or systemic routes that the species can affect |
| `RouteHazardFactors` | bounded data map | Supplies route-specific `H_i` values within the formula ranges |
| `PPEProtectionFractions` | bounded data map | Supplies `L_i` by PPE layer, hazard and route |
| `RequiredFirstResponse` | ordered action-tag set | Uses abstract actions only: `Irrigate`, `RemoveContaminatedClothing`, `SeekMedicalAttention` |
| `PersistenceAndTransferProfile` | profile reference | Connects contamination persistence and contact transfer to World Chemistry |

Resolution order is exact species, then declared chemical class, then `UnknownChemical`. The unknown profile uses conservative gameplay coefficients, marks the source unresolved and directs the player to the abstract `SeekMedicalAttention` action when injury is possible. It does not invent target organs or numerical toxicity.

No UI, log, data tooltip or test fixture may publish a numerical LD50, exposure limit, medical dose, procedural first-aid timing or step-by-step treatment. The qualitative toxicity tier is a balancing input and warning label, not advice. The three permitted response verbs are atomic game commands; their internal timers and effects are authored as balance data and are not presented as real-world instructions.

### 5. Injury Conditions and Consequences

The supported injury types are independent records:

1. `ThermalBurn`
2. `ChemicalBurnCorrosion`
3. `InhalationInjury`
4. `EyeInjury`
5. `GlassLaceration`
6. `AcuteSystemicToxicity`

Each condition has a current severity and peak severity from `0` to `100`. Severity is descriptive of gameplay impact, not a medical scale.

| Severity | State | Gameplay consequence |
|---|---|---|
| `0` | Clear | No active condition; historical record may remain |
| `1–24.999` | Minor | One local, low-intensity debuff; ordinary recovery flow |
| `25–49.999` | Moderate | Stronger local debuff; treatment and verification required |
| `50–74.999` | Serious | Multiple relevant debuffs; hospital visit is queued after the source is controlled |
| `75–100` | Critical | Hazardous interaction stops; hospital transfer occurs once immediate event resolution is stable |

At severity `100`, the player is incapacitated for the current interaction but is not dead. The system safely releases held interactions, preserves the experiment and world state, then enters hospital recovery. There is no death state, corpse, save deletion, campaign failure or game-over screen.

Debuffs are type-specific and data-driven. Thermal and chemical injuries may reduce handling speed or precision; inhalation injury may reduce exertion; eye injury may reduce visual clarity and fine-interaction assistance; laceration may reduce manual handling; systemic toxicity may reduce focus or stamina. Debuffs may make work slower but may not make every recovery or safety action impossible. The emergency response interface remains available regardless of debuff severity.

Treatment and observation can run concurrently. Recovery is complete only after the longer branch finishes and verification succeeds. Hospital transfer may advance simulation time, but it does not erase active reactions, facility incidents or contamination. Those states are resolved by their owning simulations or by explicitly assigned automation.

On hospital discharge, a bounded amount of unbanked experience is removed only from skills associated with the unsafe action. Achieved skill levels, unlocked recipes, certifications and banked experience are never lost. A condition whose peak severity meets its data-defined scar threshold may produce one scar through a seeded roll. Each scar applies one persistent `1–3%` penalty to a single relevant action channel, and all scar penalties on one channel are capped at `5%`. Scars never prevent an action, block progression or count as an unrecovered injury.

### 6. Corrosive Contact Curve

Skin, eye and other tissue contact with a corrosive uses the cumulative severity curve in the Formulas section. It is not a lookup table of real injuries. The inputs are the simulation's pH, normalised concentration, continuous contact duration, species-authored corrosivity and a tissue gameplay factor. The curve updates while contact remains active, preserving its peak value. Ending contact freezes further corrosive accumulation; it does not reverse severity already accrued.

Tissue factors distinguish exposed skin, eye, airway and other authored tissue classes for game balance. They are not medical predictions. A contact episode is limited to the curve's `300 s` evaluation window; unresolved longer contact remains at the resulting cap or is evaluated as a new contiguous segment with the prior severity carried forward. This segmentation avoids numerical overflow without resetting harm.

### 7. PPE and Engineering-Control Layers

The protection stack contains exactly these possible layers:

1. Gloves
2. Goggles
3. Face shield
4. Lab coat
5. Apron
6. Respirator
7. Fume hood
8. Blast shield

Each layer supplies a protection fraction `L_i` for the specific hazard, species or class, exposure route and body zone. A layer contributes only when it is present, correctly assigned to the interaction, operational, compatible with the hazard and positioned between source and target. Gloves, goggles, face shield, lab coat, apron and respirator are wearable inventory equipment. Fume hoods and blast shields are facility controls associated with the active workstation.

Protection combines multiplicatively and is capped by `M_cap`; protection values are never added directly. The cap ensures residual risk and prevents perfect immunity in normal play. A layer with no authored protection for the current hazard contributes `L_i = 0`. Damaged, breached, saturated, depleted or failed equipment uses its current state-specific value rather than its pristine value. The event snapshots all contributing values before consequence resolution.

PPE can itself become contaminated or damaged. Protection against initial contact and resistance to contamination transfer are separate profile fields. Reusing a contaminated layer can create a secondary event even if that layer protected the player during the original event.

### 8. Facility Damage and Active Incidents

Facility damage is component-based; there is no building-wide hit-point pool.

- **Equipment:** follows the Inventory System's `Operational`, `Damaged` and `Broken` integrity states. A safety event may request a transition but cannot silently repair it.
- **Fume hood:** has `Operational`, `Degraded` and `Failed` extraction states. Degraded state supplies reduced, hazard-specific protection. Failed state contributes no fume-hood protection and emits a facility warning.
- **Floor or surface spill:** is a spatial incident owned by World Chemistry and linked back to its Safety event. It remains active until containment, chemistry, collection or persistence rules resolve it and verification completes.
- **Fire:** occupies world fire nodes and propagates only to adjacent nodes whose World Chemistry profile reports an ignitable state. Each spread check uses the event's deterministic random stream. Fire can independently add thermal injury, contamination mobilisation and component damage.
- **Pressure-vessel failure:** transitions the vessel to `Broken` and emits the failure profile authored by Reaction Engine and Glassware Physics.
- **BLEVE:** a boiling-liquid expanding-vapour-explosion profile is permitted only when Reaction Engine reports the required pressure-vessel state and contents. It emits separate blast, thermal, projectile, spill and plume candidates; Safety resolves each candidate against its relevant protection. The label is a simulation event type, not procedural guidance.

A repaired component remains `VerificationPending` until its configured functional check completes. Repair does not resolve linked spills, fires, contamination or injuries. A facility incident is `Resolved` only when its source is controlled, propagation has stopped, component work is complete where required, and verification has passed.

### 9. Event Lifecycle and Recovery

Every event moves through the following lifecycle:

`Active` → `Controlled` → `Recovering` → `VerificationPending` → `Resolved`

- `Active`: the source or propagation can still create consequences.
- `Controlled`: the source no longer creates new consequences, but persistence and recovery remain.
- `Recovering`: treatment, observation, clean-up or repair timers run.
- `VerificationPending`: active work is complete but the relevant check has not passed.
- `Resolved`: all required per-track checks have passed.

Discovery is an independent flag, so an event can be `Active` but not yet discovered. A failed verification returns the relevant track to `Recovering` without changing already completed tracks.

`D_event` measures active-source time plus post-control persistence for one event segment. `T_recovery` measures overlapping treatment and observation followed by verification. For events affecting multiple tracks, each track owns its own recovery timer and verification. The parent Safety event resolves only when all child track records are resolved.

### 10. No-Game-Over Guarantee and Creative Mode

Normal, campaign and Creative play share the no-death rule. Severe injury may interrupt work, force a hospital visit, cost bounded unbanked skill XP, create a small scar penalty and allow unattended world processes to continue, but the player always recovers to a controllable state.

Creative Mode exposes an optional `GodMode` toggle:

- When `GodMode` is **on**, reaction and physics simulation continue for inspection, but newly emitted Safety events do not mutate contamination, injury or facility-damage tracks. Existing injuries continue recovering; existing facility and contamination records remain until explicitly reset or resolved.
- When `GodMode` is turned **off**, only source events at or after the toggle timestamp may create consequences. Suppressed events are never applied retroactively.
- Turning `GodMode` off does not enable death. There is no combination of mode and toggle state that produces a death or game-over outcome.

### 11. Save, Load and Determinism

A save captures all three tracks, parent/child event IDs, source payload references, current and peak severities, contamination carriers and faces, facility propagation state, event lifecycle, timers, abstract response actions, hospital state, scars, PPE snapshot, chemical-response asset IDs and random-stream positions.

On load, elapsed timers resume from saved simulation time. No recovery, spread or exposure tick may be applied twice. A save made during a reaction retains the ordering link between Reaction Engine and Safety events. If an exposure-response asset is missing on load, the condition remains quarantined and visible; the game uses `UnknownChemical` for future evaluation but does not rewrite the historical result.

### 12. Feedback Loops, Tuning and Validation

Three feedback loops are intentional:

- **Contamination loop:** a contaminated carrier can contaminate more carriers. It is dampened by conserved transfer, finite source load, detection, containment and mandatory verification.
- **Injury loop:** injury debuffs can make laboratory work slower. It is dampened by keeping emergency actions always available, preventing debuffs from increasing the current event's snapshotted hazard and guaranteeing hospital recovery.
- **Preparedness loop:** better PPE and controls reduce event frequency and severity. It is prevented from becoming immunity by hazard-specific compatibility, equipment state and `M_cap`.

All values are external data. The implementation must reject rather than silently clamp authoring data outside these safe ranges:

| Tuning control | Safe authoring range | Primary effect |
|---|---:|---|
| Base contamination rate `B_c` | `0–1 events/min` | Frequency before hazard and protection |
| Contamination hazard factor `H_c` | `0–3` | Species/environment intensity |
| Contact/transfer factor `T_c` | `0–2` | Route and contact opportunity |
| Zone containment `K_z` | `0–0.95` | Engineering containment independent of PPE |
| PPE cap `M_cap` | `0.50–0.95` | Maximum combined protection |
| Per-layer protection `L_i` | `0–0.95` | Hazard-specific layer contribution |
| Injury exposure `E_i` | `0–100` | Base injury input |
| Injury hazard and dose factors | `0–2` each | Species and route scaling |
| Scar penalty | `1–3%` each, `5%` channel cap | Persistent but non-blocking consequence |
| Hospital XP fraction | `0–0.10` | Bounded loss of unbanked XP |

Balance simulation must run at least `100,000` seeded events for each representative hazard/PPE profile, report track outputs separately, and assert: no death outcome; no negative contamination; no PPE result above `M_cap`; no XP loss beyond unbanked XP; and frame-exact equivalence after save/load from a mid-event checkpoint.

## Formulas

All coefficients below are game-balance abstractions. They are not medical or laboratory safety guidance.

### Stacked PPE Protection

**Named expression — `stacked_ppe_protection`:**

`M_s = min(M_cap, 1 − ∏(1 − L_i))`

The product includes only eligible layers from the eight-layer model. For no eligible layers, the empty product is `1`, so `M_s = 0`.

| Symbol | Type | Range | Description |
|---|---|---|---|
| `n` | int | `0–8` | Number of eligible protection layers for this hazard and route |
| `L_i` | float | `0–0.95` | Per-hazard protection fraction of eligible layer `i` in its current state |
| `M_cap` | float | `0.50–0.95` | Data-defined maximum combined protection for the hazard |
| `M_s` | float | `0–0.95` | Combined protection supplied to event-rate and severity formulas |

**Output range:** `M_s` is bounded by `0` and `M_cap`, and therefore by `0–0.95`. The minimum occurs with no eligible layers or all `L_i = 0`. The maximum `0.95` occurs only when `M_cap = 0.95` and the multiplicative combination reaches or exceeds `0.95`. The cap exists to preserve residual risk and avoid nominal immunity.

**Worked example:** Gloves provide `0.40`, a lab coat `0.20`, and a fume hood `0.60` against the evaluated route. Uncapped protection is `1 − (0.60 × 0.80 × 0.40) = 0.808`. With `M_cap = 0.80`, `M_s = 0.80`.

### Contamination Event Rate

**Named expression — `contamination_event_rate`:**

`R_c = B_c × H_c × T_c × (1 − M_s) × (1 − K_z)`

| Symbol | Type | Range | Description |
|---|---|---|---|
| `B_c` | float | `0–1 events/min` | Base contamination-event rate for the activity |
| `H_c` | float | `0–3` | Species, class or environmental hazard factor |
| `T_c` | float | `0–2` | Contact-route and transfer-opportunity factor |
| `M_s` | float | `0–0.95` | Combined PPE/control protection from `stacked_ppe_protection` |
| `K_z` | float | `0–0.95` | Zone-containment fraction not already represented by an eligible PPE layer |
| `R_c` | float | `0–6 events/min` | Event intensity passed to the seeded event scheduler |

**Output range:** `R_c` is bounded and not clamped. Its minimum is `0` when `B_c`, `H_c` or `T_c` is zero, or when a factor is otherwise authored to remove the opportunity. Its maximum is `6 events/min` at `B_c = 1`, `H_c = 3`, `T_c = 2`, `M_s = 0` and `K_z = 0`. `M_s` and `K_z` must represent distinct controls; the same fume hood cannot be counted in both.

**Worked example:** For `B_c = 0.20 events/min`, `H_c = 1.5`, `T_c = 1.2`, `M_s = 0.70` and `K_z = 0.25`, `R_c = 0.20 × 1.5 × 1.2 × 0.30 × 0.75 = 0.081 events/min`.

### Contamination Event Check

**Named expression — `contamination_event_probability`:**

`P_event = 1 − exp(−R_c × Δt / 60)`

| Symbol | Type | Range | Description |
|---|---|---|---|
| `R_c` | float | `0–6 events/min` | Contamination event intensity |
| `Δt` | float | `0.0167–5 s` | Fixed or accumulated scheduler interval |
| `P_event` | float | `0–0.3935` | Probability compared with one deterministic random draw for the interval |

**Output range:** `P_event` is mathematically bounded below by `0` and below `1`. Over the authorised input ranges it is `0–0.3935`; the minimum occurs at `R_c = 0`, and the maximum is approximately `1 − exp(−6 × 5 / 60) = 0.3935`. This conversion keeps outcomes consistent when scheduler intervals differ. Intervals longer than `5 s` must be subdivided rather than clamped.

**Worked example:** With `R_c = 0.081 events/min` and `Δt = 1 s`, `P_event = 1 − exp(−0.081/60) ≈ 0.001349`. The event occurs only if the next seeded draw is below that value.

### Injury Severity Index

**Named expression — `injury_severity_index`:**

`S_i = clamp(E_i × H_i × D_i × (1 − M_s) + S_prior, 0, 100)`

| Symbol | Type | Range | Description |
|---|---|---|---|
| `E_i` | float | `0–100` | Exposure magnitude supplied by the source event |
| `H_i` | float | `0–2` | Species- and route-specific hazard factor from `FExposureResponse` |
| `D_i` | float | `0–2` | Contact, dose-band or delivery factor; a gameplay abstraction, not a medical dose |
| `M_s` | float | `0–0.95` | Combined protection relevant to this injury candidate |
| `S_prior` | float | `0–100` | Current severity of the matching injury condition before this event |
| `S_i` | float | `0–100` | New severity of the matching injury condition |

**Output range:** `S_i` is explicitly clamped to `0–100`. The unclamped expression ranges from `0` to `500`; the minimum `0` occurs when exposure and prior severity are zero. The maximum output `100` occurs whenever the expression is at least `100`, including `E_i = 100`, `H_i = 2`, `D_i = 2`, `M_s = 0`, `S_prior = 100`. Clamping is required because severity drives a finite state scale; excess magnitude is retained in the event log for analytics but not converted into death.

**Worked example:** With `E_i = 40`, `H_i = 1.2`, `D_i = 0.75`, `M_s = 0.60` and `S_prior = 10`, the result is `clamp(40 × 1.2 × 0.75 × 0.40 + 10, 0, 100) = 24.4`.

### Event Duration

**Named expression — `safety_event_duration`:**

`D_event = T_source + clamp(D_base × P_h × (1 − C_r), D_min, D_max)`

| Symbol | Type | Range | Description |
|---|---|---|---|
| `T_source` | float | `0–3,600 s` | Time from event start until its source is controlled in this event segment |
| `D_base` | float | `0–1,800 s` | Profile-authored post-control base persistence |
| `P_h` | float | `0.25–4` | Hazard persistence factor |
| `C_r` | float | `0–0.95` | Effectiveness of completed containment actions |
| `D_min` | float | `0–60 s` | Profile-authored minimum post-control duration |
| `D_max` | float | `1–7,200 s`, `D_max ≥ D_min` | Profile-authored maximum post-control duration |
| `D_event` | float | `0–10,800 s` | Total active-source plus post-control event duration for one segment |

**Output range:** `D_event` is bounded to `0–10,800 s`. The minimum `0` requires `T_source = 0`, `D_base = 0` and `D_min = 0`. The maximum is `3,600 + 7,200 = 10,800 s` when source time and clamped persistence are maximal. An uncontrolled source lasting beyond `3,600 s` starts a linked continuation segment before the limit; it is never declared resolved merely because a cap was reached.

**Worked example:** With `T_source = 12 s`, `D_base = 60 s`, `P_h = 1.5`, `C_r = 0.50`, `D_min = 5 s` and `D_max = 300 s`, post-control persistence is `45 s`, so `D_event = 57 s`.

### Recovery Time

**Named expression — `injury_recovery_time`:**

`T_recovery = max(T_treat, T_observe) + T_verify`

| Symbol | Type | Range | Description |
|---|---|---|---|
| `T_treat` | float | `0–72 h` | Game treatment branch duration |
| `T_observe` | float | `0–168 h` | Game observation branch duration |
| `T_verify` | float | `0–24 h` | Final verification duration after both branches are complete |
| `T_recovery` | float | `0–192 h` | Total time until the injury condition can resolve |

**Output range:** `T_recovery` is bounded to `0–192 h`. The minimum `0` occurs when all inputs are zero. The maximum `192 h` occurs at `T_observe = 168 h` and `T_verify = 24 h`; `T_treat` may be any value up to `72 h` because treatment and observation overlap. Durations outside these authoring bounds are invalid rather than silently clamped.

**Worked example:** For `T_treat = 8 h`, `T_observe = 24 h` and `T_verify = 2 h`, `T_recovery = max(8, 24) + 2 = 26 h`.

### Corrosive Contact Severity Curve

**Named expression — `corrosive_contact_severity`:**

`S_cor(t) = clamp(S_start + K_cor × X_cor × (|pH − 7| / 7)^γ × C_n^α × W_tissue × t_contact^β × (1 − M_s), 0, 100)`

| Symbol | Type | Range | Description |
|---|---|---|---|
| `S_start` | float | `0–100` | Matching condition severity at the start of this contact segment |
| `K_cor` | float | `0–2` | Game severity coefficient from the corrosivity profile |
| `X_cor` | float | `0–1` | Species-specific corrosivity fraction from `FExposureResponse` |
| `pH` | float | `0–14` | Simulated pH of the contacting material |
| `γ` | float | `0.5–2` | Profile-authored pH-shape exponent |
| `C_n` | float | `0–1` | Concentration normalised to the chemical profile's simulation domain |
| `α` | float | `0.5–2` | Concentration-shape exponent |
| `W_tissue` | float | `0.5–2` | Gameplay weighting for exposed skin, eye, airway or other tissue class |
| `t_contact` | float | `0–300 s` | Continuous contact time in this evaluation segment |
| `β` | float | `0.5–1.5` | Contact-time shape exponent |
| `M_s` | float | `0–0.95` | Relevant combined protection |
| `S_cor` | float | `0–100` | Current chemical-burn/corrosion severity |

**Output range:** `S_cor` is explicitly clamped to `0–100`. The minimum `0` occurs with `S_start = 0` and any zero damage-driving term, including `X_cor = 0`, `C_n = 0`, or `t_contact = 0`. The unclamped upper value exceeds `100` at maximum inputs, so the maximum output is `100`; excess is logged but never converted into death. The pH term reaches `1` at `pH = 0` or `14` and `0` at `pH = 7`. A profile for which aqueous pH is not meaningful must provide a simulation pH proxy and is flagged as an approximation; it may not bypass species-specific `X_cor`.

**Worked example:** With `S_start = 8`, `K_cor = 0.6`, `X_cor = 0.8`, `pH = 2`, `γ = 1`, `C_n = 0.5`, `α = 1`, `W_tissue = 1.5`, `t_contact = 30 s`, `β = 1` and `M_s = 0.60`, the added severity is approximately `3.09`, giving `S_cor ≈ 11.09`.

### Hospital Skill XP Loss

**Named expression — `hospital_skill_xp_loss`:**

`XP_loss = floor(min(XP_unbanked, XP_unbanked × P_hospital × S_peak / 100))`

| Symbol | Type | Range | Description |
|---|---|---|---|
| `XP_unbanked` | int | `0–100,000 XP` | Unbanked XP in the skill associated with the unsafe action |
| `P_hospital` | float | `0–0.10` | Data-defined maximum hospital-loss fraction |
| `S_peak` | float | `0–100` | Peak severity of the hospital-triggering condition |
| `XP_loss` | int | `0–10,000 XP` | Whole unbanked XP removed at discharge |

**Output range:** `XP_loss` is bounded to `0–10,000 XP` over the authorised ranges and can never exceed `XP_unbanked`. The minimum `0` occurs when unbanked XP, loss fraction or peak severity is zero. The maximum `10,000` occurs at `XP_unbanked = 100,000`, `P_hospital = 0.10` and `S_peak = 100`. Flooring ensures deterministic whole XP. Achieved levels and banked XP are outside the expression and cannot be reduced.

**Worked example:** With `XP_unbanked = 2,400`, `P_hospital = 0.06` and `S_peak = 80`, `XP_loss = floor(2,400 × 0.06 × 0.80) = 115 XP`.

## Edge Cases

- **Spill on a shared surface:** The surface owns one deposit per contaminant. Each contact is processed in deterministic order and moves only available load. Two players touching on the same frame cannot each receive the pre-transfer amount. Cleaning the surface does not clean previously contaminated carriers.
- **Contamination transfer through gloves:** Outer-face contamination, material permeation and physical breach are evaluated separately. A penetrated deposit is placed on the inner face before player contact is evaluated. Removing or storing contaminated gloves can cause a new transfer event; the original event is not rewritten.
- **Secondary contamination:** A clean object touched by a contaminated carrier becomes a new carrier linked to the original event. Further transfers preserve the event ancestry. Detection or treatment of the first player does not reveal or remove secondary deposits automatically.
- **Fire spread:** A fire spreads only across World Chemistry adjacency links that report an ignitable state. Removing one node does not extinguish already ignited neighbours. Simultaneous spread and suppression use the global event ordering rules and the saved random stream.
- **Pressure-vessel BLEVE:** One qualifying vessel failure creates one parent BLEVE event with separate blast, thermal, projectile, spill and plume children. A blast shield can affect blast/projectile protection without reducing thermal or inhalation exposure unless its profile explicitly supports those hazards. Vessel destruction is applied once.
- **Radioactive plume:** World Chemistry owns plume advection, ventilation interaction and decay; Safety samples exposure by location and time and writes radioactive contamination separately for each carrier. A respirator may affect an authored inhalation route but cannot remove external or surface contamination. Leaving the plume stops new airborne exposure but does not clear deposited contamination.
- **Injury during a reaction:** The reaction continues under Reaction Engine ownership. If incapacity releases an interaction, the release command is timestamped after the injury transaction. Automation may control the reaction only if it was configured before the incident; the Safety system does not invent a successful quench.
- **Save mid-injury:** Save/load retains current and peak severity, active-contact duration, treatment and observation progress, hospital queue, verification state and random-stream position. The first post-load tick advances from saved simulation time and cannot repeat the tick that preceded the save.
- **Missing or changed exposure asset:** A missing asset routes future evaluation to `UnknownChemical` and raises a blocking content diagnostic. Existing saved outcomes retain their stored coefficients and asset version so balance changes cannot mutate history mid-recovery.
- **Multiple species in one mixture:** Each species resolves through its own `FExposureResponse`. Conditions of the same injury type accumulate in deterministic species-ID order through `S_prior`; contamination remains species-separated. No species is replaced by a mixture-average toxicity tier.
- **Failed decontamination:** An incompatible or interrupted game action consumes only resources explicitly marked as spent, leaves unresolved deposits active and returns to `Recovering`. It cannot mark a carrier clean merely because its timer elapsed.
- **Fume-hood failure during exposure:** Events timestamped before failure use the pre-failure snapshot. Events at or after the failure use the failed value. The failure itself may emit a new release candidate but does not retroactively alter resolved injuries.
- **Severity reaches 100 while already hospitalised:** The condition remains capped at `100`, peak excess is logged for analytics, and recovery timing is recalculated from the authorised profile. No death or second player entity is created.
- **Creative Mode God Mode:** Turning God Mode on suppresses new track mutations from that timestamp but does not erase existing states. Turning it off never replays suppressed events. Existing saves remain valid in either state, and neither state enables death.

## Dependencies

- **Upstream (Depends on):**
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — supplies kinetic runaway triggers, exothermic thermal spikes ($dT/dt$), and decomposition overpressures.
  - `Glassware Physics` (`design/gdd/glassware-physics.md`) — detects vessel physical rupture, implosion thresholds ($P_{critical}$), and sharp shrapnel ejection vectors.
  - `World Chemistry` (`design/gdd/world-chemistry.md`) — calculates open-world spill spread, chemical aerosolization, toxic vapor plumes, and biological tissue exposure.
- **Downstream (Depended on by):**
  - `Inventory & Equipment` (`design/gdd/inventory-system.md`) — checks PPE integrity degradation, chemical attack on glove materials, and respirator filter exhaustion.
  - `Character Customization & RPG Systems` (`design/gdd/character-customization.md`) — applies health point reduction ($HP_{max}$ based on CON), systemic poisoning status effects, and dexterity tremor penalties from chemical shock.
  - `Tutorial & Mentor System` (`design/gdd/tutorial-system.md`) — hooks safety interlocks, fire extinguisher drills, eye wash station training, and emergency shower response sequences.

## Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `ThermalShockThresholdCPerSec` | float64 | $50.0\ ^\circ\text{C/s}$ | $20.0 - 100.0\ ^\circ\text{C/s}$ | Rate of temperature change triggering catastrophic borosilicate fracture |
| `EtherPeroxideExplosionMolarity`| float64 | $0.10\text{ M}$ | $0.02 - 0.50\text{ M}$ | Peroxide concentration threshold in old ether initiating detonation upon heating |
| `AcidCorrosionRateSkinMmPerSec` | float64 | $0.05\text{ mm/s}$ | $0.01 - 0.20\text{ mm/s}$ | Penetration speed of concentrated acid into unprotected dermal tissue |
| `VaporInhalationToxicDelaySec` | float64 | $2.0\text{ s}$ | $0.5 - 5.0\text{ s}$ | Grace period before toxic gas inhalation inflicts respiratory damage |
| `HospitalRecoveryTimeMaxMin` | float64 | $15.0\text{ min}$ | $2.0 - 60.0\text{ min}$ | Maximum real-time wait or game-time duration for critical injury discharge |

## Acceptance Criteria

1. **Labcraft.Safety.Tracks.IndependentRecords** — **GIVEN** one source event can contaminate a player, injure them and break equipment, **WHEN** it resolves, **THEN** it creates three separately addressable track records with the same parent event ID.
2. **Labcraft.Safety.Tracks.NoCrossHealing** — **GIVEN** a player is contaminated and injured, **WHEN** the injury completes recovery, **THEN** contamination remains unchanged until its own resolution action succeeds.
3. **Labcraft.Safety.Tracks.NoCrossRepair** — **GIVEN** a player recovers while a linked hood is failed, **WHEN** recovery completes, **THEN** the hood remains failed and verification-pending repair is still required.
4. **Labcraft.Safety.Tracks.NoUnifiedHealth** — **GIVEN** all three tracks contain active records, **WHEN** state is serialised or displayed, **THEN** no aggregate health or facility-health value is generated.
5. **Labcraft.Safety.Contamination.ThreeCategories** — **GIVEN** chemical, biological and radioactive sources, **WHEN** deposits are created, **THEN** each retains its category and species/class identity as a separate record.
6. **Labcraft.Safety.Injury.AllTypes** — **GIVEN** fixtures for all supported injury sources, **WHEN** they resolve, **THEN** the system can create thermal burn, chemical burn/corrosion, inhalation injury, eye injury, glass laceration and acute systemic toxicity records.
7. **Labcraft.Safety.Facility.AllTypes** — **GIVEN** fixtures for equipment breakage, hood failure, floor spill, fire and pressure-vessel failure, **WHEN** they resolve, **THEN** each creates the correct component or incident state without a facility hit-point pool.
8. **Labcraft.Safety.Recovery.NoGameOver** — **GIVEN** any non-Creative safety event, **WHEN** its consequence reaches maximum severity, **THEN** the player enters recovery and no death, campaign failure or game-over state is produced.
9. **Labcraft.Safety.Recovery.SeverityHundred** — **GIVEN** an injury expression at or above `100`, **WHEN** severity is committed, **THEN** it is capped at `100`, interaction is safely released and hospital recovery is queued.
10. **Labcraft.Safety.Recovery.PlayerReturns** — **GIVEN** a critical injury with valid treatment, observation and verification data, **WHEN** all recovery phases complete, **THEN** the same player entity returns to a controllable state.
11. **Labcraft.Safety.Recovery.XPLossBounded** — **GIVEN** a hospital discharge with unbanked skill XP, **WHEN** XP loss is applied, **THEN** it matches `hospital_skill_xp_loss` and does not alter banked XP, achieved levels or unlocks.
12. **Labcraft.Safety.Recovery.ScarsBounded** — **GIVEN** multiple scars affect one action channel, **WHEN** their modifiers are aggregated, **THEN** each is `1–3%`, the channel total is no more than `5%`, and the action remains available.
13. **Labcraft.Safety.Exposure.ExactSpecies** — **GIVEN** an exact species and matching `FExposureResponse`, **WHEN** exposure resolves, **THEN** that asset is used instead of its chemical-class fallback.
14. **Labcraft.Safety.Exposure.ClassFallback** — **GIVEN** no exact species asset but a declared class asset, **WHEN** exposure resolves, **THEN** the class asset is used and the fallback is recorded.
15. **Labcraft.Safety.Exposure.UnknownFallback** — **GIVEN** neither species nor class asset resolves, **WHEN** exposure is evaluated, **THEN** `UnknownChemical` is used, the source is marked unresolved and no target organs are invented.
16. **Labcraft.Safety.Exposure.QualitativeLD50** — **GIVEN** an exposure-response asset and player-facing inspection, **WHEN** systemic toxicity is shown, **THEN** only the qualitative tier appears and no numerical LD50 or medical dose is exposed.
17. **Labcraft.Safety.Exposure.AbstractResponses** — **GIVEN** any chemical exposure asset, **WHEN** required first response is read, **THEN** it contains only `Irrigate`, `RemoveContaminatedClothing` and/or `SeekMedicalAttention` action tags and no procedural instructions.
18. **Labcraft.Safety.Corrosion.PHDriven** — **GIVEN** otherwise equal corrosive-contact inputs with different simulated pH distance from `7`, **WHEN** severity is evaluated, **THEN** the pH term changes the result according to `corrosive_contact_severity`.
19. **Labcraft.Safety.Corrosion.ConcentrationDriven** — **GIVEN** otherwise equal contact inputs and two normalised concentrations, **WHEN** severity is evaluated, **THEN** the concentration exponent changes the result and zero concentration adds zero severity.
20. **Labcraft.Safety.Corrosion.DurationDriven** — **GIVEN** continuous corrosive contact, **WHEN** contact duration increases within a segment, **THEN** severity follows the time exponent and never decreases.
21. **Labcraft.Safety.Corrosion.TissueDriven** — **GIVEN** identical contact applied to two authored tissue classes, **WHEN** their different tissue factors are evaluated, **THEN** separate severity results are retained without presenting them as real medical predictions.
22. **Labcraft.Safety.Corrosion.ContactStops** — **GIVEN** a corrosive-contact condition, **WHEN** active contact ends, **THEN** further corrosive accumulation stops while accrued injury severity remains for recovery.
23. **Labcraft.Safety.PPE.AllLayers** — **GIVEN** definitions for gloves, goggles, face shield, lab coat, apron, respirator, fume hood and blast shield, **WHEN** the protection model is validated, **THEN** all eight and no undeclared ninth layer are addressable.
24. **Labcraft.Safety.PPE.HazardSpecific** — **GIVEN** one PPE layer has protection for splash but none for inhalation, **WHEN** both routes resolve, **THEN** its authored `L_i` is used for splash and `0` for inhalation.
25. **Labcraft.Safety.PPE.MultiplicativeStack** — **GIVEN** `L_i` values `0.40`, `0.20` and `0.60`, **WHEN** uncapped protection is calculated, **THEN** it equals `0.808` rather than their arithmetic sum.
26. **Labcraft.Safety.PPE.CapApplied** — **GIVEN** uncapped protection `0.808` and `M_cap = 0.80`, **WHEN** protection is committed, **THEN** `M_s = 0.80`.
27. **Labcraft.Safety.PPE.CurrentCondition** — **GIVEN** a breached or failed protection layer, **WHEN** an event snapshots PPE, **THEN** it uses the current state-specific `L_i` and preserves the layer's contamination state.
28. **Labcraft.Safety.Formula.EventRate** — **GIVEN** `B_c = 0.20`, `H_c = 1.5`, `T_c = 1.2`, `M_s = 0.70` and `K_z = 0.25`, **WHEN** contamination rate is calculated, **THEN** `R_c = 0.081 events/min`.
29. **Labcraft.Safety.Formula.NoDoubleCountedHood** — **GIVEN** a fume hood contributes as an eligible `L_i`, **WHEN** contamination rate is calculated, **THEN** the same hood is not also included in `K_z`.
30. **Labcraft.Safety.Formula.PriorSeverity** — **GIVEN** the injury-severity worked-example inputs, **WHEN** severity is calculated, **THEN** `S_i = 24.4` including `S_prior = 10`.
31. **Labcraft.Safety.Formula.EventDuration** — **GIVEN** the event-duration worked-example inputs, **WHEN** duration is calculated, **THEN** active-source and post-control time total `57 s`.
32. **Labcraft.Safety.Formula.ParallelRecovery** — **GIVEN** treatment `8 h`, observation `24 h` and verification `2 h`, **WHEN** recovery is calculated, **THEN** total recovery is `26 h`, not `34 h`.
33. **Labcraft.Safety.Recovery.VerificationRequired** — **GIVEN** treatment and observation are complete, **WHEN** verification is pending or fails, **THEN** the injury is not marked resolved.
34. **Labcraft.Safety.Contamination.CarrierSeparation** — **GIVEN** one species is present on player skin, glove outer face, equipment and a surface, **WHEN** records are queried, **THEN** four independent carrier records and loads are returned.
35. **Labcraft.Safety.Contamination.SharedSurface** — **GIVEN** two contacts with one shared contaminated surface at the same timestamp, **WHEN** transfer resolves, **THEN** deterministic ordering prevents both contacts from receiving the same pre-transfer load.
36. **Labcraft.Safety.Contamination.GloveTransfer** — **GIVEN** a contaminated glove with a permeation or breach result, **WHEN** transfer resolves, **THEN** an inner-face deposit is created before player exposure is evaluated.
37. **Labcraft.Safety.Contamination.SecondaryChain** — **GIVEN** a contaminated player touches a clean object that later touches another carrier, **WHEN** both transfers resolve, **THEN** the deposits retain ancestry to the original event without duplicating material.
38. **Labcraft.Safety.Contamination.FailedCleaning** — **GIVEN** an incompatible decontamination action, **WHEN** it completes, **THEN** the deposit remains active, the carrier is not `VerifiedClean`, and the failure reason is displayed.
39. **Labcraft.Safety.Facility.HoodFailure** — **GIVEN** a hood fails between two exposure timestamps, **WHEN** both events resolve, **THEN** the earlier event uses its pre-failure snapshot and the later event uses failed protection.
40. **Labcraft.Safety.Facility.FireSpread** — **GIVEN** a burning node with one ignitable and one non-ignitable neighbour, **WHEN** a seeded spread check succeeds, **THEN** only the ignitable neighbour receives a fire event.
41. **Labcraft.Safety.Facility.BLEVEChildren** — **GIVEN** Reaction Engine reports a qualifying pressure-vessel failure, **WHEN** the BLEVE profile resolves, **THEN** one parent event emits distinct blast, thermal, projectile, spill and plume candidates and destroys the vessel once.
42. **Labcraft.Safety.Facility.RadioactivePlume** — **GIVEN** a player leaves a radioactive plume with deposited contamination, **WHEN** airborne exposure stops, **THEN** no new plume exposure accrues but existing carrier contamination persists.
43. **Labcraft.Safety.Reaction.InjuryDuringRun** — **GIVEN** an injury occurs during an active reaction, **WHEN** the player becomes incapacitated, **THEN** Reaction Engine continues and Safety issues no invented quench or successful chemistry result.
44. **Labcraft.Safety.Glassware.FractureIntegration** — **GIVEN** Glassware Physics reports fracture, shards and a contents spill, **WHEN** Safety resolves the payload, **THEN** laceration, contamination and facility candidates are evaluated independently from the same source ID.
45. **Labcraft.Safety.Inventory.StateIntegration** — **GIVEN** equipment is contaminated and broken by one event, **WHEN** Inventory System accepts the atomic mutation, **THEN** contamination and integrity axes both persist without changing location state.
46. **Labcraft.Safety.Event.OrderedTransaction** — **GIVEN** one valid source payload, **WHEN** consequences resolve, **THEN** facility creation, contamination deposition, injury evaluation and inventory mutation occur in the specified order.
47. **Labcraft.Safety.Save.MidInjury** — **GIVEN** a save during active contact and incomplete recovery, **WHEN** it is loaded, **THEN** severity, contact duration, parallel timers, verification and hospital state resume without a duplicate tick.
48. **Labcraft.Safety.Save.RandomDeterminism** — **GIVEN** a save before fire spread or scar selection, **WHEN** the same save is loaded twice and advanced identically, **THEN** both runs produce frame-exact event outcomes and random-stream positions.
49. **Labcraft.Safety.Creative.GodModeOn** — **GIVEN** Creative Mode God Mode is on, **WHEN** reaction or physics hazards occur, **THEN** simulation remains observable but no new contamination, injury or facility-damage mutation is committed.
50. **Labcraft.Safety.Creative.GodModeOff** — **GIVEN** God Mode is turned off after suppressed hazards, **WHEN** play continues, **THEN** only events at or after the toggle can mutate tracks and death remains unavailable.
51. **Labcraft.Safety.Presentation.NotFirstAidManual** — **GIVEN** every Safety UI panel, tooltip and log, **WHEN** content is scanned, **THEN** it contains no numerical LD50, medical dose, exposure limit, procedural timing or actionable first-aid instruction.
52. **Labcraft.Safety.Presentation.TrackSpecific** — **GIVEN** simultaneous contamination, injury and facility incidents, **WHEN** warnings are displayed, **THEN** each warning names its track, source and required abstract game action without presenting one health bar.
53. **Labcraft.Safety.Event.SimultaneousOrder** — **GIVEN** multiple events share a timestamp, **WHEN** they resolve before and after save/load, **THEN** source entity ID and source-system event ID produce the same total ordering.
54. **Labcraft.Safety.Data.InvalidRangeBlocked** — **GIVEN** an authored safety value outside a declared formula or tuning range, **WHEN** data validation runs, **THEN** the asset is rejected with its field and valid range rather than silently clamped.
