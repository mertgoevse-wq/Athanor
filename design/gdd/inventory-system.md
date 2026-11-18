# Inventory System

> **Status**: Draft — Awaiting Approval
> **Author**: Labcraft Design Team
> **Last Updated**: 2026-11-17
> **Target Engine**: Unreal Engine 5.4
> **Test Framework**: Unreal Automation Spec

## Summary

The inventory system combines discrete equipment slots with mass- and volume-constrained chemical storage using real, data-driven densities. It gives players clear resource budgets while preserving chemical mass, equipment condition, reaction outputs, and transfers between characters, vehicles, storage, and labs.

> **Quick reference** — Layer: `Feature` · Priority: `MVP` · Key deps: `Reaction engine, chemical-property data, equipment definitions, carrying/storage profiles`

## Overview

The inventory system tracks equipment as slot-bearing, mass-bearing items and chemicals as measured lots constrained by mass, volume, density, container compatibility, and carrying capacity. It integrates atomically with the reaction engine so reactants are reserved and consumed without duplication while products retain calculated mass, volume, temperature, purity, and mixture identity. Equipment definitions, chemical properties, capacity profiles, tolerances, state permissions, and disposal policies are data-driven rather than hardcoded.

## Player Fantasy

- **Immersion** — Loot is scientifically meaningful: a compact catalyst, dense reagent, contaminated tool, or damaged instrument changes what the player can safely carry and accomplish.
- **Understanding** — The player always sees equipment slots, carried mass, occupied chemical volume, and the limiting constraint before confirming a pickup or transfer.
- **Mastery** — Experienced players optimize loadouts, containers, vehicle storage, equipment condition, and reagent quantities to complete more work with less waste.
- **Bartle motivation** — Explorers collect rare chemicals and specialized apparatus; Killer-style optimizers master the resource model and dominate logistical constraints through superior planning, not combat.

## Detailed Rules

### Capacity and Slots

1. Every inventory owner uses a data-defined capacity profile containing equipment-slot capacity, mass capacity, volume capacity, and allowed item/container tags.
2. Equipment consumes its configured integer slot cost and contributes its current mass. Chemicals consume no equipment slots but contribute their lot mass and occupied volume.
3. Containers and equipment stored inside an inventory contribute their own mass and configured displacement. Their contents also contribute mass and volume.
4. A transaction succeeds only if all applicable slot, mass, volume, compatibility, and state checks pass within configured comparison tolerances.
5. An equipment item requiring multiple slots must fit in full; equipment is never accepted fractionally.
6. A chemical lot may be split only when the caller explicitly permits a partial transfer. The accepted and remaining portions must conserve mass and tracked volume.
7. Reducing a capacity profile never deletes existing contents. An over-capacity inventory rejects inbound or load-increasing operations but permits drop, consumption, cleanup, repair, and outbound transfer.
8. Chemicals, equipment, containers, and capacity totals use canonical units of kilograms, litres, degrees Celsius, and kilograms per litre at the inventory boundary.

### Stacking

1. Equipment stacks only when its definition permits stacking and all of the following match: definition ID, integrity state, contamination state, ownership tags, durability bucket, and modification set.
2. Chemical lots stack only when chemical or mixture ID, phase, purity tolerance, temperature tolerance, contamination tags, hazard tags, storage requirements, and container compatibility match.
3. Stacking is a lossless record merge: total mass and volume are conserved, and the merged density is recalculated from the merged totals.
4. An incompatible chemical is never silently mixed to save space. It requires a separate compatible vessel or the transaction fails without mutation.
5. Splitting a stack copies identity and state metadata while dividing mass, volume, and quantity according to the accepted fraction.

### Equipment States

Equipment has three independent state axes:

| Axis | States | Rules |
|---|---|---|
| Location | `Stored`, `Equipped`, `Installed`, `InUse` | Only `Stored` items transfer between owners. `Equipped` or `Installed` items may enter `InUse`; ending use returns them to their prior location state. |
| Integrity | `Operational`, `Damaged`, `Broken` | `Operational` is unrestricted. `Damaged` may be used only when its definition allows damaged operation. `Broken` cannot be equipped, installed, or used. |
| Contamination | `Clean`, `Contaminated` | Contaminated equipment may be stored or transferred in compatible containment but cannot begin use until cleaned unless its definition explicitly permits that contamination class. |

- State-changing operations are atomic and validated against the destination, apparatus, and equipment definition.
- Equipment already `InUse` cannot be transferred, stacked, repaired, or discarded.
- Cleaning changes only contamination state. Repair changes only integrity state. Neither operation silently changes location state.
- Damage, breakage, and contamination events may occur during use; the resulting state is retained when use ends.

### Reaction-Engine Integration

1. Before a reaction starts, the reaction engine requests exact reactant lots and amounts. Inventory validates and reserves them atomically under a transaction ID.
2. Reserved quantities remain visible but unavailable to other transactions.
3. On reaction commit, only consumed quantities are removed. On cancellation, unconsumed reservations are released; consumed material is never recreated.
4. Reaction products enter inventory with the mass, volume or density, phase, temperature, purity, mixture identity, and hazard metadata supplied by the reaction engine.
5. If product storage cannot be resolved, the product remains in the apparatus until routed to compatible storage or waste; completion never duplicates or silently deletes it.
6. Repeated commit, rollback, or transfer requests with the same transaction ID are idempotent.

### Transfer and Auto-Discard

1. Manual pickup and transfer default to all-or-nothing. An explicit partial-transfer mode accepts only the maximum fitting chemical amount and leaves the remainder at the source.
2. Equipment is never auto-discarded.
3. Existing accepted inventory is never auto-discarded to make room for a new item.
4. Overflowing reaction output is first routed to a compatible, capacity-checked waste container.
5. Only uncontained incoming excess marked `AllowLoss` by data may be auto-discarded, and only when it is non-hazardous and no waste destination exists.
6. Hazardous, regulated, unique, quest-bound, or `NeverDiscard` material is never auto-discarded; it remains in the source apparatus and blocks transfer completion.
7. Cross-lab transfers reserve destination capacity before removing anything from the source. Destination failure rolls back both reservations.
8. Transfer results report accepted amount, remainder, limiting constraint, destination, and any routed waste or permitted loss.

### Persistence

1. Saves retain stable item/lot IDs, quantities, masses, volumes, states, container links, capacity profile IDs, and transaction IDs.
2. Load validates definitions and finite numeric ranges before rebuilding totals.
3. Unknown definitions or invalid records are preserved in quarantine rather than deleted or made usable.
4. A save during an active transaction retains enough reservation state for the reaction or transfer owner to commit or roll back exactly once after load.
5. Inventory ordering is deterministic: explicit player ordering first, then stable item or lot ID as the tie-breaker.

## Formulas

All examples are deterministic test fixtures, not production defaults.

### Density

The `density` formula is defined as:

`ρ = m / V`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `ρ` | float64 | `ρ_min–ρ_max` | calculated | Density in kg/L |
| `m` | float64 | `> 0–M_data_max` | inventory lot | Mass in kg |
| `V` | float64 | `> 0–V_data_max` | inventory lot | Volume in L |
| `ρ_min`, `ρ_max` | float64 | positive finite values | data file | Valid density bounds |

**Output Range:** `ρ_min` to `ρ_max`; zero, negative, non-finite, or out-of-range results are invalid.  
**Example:** `2.0 kg / 1.6 L = 1.25 kg/L`.

### Specific-Gravity Conversion

The `density_from_specific_gravity` formula is defined as:

`ρ = SG × ρ_water(T_ref)`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `ρ` | float64 | `ρ_min–ρ_max` | calculated | Chemical density in kg/L |
| `SG` | float64 | `> 0–SG_data_max` | chemical data file | Dimensionless specific gravity |
| `ρ_water(T_ref)` | float64 | positive finite value | reference-property data file | Water density at the stated reference temperature |
| `T_ref` | float64 | chemical data range | chemical data file | Reference temperature in °C |

**Output Range:** Chemical-property density bounds; no fixed water-density constant is hardcoded.  
**Example:** `SG = 0.800` and `ρ_water(20 °C) = 0.9982 kg/L` produce `0.79856 kg/L`.

### Temperature-Adjusted Density

The `temperature_adjusted_density` formula is defined as:

`ρ(T) = ρ_ref / (1 + β × (T - T_ref))`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `ρ(T)` | float64 | `ρ_min–ρ_max` | calculated | Density at current temperature |
| `ρ_ref` | float64 | positive finite value | chemical data file | Density at reference temperature |
| `β` | float64 | configured valid range | chemical data file | Volumetric expansion coefficient per °C |
| `T` | float64 | chemical model range | reaction engine or lot state | Current temperature in °C |
| `T_ref` | float64 | chemical model range | chemical data file | Reference temperature in °C |

**Output Range:** Valid only inside the chemical model’s configured temperature range; outside it, reaction-engine data is required.  
**Example:** `ρ_ref = 1.000 kg/L`, `β = 0.001 /°C`, `T = 30 °C`, and `T_ref = 20 °C` produce `0.990099 kg/L`.

### Chemical Volume

The `chemical_volume` formula is defined as:

`V = m / ρ(T)`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `V` | float64 | `> 0–V_data_max` | calculated | Occupied chemical volume in L |
| `m` | float64 | `> 0–M_data_max` | inventory lot | Chemical mass in kg |
| `ρ(T)` | float64 | `ρ_min–ρ_max` | calculated or reaction engine | Density at current temperature |

**Output Range:** Positive finite volume within the configured record limit.  
**Example:** `1.5 kg / 0.75 kg/L = 2.0 L`.

### Equipment Slots and Weight per Slot

The `slot_usage` and `weight_per_slot` formulas are defined as:

`S_used = Σ(q_i × s_i)`

`W_slot,j = Σ(q_i × m_i) for equipment assigned to slot j`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `S_used` | int64 | `0–S_cap` normally | calculated | Total occupied equipment slots |
| `q_i` | int64 | `1–Q_data_max` | inventory stack | Quantity of equipment definition `i` |
| `s_i` | int32 | `1–S_cap` | equipment data file | Slots required per unit |
| `W_slot,j` | float64 | `0–M_data_max` | calculated | Mass assigned to slot `j` |
| `m_i` | float64 | `≥ 0–M_data_max` | equipment data file/state | Current mass per equipment unit |
| `S_cap` | int32 | `≥ 0–S_data_max` | capacity profile | Slot capacity |

**Output Range:** Slot usage may exceed capacity only after a profile/configuration change; slot mass remains finite and non-negative.  
**Example:** Two units with `q = 2`, `s = 1`, and `m = 3 kg` use `2` slots and contribute `6 kg`.

### Carried Mass

The `carried_mass` formula is defined as:

`M_carried = ΣM_equipment + ΣM_chemical + ΣM_container`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `M_carried` | float64 | `0–M_data_max` | calculated | Total mass checked against carrying capacity |
| `M_equipment` | float64 | `≥ 0` | equipment records | Equipment mass |
| `M_chemical` | float64 | `≥ 0` | chemical lots | Chemical mass |
| `M_container` | float64 | `≥ 0` | container definitions | Empty container mass |

**Output Range:** Zero to the configured numeric limit; normal inbound transactions require `M_carried ≤ M_cap`.  
**Example:** `8 kg` equipment + `3 kg` chemicals + `1 kg` containers = `12 kg`.

### Overflow and Partial Chemical Fit

The `inventory_overflow` and `chemical_fit_fraction` formulas are defined as:

`M_over = max(0, M_after - M_cap)`

`V_over = max(0, V_after - V_cap)`

`S_over = max(0, S_after - S_cap)`

`f_fit = clamp(min(1, M_remaining / ΔM, V_remaining / ΔV), 0, 1)`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `M_over` | float64 | `0–M_data_max` | calculated | Excess mass |
| `V_over` | float64 | `0–V_data_max` | calculated | Excess volume |
| `S_over` | int64 | `0–S_data_max` | calculated | Excess slots |
| `M_after`, `V_after`, `S_after` | float64/int64 | non-negative finite | calculated | Totals after the requested transaction |
| `M_cap`, `V_cap`, `S_cap` | float64/int64 | non-negative finite | capacity profile | Capacity limits |
| `M_remaining`, `V_remaining` | float64 | `≥ 0` | calculated | Capacity remaining before transfer |
| `ΔM`, `ΔV` | float64 | `≥ 0` | transfer request | Requested chemical mass and volume |
| `f_fit` | float64 | `0–1` | calculated | Maximum fitting chemical fraction |

A zero requested dimension is omitted from the minimum rather than divided by zero.

**Output Range:** Overflow is non-negative; fit fraction is `[0,1]`.  
**Example:** A `4 kg`, `5 L` request with `2 kg` and `4 L` remaining yields `min(1, 2/4, 4/5) = 0.5`.

### Equipment Quantity Fit

The `equipment_quantity_fit` formula is defined as:

`q_fit = min(Δq, floor(S_remaining / s), floor(M_remaining / m))`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `q_fit` | int64 | `0–Δq` | calculated | Whole equipment units that fit |
| `Δq` | int64 | `≥ 1–Q_data_max` | transfer request | Requested quantity |
| `S_remaining` | int64 | `≥ 0` | calculated | Remaining equipment slots |
| `s` | int32 | `≥ 1` | equipment data file | Slot cost per unit |
| `M_remaining` | float64 | `≥ 0` | calculated | Remaining mass capacity |
| `m` | float64 | `> 0` | equipment data file/state | Mass per unit |

**Output Range:** Whole units only; zero means the transaction cannot accept equipment.  
**Example:** `Δq = 5`, `S_remaining = 3`, `s = 1`, `M_remaining = 10 kg`, and `m = 4 kg` yield `q_fit = 2`.

### Volume Displacement

The `occupied_volume` formula is defined as:

`V_occupied = Σ(m_k / ρ_k(T)) + ΣV_displacement,e`

`V_free = max(0, V_cap - V_occupied)`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `V_occupied` | float64 | `0–V_data_max` | calculated | Total occupied volume |
| `m_k` | float64 | `> 0` | chemical lot | Mass of chemical lot `k` |
| `ρ_k(T)` | float64 | `ρ_min–ρ_max` | calculated or reaction engine | Density of lot `k` |
| `V_displacement,e` | float64 | `≥ 0` | equipment/container data file | Volume displaced by stored object `e` |
| `V_cap` | float64 | `≥ 0` | capacity profile | Volume capacity |
| `V_free` | float64 | `0–V_cap` | calculated | Remaining volume |

**Output Range:** Occupied volume is non-negative; free volume is clamped to zero while over capacity.  
**Example:** `1 kg / 0.5 kg/L + 0.25 L` equipment displacement occupies `2.25 L`.

### Stack Conservation

The `stack_merge` formula is defined as:

`m_merged = Σm_i`

`V_merged = ΣV_i`

`ρ_merged = m_merged / V_merged`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `m_merged` | float64 | `> 0–M_data_max` | calculated | Conserved merged mass |
| `V_merged` | float64 | `> 0–V_data_max` | calculated | Conserved merged volume |
| `m_i`, `V_i` | float64 | positive finite | source lots | Source mass and volume |
| `ρ_merged` | float64 | `ρ_min–ρ_max` | calculated | Effective merged density |

**Output Range:** Positive finite totals within configured record limits.  
**Example:** Lots of `1 kg / 1 L` and `2 kg / 1 L` merge to `3 kg / 2 L = 1.5 kg/L`.

## Edge Cases

- **Numerical overflow** — If any calculation, unit conversion, aggregate, or serialized value becomes non-finite or exceeds its configured numeric bound, reject the entire transaction without mutation, retain the source data, and emit a validation error containing the record and transaction IDs.
- **Missing volume** — If volume is absent but positive mass and valid density are present, derive volume using `V = m / ρ(T)`. If neither valid volume nor density is available, reject new transactions; on load, preserve the lot in quarantine.
- **Zero density** — If density is zero or negative, never divide by it or treat the lot as weightless. Reject the property record or quarantine the loaded lot until corrected.
- **Temperature effects on volume** — If temperature lies within the chemical model’s valid range, recalculate density and volume before capacity checks. Outside that range, require reaction-engine density/volume; if unavailable, preserve the lot, flag volume unresolved, and reject movement or mixing without mutation.
- **Incompatible mixture** — If a destination vessel already contains chemically or materially incompatible contents, reject the merge and retain both sources unchanged. The transfer may proceed only into a separately selected compatible vessel with sufficient capacity.
- **Character carrying-capacity limits** — At exact capacity, zero-load actions and outbound actions remain valid. Above capacity, preserve all contents, emit the over-capacity state, reject inbound or load-increasing actions, permit corrective outbound actions, and never auto-discard existing inventory.

## Dependencies

- **Upstream (Depends on):**
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — supplies reactant reservations, reaction outputs, product density/temperature/purity/hazard metadata, and waste classifications.
  - `Lab Types` (`design/gdd/lab-types.md`) — defines facility-specific storage profiles, transfer limits, and contamination containment boundaries.
  - `Glassware Physics` (`design/gdd/glassware-physics.md`) — defines physical container properties, volume capacities, tare masses, and breakage/fragment states.
- **Downstream (Depended on by):**
  - `World Chemistry` (`design/gdd/world-chemistry.md`) — queries inventory when pouring or spilling chemicals into the world, and deposits recovered materials.
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — checks container integrity, contamination tags, and PPE storage.
  - `Skill Progression` (`design/gdd/skill-progression.md`) — unlocks inventory slot expansions and carry-capacity bonuses per tier.
  - `Storyline & Quests` (`design/gdd/storyline-quests.md`) — tracks quest-item tags, evidence lots, and `NeverDiscard` flags.

## Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `BaseEquipmentSlots` | int32 | $16$ | $8 - 32$ | Starting player equipment inventory capacity |
| `TierSlotIncrement` | int32 | $8$ | $4 - 16$ | Additional equipment slots unlocked per character progression tier |
| `BaseCarryMassKg` | float64 | $25.0\text{ kg}$ | $10.0 - 50.0\text{ kg}$ | Default maximum carried weight before encumbrance penalties |
| `TierMassIncrementKg` | float64 | $15.0\text{ kg}$ | $5.0 - 30.0\text{ kg}$ | Additional carry capacity granted per equipment tier upgrade |
| `EncumbranceMovePenaltyPercent` | float64 | $35.0\%$ | $10.0 - 75.0\%$ | Movement speed reduction when inventory mass exceeds limit |

## Acceptance Criteria

Implement as deterministic Unreal Automation Specs under `Labcraft.Inventory.*`.

### Slot and Capacity Management

1. **GIVEN** an inventory with two free equipment slots, **WHEN** two one-slot items are added, **THEN** both are accepted and remaining slots equal zero.
2. **GIVEN** a full equipment inventory, **WHEN** another one-slot item is added, **THEN** the transaction fails and inventory contents remain unchanged.
3. **GIVEN** one free slot, **WHEN** a two-slot item is added, **THEN** the item is rejected without partial placement.
4. **GIVEN** chemicals in an inventory, **WHEN** slot usage is calculated, **THEN** chemical lots consume zero equipment slots.
5. **GIVEN** equipment, chemicals, and containers, **WHEN** carried mass is calculated, **THEN** all three mass categories are included exactly once.
6. **GIVEN** a capacity profile reduced below current usage, **WHEN** it is applied, **THEN** existing contents remain and the inventory reports over capacity.
7. **GIVEN** an over-capacity inventory, **WHEN** an inbound load-increasing action is attempted, **THEN** it is rejected without mutation.
8. **GIVEN** an over-capacity inventory, **WHEN** an outbound transfer reduces its load, **THEN** the transfer is permitted.

### Density, Volume, and Overflow Math

9. **GIVEN** `2.0 kg` mass and `1.6 L` volume, **WHEN** density is calculated, **THEN** the result is `1.25 kg/L` within configured tolerance.
10. **GIVEN** `SG = 0.800` and water density `0.9982 kg/L`, **WHEN** density is converted, **THEN** the result is `0.79856 kg/L`.
11. **GIVEN** `1.5 kg` mass and `0.75 kg/L` density, **WHEN** volume is derived, **THEN** the result is `2.0 L`.
12. **GIVEN** reference density `1.0 kg/L`, expansion coefficient `0.001/°C`, and a `10 °C` increase, **WHEN** temperature density is calculated, **THEN** the result is `0.990099 kg/L` within tolerance.
13. **GIVEN** a request that exceeds only mass capacity, **WHEN** overflow is calculated, **THEN** mass overflow is positive and volume and slot overflow are zero.
14. **GIVEN** a request that exceeds only volume capacity, **WHEN** overflow is calculated, **THEN** volume overflow is positive and mass and slot overflow are zero.
15. **GIVEN** a `4 kg`, `5 L` chemical request with `2 kg`, `4 L` remaining, **WHEN** partial fit is calculated, **THEN** fit fraction equals `0.5`.
16. **GIVEN** a requested dimension of zero, **WHEN** fit fraction is calculated, **THEN** no division by zero occurs and that dimension does not constrain the result.
17. **GIVEN** five one-slot `4 kg` items with three slots and `10 kg` remaining, **WHEN** equipment quantity fit is calculated, **THEN** exactly two whole items fit.
18. **GIVEN** `2 L` of chemical volume and `0.25 L` object displacement, **WHEN** occupied volume is calculated, **THEN** it equals `2.25 L`.
19. **GIVEN** two compatible lots totalling `3 kg` and `2 L`, **WHEN** they merge, **THEN** merged density equals `1.5 kg/L` and mass and volume are conserved.

### Stacking, States, Reactions, and Discard

20. **GIVEN** identical stackable equipment with matching state and metadata, **WHEN** it is added, **THEN** it merges into the existing stack.
21. **GIVEN** identical equipment with different integrity states, **WHEN** stacking is attempted, **THEN** separate records are retained.
22. **GIVEN** compatible chemical lots inside configured purity and temperature tolerances, **WHEN** stacking is requested, **THEN** they merge with conserved totals.
23. **GIVEN** lots with incompatible mixture or contamination tags, **WHEN** stacking is requested, **THEN** the request fails and both lots remain unchanged.
24. **GIVEN** operational clean stored equipment, **WHEN** equip is requested, **THEN** its location state becomes `Equipped`.
25. **GIVEN** broken equipment, **WHEN** equip, install, or use is requested, **THEN** each request is rejected.
26. **GIVEN** damaged equipment whose definition forbids damaged operation, **WHEN** use is requested, **THEN** use is rejected.
27. **GIVEN** contaminated equipment without an explicit contamination allowance, **WHEN** use is requested, **THEN** use is rejected until cleaning succeeds.
28. **GIVEN** equipment in use, **WHEN** transfer, stacking, repair, or discard is requested, **THEN** each request is rejected without changing state.
29. **GIVEN** reserved reactants, **WHEN** a reaction commits, **THEN** only consumed quantities are removed and duplicate commit calls have no further effect.
30. **GIVEN** reserved but unconsumed reactants, **WHEN** a reaction cancels, **THEN** the reservation is released and quantities are unchanged.
31. **GIVEN** overflowing reaction output and compatible waste capacity, **WHEN** output is committed, **THEN** excess is routed to waste and no accepted inventory is deleted.
32. **GIVEN** non-hazardous incoming excess marked `AllowLoss` and no waste capacity, **WHEN** output is committed, **THEN** only the uncontained excess is discarded and the loss is reported.
33. **GIVEN** hazardous, unique, regulated, quest-bound, or `NeverDiscard` excess, **WHEN** no destination fits, **THEN** no material is discarded and output remains in the source apparatus.
34. **GIVEN** equipment overflow, **WHEN** auto-discard resolution runs, **THEN** no equipment is discarded.

### Edge Cases

35. **GIVEN** an operation that produces infinity, NaN, or a configured numeric overflow, **WHEN** validation runs, **THEN** the transaction fails atomically and records the offending IDs.
36. **GIVEN** a lot with missing volume but valid mass and density, **WHEN** it loads, **THEN** volume is derived and the lot remains usable.
37. **GIVEN** a lot with missing volume and no valid density, **WHEN** it loads, **THEN** it is preserved in quarantine and excluded from usable capacity transactions.
38. **GIVEN** zero or negative density, **WHEN** volume calculation is requested, **THEN** calculation is rejected without division.
39. **GIVEN** temperature outside a chemical model’s valid range and no reaction-engine property result, **WHEN** transfer is requested, **THEN** the lot remains unchanged and the transfer reports `DensityOutOfRange`.
40. **GIVEN** an incompatible destination mixture, **WHEN** transfer is requested, **THEN** source and destination remain byte-for-byte equivalent to their pre-transaction inventory records.

### Persistence

41. **GIVEN** an inventory containing split chemical lots and equipment in varied states, **WHEN** save and load complete, **THEN** stable IDs, totals, states, container links, and ordering are restored.
42. **GIVEN** a save during an active reservation, **WHEN** it loads and the owning transaction commits, **THEN** quantities are consumed exactly once.
43. **GIVEN** a save during an active reservation, **WHEN** it loads and the owning transaction rolls back, **THEN** all unconsumed quantities become available exactly once.
44. **GIVEN** a saved record whose definition no longer exists, **WHEN** it loads, **THEN** the record is preserved in quarantine rather than deleted or exposed as usable.
45. **GIVEN** equal player ordering values, **WHEN** inventory ordering is rebuilt after load, **THEN** stable item or lot ID deterministically resolves the tie.

### Cross-Lab Transfer

46. **GIVEN** valid source material and reserved destination capacity in another lab, **WHEN** transfer commits, **THEN** the source decreases and destination increases by identical mass and volume.
47. **GIVEN** a cross-lab transfer whose destination validation fails, **WHEN** rollback completes, **THEN** neither inventory has changed.
48. **GIVEN** a partial cross-lab chemical transfer, **WHEN** it commits, **THEN** the accepted amount reaches the destination and the exact remainder stays at the source.
49. **GIVEN** a completed cross-lab transfer, **WHEN** the same transaction ID is retried, **THEN** no additional source removal or destination addition occurs.
50. **GIVEN** transferred equipment with damage and contamination states, **WHEN** transfer completes, **THEN** all state axes and stable IDs are preserved.
51. **GIVEN** a chemical lot transferred between labs, **WHEN** transfer completes, **THEN** mixture identity, phase, temperature, purity, hazard tags, mass, and volume are preserved.