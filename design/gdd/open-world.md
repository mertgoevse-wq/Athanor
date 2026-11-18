# Open World

> **Status:** Draft
> **System:** `open-world`
> **Engine/Test Context:** Unreal Engine 5.4 / World Partition / Level Streaming / Unreal Automation Spec
> **Last Updated:** 2026-11-17
> **Implements Pillars:** Open-world freedom, immersion, discovery, recoverable failure, photorealistic authenticity

## Summary

The Open World system presents Labcraft's six configured regions as one continuously traversable world in which walking, driving, entering streamed spaces, and travelling between eligible safe houses preserve player, vehicle, inventory, laboratory, and research state. Unreal Engine 5.4 World Partition controls spatial residency in the persistent world, while Level Streaming may supply authored interiors and underground spaces without replacing the persistent world or showing a loading screen. Predictive streaming scales with source speed, all costs and budgets come from external data, and every transition has a deterministic recovery path within the 60 fps, 16.6 ms, 2,000-draw-call, and 4 GiB project limits.

> **Quick reference** — Layer: `Foundation` · Priority: `MVP` · Key dependencies: `Inventory and Equipment`, `Lab Types`, `Save/Persistence`, `Vehicles`, `Navigation`, `Economy`, `World Time`

## Overview

The authoritative region set is `University_District`, `Industrial_Park`, `Underground_Network`, `Research_Campus`, `Environmental_Zone`, and `Cosmetic_Valley`. These identifiers are data keys, not conditional gameplay branches. Each region record supplies spatial bounds, connected route edges, safe houses, fallback anchors, streaming profiles, performance allocations, and content references. The six records occupy one persistent World Partition world; crossing a region boundary never changes maps, resets gameplay state, or requires confirmation. Authored interiors and enclosed branches may use Level Streaming, but their residency follows the same source, transaction, persistence, and recovery rules as World Partition cells. Vehicles are enabled as streaming sources, and fast travel is available only from one active safe house to another active safe house.

The system serves three nested loops. In the 30-second micro-loop, the player reads landmarks, chooses a route, and moves without an interruption. In the 5–15-minute meso-loop, travel connects material collection, facility access, laboratory work, and return-to-safe-house planning. At session scale, discovered regions and safe houses expand the player's route network while safe houses provide deliberate stopping, saving, recovery, and return points. The resulting MDA target is freedom and discovery without exposing technical streaming; Self-Determination Theory is supported through route choice (autonomy), legible ETA and recovery feedback (competence), and persistent laboratories, mentors, and safe houses that make places remain meaningful (relatedness).

## Player Fantasy

- **Freedom:** Travel from any reachable surface route into another configured region on foot or by vehicle without a loading screen, map swap, or loss of control caused by a normal boundary crossing.
- **Discovery:** Learn how the six regions connect, discover safe houses and laboratories, and turn geographic knowledge into shorter, safer, or better-supplied journeys.
- **Scientific immersion:** Experience laboratories as places inside a coherent world. Samples, equipment, contamination, research, and vehicle cargo remain where the player left them even when their actors are not resident.
- **Competence:** Read route distance, predicted travel time, destination eligibility, and recovery messages well enough to understand why travel succeeded, was blocked, or recovered.
- **Recoverable failure:** A streaming, save, memory, vehicle, or death interruption may move the player to a valid safe house, but it never deletes committed progression or creates duplicate state.
- **Explorer/Achiever alignment:** Explorers gain useful knowledge from routes and hidden facilities; Achievers convert discoveries into an explicit safe-house network and reliable access to all disciplines.

## Detailed Rules

### 1. Authoritative Data Model

1. The runtime region registry shall contain exactly the six region identifiers listed in the Overview and shall be generated from external project data. Unknown, duplicate, empty, or case-mismatched identifiers fail validation; they do not create fallback regions.
2. A region record shall provide: stable `RegionID`, World Partition spatial bounds, adjacent route-edge identifiers, safe-house identifiers, fallback-anchor identifiers, streaming-profile identifier, memory allocation, draw-call allocation, frame-time allocation, and references to region-owned content.
3. Route edges shall provide stable endpoints, traversable movement profiles, length, expected speed, fixed delay, accessibility state, and route cost multiplier. Connectivity and closures are evaluated from records; no formula contains a region-specific branch.
4. A safe-house record shall provide a stable `SafeHouseID`, owning `RegionID`, discovery and activation state, arrival transform, recovery transform, streamed cell set, and optional vehicle-transfer bay. A safe house is invalid if its region or required arrival cells do not resolve.
5. Every streamable persistent actor shall have a stable identity and an ownership policy: transient, world-persistent, facility-persistent, vehicle-persistent, or profile-persistent. Actor residency is never the authoritative record for persistent gameplay state.
6. Tuning values, source profiles, hysteresis distances, dwell times, timeouts, budget allocations, route rates, safe-house fees, and degradation order shall reside in external data. The four project performance targets and six region keys shall be validated against `project.yaml` during the data build; runtime gameplay shall consume the resulting packaged data rather than hardcoded values.

### 2. World Composition and Streaming Ownership

1. All six regions shall occupy one persistent Unreal Engine 5.4 World Partition world. Normal inter-region travel shall not call for a world replacement or expose a loading screen.
2. World Partition shall govern spatial cells for the shared exterior and continuously connected spaces. Level Streaming may govern authored interiors or enclosed underground branches, but those spaces shall remain children of the persistent travel context and shall obey the same readiness, save, memory, and recovery transactions.
3. Nanite shall be enabled only for eligible static geometry whose asset profile passes the project validation rules. Lumen shall provide the configured deferred lighting path. Repeated static props shall use ISM or HISM according to their external asset profile. These techniques do not waive collision, interaction, memory, or draw-call budgets.
4. The player is always a primary streaming source. An occupied vehicle replaces the on-foot movement profile with its vehicle profile while retaining the player as the transition owner. Additional sources may be registered for a selected destination, a safe-house arrival area, or explicitly pinned gameplay content.
5. The desired resident set is the union of all valid source requests. If requests overlap, a cell is loaded once at the highest requested readiness and priority; reference ownership is tracked by source so one source cannot unload a cell still required by another.
6. A source request shall include current position, projected direction, speed, source profile, priority, and generation number. Stale generations may finish I/O but may not commit visibility, collision, player placement, or persistent state.
7. Forward preload distance shall use `D_stream`. A radial minimum around the source remains resident according to the source profile, while the speed-derived extension is applied along the projected movement corridor. Reversing direction creates a new generation and retains the old corridor until hysteresis release criteria pass.
8. Required destination content is `Ready` only when its required World Partition cells and linked level-streamed spaces are resident, visible, collision-ready, navigation-ready for the active movement profile, and bound to their persistent records. Cosmetic content tagged as deferrable may arrive later but cannot remove required collision or interaction feedback.
9. A region boundary is metadata, not a streaming trigger by itself. Sources request cells by spatial need; the boundary transaction only controls readiness, persistence ownership, telemetry, and recovery.
10. Persistent laboratories, samples, instruments, contamination, research, safe houses, and unoccupied vehicles shall serialize before their actors lose residency. On reload, the persistent record shall bind exactly once to the newly resident representation.

### 3. Boundary Transition State Machine

| State | Entry condition | Permitted outcome |
|---|---|---|
| `Stable` | Player has a valid current region and no crossing transaction. | Remain stable or create one `Preloading` transaction. |
| `Preloading` | A route corridor intersects a destination region and required destination content is requested. | Advance to `CommitReady`, cancel back to `Stable`, or enter `Recovery`. |
| `CommitReady` | Destination readiness and memory admission both pass while the source recovery set remains resident. | Advance to `Crossing`; any invalidation returns to `Preloading` or `Stable`. |
| `Crossing` | The player crosses the authoritative boundary with a committed transaction generation. | Assign destination ownership and advance to `Stable`; failure enters `Recovery`. |
| `Recovery` | Readiness, persistence, placement, memory, or streaming failed after cancellation was no longer safe. | Restore a valid source anchor or last safe house, reconcile persistent state once, then return to `Stable`. |

1. Only one boundary transaction owns player placement. Adjacent preload requests may run concurrently, but a crossing commit is selected from the route edge actually crossed.
2. Before `CommitReady`, failure cancels the destination request, keeps the source recovery set resident, and places the player at the last legal source transform only if collision correction is required. No fee, clock advance, or destination state change commits.
3. Source cells required for recovery shall not unload until destination ownership is committed, the player and occupied vehicle have valid destination placement, the transition journal is durable, and no source still pins those cells.
4. After destination ownership commits, unloading the source is permitted only after the configured retention distance and dwell time pass. Both values come from the active source profile.
5. Normal crossing shall preserve input, camera mode, velocity subject to route collision, occupied-vehicle state, cargo, active objectives, and simulation state. The system shall not fade, pause, teleport, or display a loading screen for a successful ordinary boundary crossing.
6. Boundary requests shall use hysteresis. Rapid reversals inside the configured boundary band update one transaction generation rather than creating independent load/unload operations. State events are idempotent by persistent identity and generation.
7. If the route becomes invalid while preloading, the source may replan. Existing cells remain until their source references and retention rules release them; replan does not discard committed world state.

### 4. Vehicle Rules

1. Vehicles are enabled. The occupied vehicle supplies position, smoothed forward direction, and speed to the active streaming-source profile. `v_source` is capped by that profile's validated maximum for admission calculations; exceeding the cap triggers performance telemetry and the maximum preload distance rather than an unbounded request.
2. An occupied vehicle, its collision corridor, and its required stopping area are critical content. They may not despawn, serialize to an inactive record, or lose collision while occupied.
3. An unoccupied persistent vehicle may remain represented while a valid source or explicit pin owns it. Once every owner releases it, the vehicle shall serialize transform, condition, fuel or energy state, storage, cargo identities, and ownership before its actor representation despawns.
4. Reloading an unoccupied vehicle shall create one actor representation from its persistent record. If its saved transform is obstructed, placement searches the record's ordered, data-authored recovery anchors; if none is valid, the vehicle remains stored and the player receives its recorded location and recovery state.
5. A vehicle abandoned during a boundary transaction belongs to the side containing its final committed transform. Transaction generation, not visual position from a stale frame, decides which region record receives it.
6. Fast travel does not implicitly move a vehicle. A vehicle transfers only if the player selects it, it is registered in the origin safe house's transfer bay, the destination has a compatible free bay, and the transfer cost admits its mass. Otherwise it remains persisted at the origin.
7. Vehicle cargo uses inventory identity records. Streaming, despawn, transfer, and recovery shall rebind cargo; none may duplicate, merge, or disappear because a vehicle actor changed residency.

### 5. Safe-House Fast Travel

1. Fast travel is available only between safe houses. The player shall initiate it from inside an active origin safe house and select an active, discovered destination safe house distinct from the origin.
2. Eligibility shall validate the origin, destination, route record, player travel state, destination arrival cells, optional vehicle-transfer bay, memory admission, and ability to reserve `C_fast_travel`. Failed validation changes no currency, time, position, vehicle, or persistent world state.
3. A fast-travel transaction shall execute in this order: validate; reserve cost; write the transition journal; preload and validate the destination recovery set; commit player and selected-vehicle placement; deduct the reserved cost once; advance world simulation by `T_predicted`; release the origin according to retention rules; clear the journal.
4. The player shall not be placed at the destination until its required World Partition cells and linked level-streamed spaces are `Ready`. Preloading may occur without a loading screen; the player remains safely interactive in the origin safe house until commit.
5. If the transaction fails before placement commit, release the reservation and retain the origin state. If it fails after origin release or placement commit, execute post-unload recovery at the destination recovery anchor or last valid safe house and reconcile the journal exactly once.
6. `C_fast_travel` is derived from route length, route multiplier, and selected transferred payload. Creative Mode forces the payable result to zero because its budget is unlimited, but it does not bypass destination readiness or memory admission.
7. `T_predicted` is displayed before confirmation and is used as the world-time advance on successful commit. The transition itself introduces no artificial waiting timer; off-screen systems receive the same deterministic elapsed-time input they would receive for an equivalent journey.
8. A cost is deducted only after successful placement commit. Repeated callbacks, retries, loading recovery, or save reloads use the journal transaction identifier and cannot charge a second time.

### 6. Persistence, Death, and Save Ordering

1. Crossing and fast travel shall use a durable transition journal containing transaction identifier, generation, origin, destination, last safe house, player state version, occupied or transferred vehicle identity, cost reservation, world-time delta, and commit phase.
2. Automatic checkpoints shall occur at a stable source state before source recovery cells may unload and after a destination commit stabilises. Checkpoint records are versioned and idempotent.
3. A manual save requested in `Preloading`, `CommitReady`, `Crossing`, or `Recovery` is accepted as pending. It commits at the next stable transaction boundary using the transition journal; it shall not serialize a mixed source/destination snapshot.
4. If the application closes before a pending save reaches stability, reload uses the last committed save plus the journal. It completes or rolls back according to the recorded commit phase, then offers a new save; it does not claim the pending save completed.
5. If player death resolves before destination ownership commit, death belongs to the source region and uses its valid recovery rules. If it resolves after destination ownership commit, it belongs to the destination. If neither side can supply valid recovery content, the last valid safe house is loaded under its minimal recovery profile.
6. Death cancels uncommitted fast-travel fees and time advances. A fee or time advance already marked committed remains committed after respawn; journal reconciliation prevents a second application.
7. Streamed actor spawn and despawn events shall not directly award progression, consume inventory, advance research, or fire one-time discoveries. Those outcomes are committed through persistent identities and event records.

### 7. Performance Admission and Degradation

| Target | Authoritative value | Measurement rule |
|---|---:|---|
| Frame rate | 60 fps | Mean frame rate is at least 60 fps and 95th-percentile total frame time is at most 16.6 ms on each approved target-hardware traversal. |
| Frame budget | 16.6 ms | Total measured game frame time, including active streaming work, uses the project benchmark route and capture window. |
| Draw calls | 2,000 maximum | No sampled frame in an approved traversal exceeds 2,000 submitted draw calls under the project's agreed profiler counter. |
| Memory | 4 GiB ceiling | Total resident game-process memory shall not exceed 4,294,967,296 bytes during traversal, transition, fast travel, recovery, or steady state. |

1. Benchmark routes, capture windows, target-hardware profiles, traffic populations, weather and lighting states, source speeds, and warm-up rules shall be external test data. Results without a matching profile are not a pass.
2. Every region shall have data-authored memory, draw-call, and frame-time allocations. Allocations for every permitted concurrently resident set, plus shared systems and recovery reserve, shall fit the four global targets.
3. `B_i` evaluates the limiting ratio for each region. A region passes admission only when `B_i ≤ 1`; unused capacity in one resource does not compensate for another resource exceeding its allocation.
4. `F_used` governs global memory admission. At its data-authored warning threshold, the system removes speculative requests in ascending priority, releases unowned vehicle representations and deferrable visual content, and reduces predictive distance no lower than `D_min`. Required collision, safe-house recovery cells, the player, the occupied vehicle, and committed interactive state are never removed as an optimisation.
5. If the predicted concurrent set would exceed the 4 GiB ceiling, destination commit is blocked while the source recovery set is intact. If actual usage exceeds the ceiling after source unload has begun, the system loads the minimal last-safe-house recovery profile, releases nonessential requests by configured priority, restores the player and occupied vehicle, and records the breach.
6. A quality or residency reduction shall follow external priority tags. The system shall not infer importance from region identity, actor class name, or load order.

### 8. Integration Contracts

- **Inventory and Equipment:** provides stable item and cargo identities; receives location-owner changes only after a transition commits.
- **Lab Types and Reaction Simulation:** provide serializable facility, sample, contamination, instrument, and research records plus deterministic off-screen time advancement; receive residency and elapsed-time notifications without treating unload as completion or failure.
- **Save/Persistence:** provides atomic checkpoint and journal operations; receives only stable snapshots or explicit transition phases.
- **Vehicles:** provides persistent vehicle state, movement profile, speed, cargo owner, and recovery anchors; receives source activation, serialization, and transfer decisions.
- **Navigation and Route Data:** provides route edges, distance, expected speed, fixed delays, movement-profile validity, and closures; receives resident navigation readiness.
- **Economy:** provides available balance, reservation, commit, release, and currency quantum; receives the calculated fast-travel charge once per committed transaction.
- **World Time:** advances by `T_predicted` after successful fast travel and performs deterministic catch-up for registered off-screen systems.
- **UI/UX:** displays discovered safe houses, eligibility failures, route distance, `T_predicted`, `C_fast_travel`, pending-save state, and recovery outcome; it never reports arrival or save completion before commit.

## Formulas

All variables below are resolved from external region, route, source-profile, performance, economy, or test data unless marked as measured or calculated. Region identity may index a data record, but no equation contains a hardcoded region name.

### 1. Predictive Streaming Distance

`D_stream = clamp(D_base + v_source × T_preload, D_min, D_max)`

| Variable | Unit / type | Valid range | Source | Definition |
|---|---|---|---|---|
| `D_stream` | metres, float | `[D_min, D_max]` | calculated | Forward distance requested along the source's projected movement corridor. |
| `D_base` | metres, float | `> 0` and `≤ D_max` | source-profile data | Distance required at zero speed for collision, navigation, and visible continuity. |
| `v_source` | metres/second, float | `0` to profile speed cap | measured | Smoothed non-negative speed of the player or occupied vehicle used for admission. |
| `T_preload` | seconds, float | `> 0` | source-profile/test data | Validated preload lead time for the active profile and target hardware. |
| `D_min` | metres, float | `> 0` and `≤ D_base` | source-profile data | Minimum forward streaming distance. |
| `D_max` | metres, float | `≥ D_base` | source-profile data | Maximum forward distance permitted by memory and content budgets. |
| `clamp(x,a,b)` | function | `a ≤ result ≤ b` | deterministic | Returns `a` below the lower bound, `b` above the upper bound, otherwise `x`. |

**Expected output:** `D_min ≤ D_stream ≤ D_max`. Configuration fails if `D_min > D_base`, `D_base > D_max`, or `T_preload ≤ 0`.

**Illustrative calculation, not a default:** with `D_base=12,000 m`, `v_source=30 m/s`, `T_preload=8 s`, `D_min=10,000 m`, and `D_max=15,000 m`, `D_stream = clamp(12,240, 10,000, 15,000) = 12,240 m`.

### 2. Memory Budget Fraction

`F_used = M_resident / M_ceiling`

| Variable | Unit / type | Valid range | Source | Definition |
|---|---|---|---|---|
| `F_used` | ratio, float | `≥ 0` | calculated | Fraction of the global resident-memory ceiling currently consumed. |
| `M_resident` | bytes, integer | `≥ 0` | measured | Total resident game-process memory under the agreed platform profiler measurement. |
| `M_ceiling` | bytes, integer | `4,294,967,296` | `project.yaml` | The 4 GiB project memory ceiling. |

**Expected output:** `0 ≤ F_used ≤ 1` for a passing run. `F_used > 1` is a ceiling breach, not a value to clamp. The denominator is validated as non-zero before play.

**Illustrative calculation:** with `M_resident=3,221,225,472 bytes` and `M_ceiling=4,294,967,296 bytes`, `F_used=0.75`.

### 3. Fast-Travel Cost

`C_fast_travel(o,d,x) = Q_ceil(max(C_min, (C_base + L_route(o,d) × R_distance + M_payload(x) × R_payload) × K_route(o,d)), Q_currency)`

Creative Mode override: `C_fast_travel = 0` after eligibility and memory validation.

| Variable | Unit / type | Valid range | Source | Definition |
|---|---|---|---|---|
| `C_fast_travel` | currency units, integer | `0` or `≥ C_min` | calculated | Amount reserved and charged once for a successful safe-house transfer. |
| `o`, `d` | safe-house identifiers | distinct, valid, active | safe-house data | Origin and destination safe houses. |
| `x` | transfer selection | none or one eligible vehicle | player selection | Optional vehicle and cargo selected for transfer. |
| `C_min` | currency units, float | `≥ 0` | economy data | Minimum non-Creative-Mode journey cost. |
| `C_base` | currency units, float | `≥ 0` | economy data | Fixed transaction and service component. |
| `L_route(o,d)` | kilometres, float | `> 0` | route data | Valid route-network length between the two safe houses. |
| `R_distance` | currency units/kilometre, float | `≥ 0` | economy data | Distance rate. |
| `M_payload(x)` | tonnes, float | `≥ 0` | vehicle/inventory data | Transferred vehicle plus cargo mass; zero when no vehicle transfers. |
| `R_payload` | currency units/tonne, float | `≥ 0` | economy data | Payload handling rate. |
| `K_route(o,d)` | ratio, float | `> 0` | route data | Data-authored route multiplier for accessibility and service conditions. |
| `Q_currency` | currency units, float | `> 0` | economy data | Smallest payable currency quantum. |
| `Q_ceil(y,q)` | function | `≥ y` | deterministic | Rounds `y` upward to the next multiple of `q`. |

**Expected output:** zero in Creative Mode; otherwise a payable multiple of `Q_currency` not less than `C_min`. Missing or disconnected route data makes the journey ineligible rather than producing a cost.

**Illustrative calculation, not a default:** with `C_min=5`, `C_base=20`, `L_route=8 km`, `R_distance=3/km`, `M_payload=1.2 t`, `R_payload=2/t`, `K_route=1.1`, and `Q_currency=1`, the unrounded value is `51.04` and `C_fast_travel=52`.

### 4. Predicted Travel Time

`T_predicted(r,s) = T_access + Σ[e ∈ r](d_e / max(v_e(s), v_floor) + t_e) + T_stream + T_arrival`

| Variable | Unit / type | Valid range | Source | Definition |
|---|---|---|---|---|
| `T_predicted` | seconds, float | `≥ 0` | calculated | ETA shown to the player and elapsed world time applied by committed fast travel. |
| `r` | ordered route-edge set | one or more valid edges | route data | Selected valid route between origin and destination. |
| `s` | movement-profile identifier | valid configured profile | source/vehicle data | On-foot, vehicle, or service profile used for expected edge speed. |
| `T_access` | seconds, float | `≥ 0` | safe-house/route data | Expected time to enter the route from the origin interaction point. |
| `d_e` | metres, float | `≥ 0` | route-edge data | Length of edge `e`. |
| `v_e(s)` | metres/second, float | `≥ 0` | route-edge/profile data | Expected speed for movement profile `s` on edge `e`. |
| `v_floor` | metres/second, float | `> 0` | route data | Minimum divisor preventing zero-speed division; a closed edge is excluded before evaluation. |
| `t_e` | seconds, float | `≥ 0` | route-edge data | Fixed expected edge delay such as access or transfer overhead. |
| `T_stream` | seconds, float | `≥ 0` | measured test data | Validated destination readiness allowance for the selected hardware profile. |
| `T_arrival` | seconds, float | `≥ 0` | safe-house data | Expected arrival and placement overhead. |

**Expected output:** finite and non-negative. A route containing a closed or invalid edge is rejected and replanned before evaluation.

**Illustrative calculation, not a default:** for two edges with `d={3,000, 1,000} m`, `v={15, 10} m/s`, total fixed edge delay `20 s`, `T_access=5 s`, `T_stream=2 s`, and `T_arrival=5 s`, `T_predicted=5+200+100+20+2+5=332 s`.

### 5. Per-Region Load Balance

`B_i = max(M_i / M_budget,i, C_i / C_budget,i, T_i / T_budget,i)`

| Variable | Unit / type | Valid range | Source | Definition |
|---|---|---|---|---|
| `B_i` | ratio, float | `≥ 0` | calculated | Highest consumed allocation ratio for region record `i`. |
| `i` | region-record index | valid configured record | region registry | Data index; it is not a region-specific formula branch. |
| `M_i` | bytes, integer | `≥ 0` | measured | Resident memory attributed to region `i` under its benchmark traversal. |
| `M_budget,i` | bytes, integer | `> 0` and concurrent sums fit 4 GiB | region/performance data | Memory allocation for region `i`. |
| `C_i` | draw calls, integer | `≥ 0` | measured | Maximum submitted draw calls attributed to the region traversal under the agreed counter. |
| `C_budget,i` | draw calls, integer | `> 0` and `≤ 2,000` | region/performance data | Draw-call allocation for region `i`. |
| `T_i` | milliseconds, float | `≥ 0` | measured | 95th-percentile total frame time for region `i`'s benchmark traversal. |
| `T_budget,i` | milliseconds, float | `> 0` and `≤ 16.6` | region/performance data | Frame-time allocation for region `i`. |

**Expected output:** `B_i ≤ 1` for every region. A zero budget is a data-validation failure; ratios are not evaluated until all denominators are valid.

**Illustrative calculation, not a default:** if the three measured-to-budget ratios are `1.2/1.5=0.80`, `1,500/1,800≈0.833`, and `14/16.6≈0.843`, then `B_i≈0.843`, so the region passes.

## Edge Cases

### Streaming Failure Before Source Unload

- Cancel the uncommitted destination generation and release only its source references.
- Keep the source recovery set, player, occupied vehicle, cargo, and source-region persistent ownership intact.
- Refund a reserved fast-travel cost and discard an uncommitted time advance.
- If collision correction is required, place the player at the last legal source transform; otherwise do not teleport.
- Report the failed destination and retry availability without claiming that travel completed.

### Streaming Failure After Source Unload Begins

- Freeze transition ownership so no second crossing may commit.
- Read the durable journal to determine the last committed side; never infer ownership from whichever actors remain visible.
- Load the destination recovery anchor if destination ownership committed; otherwise load the last valid safe house under its minimal recovery profile.
- Restore the player, occupied vehicle, cargo, and persistent systems exactly once, then release orphaned source references.
- Preserve a committed fee and time advance; release any merely reserved values.

### Boundary Thrashing

- Movements inside the data-authored hysteresis band update one transaction generation and coalesce duplicate cell requests.
- The old corridor remains resident until its dwell time and source-reference rules pass; a direction reversal cannot unload the player's stopping corridor.
- Stale completions may populate cache residency but cannot commit collision, placement, discoveries, actor binding, cost, or time.
- Persistent actor identities and event records suppress duplicate facilities, vehicles, items, rewards, and research outcomes.

### Vehicle Despawn or Invalid Reload Placement

- An occupied vehicle never despawns. If memory mitigation requests it, reject that candidate and continue through lower-priority eligible content.
- An unoccupied vehicle despawns only after its complete persistent record commits. Failure to serialize retains the actor and records the fault.
- If reload placement is obstructed, try ordered authored recovery anchors. If none is valid, keep the vehicle stored, retain all cargo, and expose a recovery action at its recorded safe house or service point.
- A stale vehicle actor and a reloaded actor with the same persistent identity cannot coexist; the higher journal generation owns representation.

### Player Death During Transition

- Death before destination ownership commit cancels the transition and uses source-region recovery.
- Death after destination ownership commit uses destination recovery even if source visuals remain resident.
- Death with no valid local recovery loads the last valid safe house's minimal recovery profile.
- Uncommitted fee and time changes roll back; committed changes remain. Inventory loss or injury rules, if any, execute once after transition reconciliation.

### Save During Streaming

- Accept the request and mark it pending, but write no mixed source/destination snapshot.
- Commit at the next `Stable` boundary from the durable journal and current persistent records.
- Display `pending` until the save operation confirms; a quit or crash before confirmation reloads the last committed save plus journal.
- Multiple save requests during one transaction coalesce to the latest requested metadata while preserving one transition snapshot.

### Memory Ceiling

- `M_ceiling` is exactly 4 GiB. If predicted admission exceeds it before source unload, block destination commit and remain in the source.
- At the configured warning threshold, remove speculative sources, unowned vehicle representations, and deferrable visual content in data priority order, then reduce `D_stream` no lower than `D_min`.
- Never release required collision, recovery cells, player state, occupied vehicle state, or committed interaction state as a memory optimisation.
- If measured usage exceeds 4 GiB after source unload begins, enter `Recovery`, load the minimal last-safe-house profile, release nonessential content, and record a failed performance acceptance test; recovery does not convert the breach into a pass.

### Invalid Data and Disconnected Routes

- Reject duplicate region or safe-house identifiers, unknown region references, missing recovery anchors, non-positive formula denominators, inverted clamps, and allocations that cannot satisfy global budgets.
- A disconnected or closed route produces `unavailable`; it does not substitute straight-line distance, zero cost, or zero time.
- If a safe house becomes inactive while selected, invalidate confirmation. If it becomes inactive after commit starts, complete only when its recovery set remains valid; otherwise execute transaction recovery.

## Dependencies

- **Upstream (Depends on):**
  - `Lab Types & Facilities` (`design/gdd/lab-types.md`) — provides facility coordinates, lab layouts, and regional footprints across all 6 regions.
  - `World Chemistry` (`design/gdd/world-chemistry.md`) — defines persistent environmental chemical spills, atmospheric vapor dispersal, and surface corrosion across streamed world cells.
- **Downstream (Depended on by):**
  - `Storyline & Quests` (`design/gdd/storyline-quests.md`) — routes mission waypoints, courier deliveries, and clandestine dead-drops across streamed regions.
  - `Character Customization & RPG Systems` (`design/gdd/character-customization.md`) — utilizes open-world streaming bounds for vehicle physics and legendary creature mount travel (Bio-Alchemical Dragon).
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — streams HAZMAT containment zones and emergency first-responder vehicle arrivals.

## Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `BaseFootStreamingDistance` | float64 | $300.0\text{ m}$ | $150.0 - 600.0\text{ m}$ | Radius of high-detail World Partition cells loaded around player on foot |
| `VehicleStreamingMultiplier` | float64 | $2.5$ | $1.5 - 5.0$ | Predictive streaming cone distance multiplier when driving vehicles |
| `MemoryCeilingGiB` | float64 | $4.0\text{ GiB}$ | $2.0 - 8.0\text{ GiB}$ | Hard memory budget for active streamed partition cells |
| `FastTravelCooldownSec` | float64 | $120.0\text{ s}$ | $30.0 - 600.0\text{ s}$ | Cooldown between safe house transit operations |
| `UnloadHysteresisBuffer` | float64 | $50.0\text{ m}$ | $20.0 - 150.0\text{ m}$ | Boundary buffer preventing rapid thrashing of streaming cell unloads |

## Acceptance Criteria

Each criterion maps to a deterministic Unreal Automation Spec class named `F<System><Scenario>Test` and a test name under `Labcraft.OpenWorld.*`. Performance specs additionally require an approved external target-hardware profile and benchmark traversal; without those inputs they are not assessed rather than passed.

### Region and Data Validation

1. `FOpenWorldRegionSetExactTest` — `Labcraft.OpenWorld.Region.SetExact` — **GIVEN** the built Open World dataset, **WHEN** region keys are enumerated, **THEN** it contains exactly `University_District`, `Industrial_Park`, `Underground_Network`, `Research_Campus`, `Environmental_Zone`, and `Cosmetic_Valley`, once each.
2. `FOpenWorldUnknownRegionRejectedTest` — `Labcraft.OpenWorld.Region.UnknownRejected` — **GIVEN** a safe house, route, or content record referencing an unknown region key, **WHEN** data validation runs, **THEN** validation fails and no fallback region is created.
3. `FOpenWorldAdjacencyDataDrivenTest` — `Labcraft.OpenWorld.Region.AdjacencyDataDriven` — **GIVEN** a valid region registry, **WHEN** route connectivity is queried, **THEN** every result derives from configured route edges and changing an edge record changes the result without a region-specific gameplay branch.
4. `FOpenWorldSafeHouseReferenceTest` — `Labcraft.OpenWorld.Region.SafeHouseReference` — **GIVEN** all configured safe houses, **WHEN** ownership and recovery references are validated, **THEN** each resolves to one configured region and one valid arrival and recovery cell set.
5. `FOpenWorldPerformanceTargetConfigTest` — `Labcraft.OpenWorld.Region.PerformanceTargets` — **GIVEN** the built performance dataset, **WHEN** it is compared with project configuration, **THEN** it resolves 60 fps, 16.6 ms, 2,000 maximum draw calls, and 4,294,967,296 bytes without contradictory values.

### World Partition and Level Streaming

6. `FOpenWorldFootStreamingDistanceTest` — `Labcraft.OpenWorld.Streaming.FootDistance` — **GIVEN** a valid on-foot source profile and measured speed, **WHEN** residency is requested, **THEN** forward distance equals `clamp(D_base + v_source × T_preload, D_min, D_max)`.
7. `FOpenWorldVehicleStreamingDistanceTest` — `Labcraft.OpenWorld.Streaming.VehicleDistance` — **GIVEN** an occupied vehicle and valid vehicle source profile, **WHEN** its speed changes, **THEN** `D_stream` uses the capped vehicle speed and requests the projected forward corridor.
8. `FOpenWorldStreamingMinimumClampTest` — `Labcraft.OpenWorld.Streaming.MinimumClamp` — **GIVEN** inputs whose unbounded streaming result is below `D_min`, **WHEN** `D_stream` is evaluated, **THEN** the result is exactly `D_min`.
9. `FOpenWorldStreamingMaximumClampTest` — `Labcraft.OpenWorld.Streaming.MaximumClamp` — **GIVEN** inputs whose unbounded streaming result exceeds `D_max`, **WHEN** `D_stream` is evaluated, **THEN** the result is exactly `D_max`.
10. `FOpenWorldDestinationReadinessTest` — `Labcraft.OpenWorld.Streaming.DestinationReadiness` — **GIVEN** destination geometry is visible but required collision, navigation, linked streamed spaces, or persistent binding is not ready, **WHEN** commit is evaluated, **THEN** the transaction remains `Preloading`.
11. `FOpenWorldSourceRetentionTest` — `Labcraft.OpenWorld.Streaming.SourceRetention` — **GIVEN** destination ownership has not committed, **WHEN** unload evaluation runs, **THEN** every source recovery cell remains resident.
12. `FOpenWorldMultipleSourceUnionTest` — `Labcraft.OpenWorld.Streaming.MultipleSourceUnion` — **GIVEN** two sources request the same cell at different priorities, **WHEN** one source releases it, **THEN** the cell remains at the readiness required by the remaining source and is not loaded twice.
13. `FOpenWorldLevelStreamingContractTest` — `Labcraft.OpenWorld.Streaming.LevelSpaceContract` — **GIVEN** a linked level-streamed interior on the selected route, **WHEN** its enclosing World Partition corridor becomes ready, **THEN** the interior obeys the same readiness and journal generation before player entry commits.
14. `FOpenWorldPersistentActorRebindTest` — `Labcraft.OpenWorld.Streaming.PersistentActorRebind` — **GIVEN** a persistent actor unloads and reloads, **WHEN** its representation becomes resident, **THEN** exactly one actor binds to the unchanged persistent identity and state.
15. `FOpenWorldStreamingPriorityTest` — `Labcraft.OpenWorld.Streaming.Priority` — **GIVEN** critical and deferrable requests compete within a constrained budget, **WHEN** admission runs, **THEN** data priority admits required collision and recovery content before deferrable visual content.
16. `FOpenWorldStaleGenerationTest` — `Labcraft.OpenWorld.Streaming.StaleGeneration` — **GIVEN** a preload completion from an obsolete generation, **WHEN** its callback resolves, **THEN** it cannot commit placement, collision ownership, discoveries, cost, time, or persistent event state.

### Seamless Boundary Travel

17. `FOpenWorldBoundaryNoMapReplacementTest` — `Labcraft.OpenWorld.Boundary.NoMapReplacement` — **GIVEN** a valid route between adjacent configured regions, **WHEN** the player crosses its boundary, **THEN** the persistent world remains active and no map replacement or loading screen occurs.
18. `FOpenWorldBoundaryControlContinuityTest` — `Labcraft.OpenWorld.Boundary.ControlContinuity` — **GIVEN** a ready destination, **WHEN** an ordinary boundary crossing commits, **THEN** input, camera, valid velocity, player state, occupied vehicle, and cargo continue without a streaming-caused pause or teleport.
19. `FOpenWorldBoundaryOwnershipCommitTest` — `Labcraft.OpenWorld.Boundary.OwnershipCommit` — **GIVEN** a committed crossing generation, **WHEN** the authoritative boundary is crossed, **THEN** destination ownership is assigned once before source retention may expire.
20. `FOpenWorldBoundaryRequestCoalescingTest` — `Labcraft.OpenWorld.Boundary.RequestCoalescing` — **GIVEN** repeated boundary entries inside the hysteresis band, **WHEN** requests are generated, **THEN** they update one transaction generation and do not create duplicate load or unload operations for the same source.
21. `FOpenWorldBoundaryHysteresisTest` — `Labcraft.OpenWorld.Boundary.Hysteresis` — **GIVEN** the player reverses before retention distance and dwell time pass, **WHEN** unload evaluation runs, **THEN** the prior stopping corridor remains resident.
22. `FOpenWorldBoundaryRouteReplanTest` — `Labcraft.OpenWorld.Boundary.RouteReplan` — **GIVEN** a route closes during `Preloading`, **WHEN** replanning finds a valid alternative, **THEN** the source remains recoverable, a new generation requests the alternative, and no committed world state is discarded.

### Vehicles

23. `FOpenWorldOccupiedVehiclePinnedTest` — `Labcraft.OpenWorld.Vehicle.OccupiedPinned` — **GIVEN** the player occupies a vehicle, **WHEN** source or memory release runs, **THEN** that vehicle and its required collision corridor remain resident.
24. `FOpenWorldVehicleSourceProfileTest` — `Labcraft.OpenWorld.Vehicle.SourceProfile` — **GIVEN** the player changes from on-foot travel to an occupied vehicle, **WHEN** the streaming source updates, **THEN** speed, direction, preload time, and clamp values come from the configured vehicle profile.
25. `FOpenWorldUnoccupiedVehicleSerializeTest` — `Labcraft.OpenWorld.Vehicle.UnoccupiedSerialize` — **GIVEN** an unoccupied persistent vehicle loses its final source owner, **WHEN** despawn is requested, **THEN** transform, condition, energy state, storage, cargo identities, and ownership commit before its actor disappears.
26. `FOpenWorldVehicleReloadIdentityTest` — `Labcraft.OpenWorld.Vehicle.ReloadIdentity` — **GIVEN** a serialized vehicle becomes resident again, **WHEN** reload completes, **THEN** exactly one actor representation restores the same persistent vehicle and cargo identities.
27. `FOpenWorldOccupiedVehicleNoDespawnTest` — `Labcraft.OpenWorld.Vehicle.NoOccupiedDespawn` — **GIVEN** memory mitigation selects an occupied vehicle as a release candidate, **WHEN** the candidate is evaluated, **THEN** it is rejected and no occupied vehicle state is lost.
28. `FOpenWorldVehicleRemainsAtOriginTest` — `Labcraft.OpenWorld.Vehicle.FastTravelRemain` — **GIVEN** fast travel commits without an eligible selected vehicle, **WHEN** arrival completes, **THEN** the player's vehicle remains persisted at its origin location with unchanged cargo.
29. `FOpenWorldVehicleSafeHouseTransferTest` — `Labcraft.OpenWorld.Vehicle.SafeHouseTransfer` — **GIVEN** an eligible selected vehicle in the origin transfer bay and a compatible destination bay, **WHEN** fast travel commits, **THEN** the vehicle and cargo transfer once and their mass contributes to `C_fast_travel`.

### Safe-House Fast Travel

30. `FOpenWorldFastTravelOriginRestrictionTest` — `Labcraft.OpenWorld.FastTravel.OriginRestriction` — **GIVEN** the player is outside an active safe house, **WHEN** fast travel is requested, **THEN** the request is rejected before cost reservation or destination preload.
31. `FOpenWorldFastTravelDestinationRestrictionTest` — `Labcraft.OpenWorld.FastTravel.DestinationRestriction` — **GIVEN** a destination that is not an active safe house, **WHEN** it is selected, **THEN** confirmation remains unavailable and no transaction starts.
32. `FOpenWorldFastTravelDiscoveryTest` — `Labcraft.OpenWorld.FastTravel.Discovery` — **GIVEN** an active but undiscovered destination safe house, **WHEN** destination options are enumerated, **THEN** it is not selectable for fast travel.
33. `FOpenWorldFastTravelCostFormulaTest` — `Labcraft.OpenWorld.FastTravel.CostFormula` — **GIVEN** valid origin, destination, route, economy, and payload data, **WHEN** cost is calculated, **THEN** the result equals `C_fast_travel` rounded upward to `Q_currency` and contains no region-specific branch.
34. `FOpenWorldFastTravelInsufficientFundsTest` — `Labcraft.OpenWorld.FastTravel.InsufficientFunds` — **GIVEN** available currency below `C_fast_travel`, **WHEN** confirmation is attempted, **THEN** no cost, time, position, vehicle, or destination state changes.
35. `FOpenWorldFastTravelChargeOnceTest` — `Labcraft.OpenWorld.FastTravel.ChargeOnce` — **GIVEN** a successful placement commit followed by duplicate completion callbacks, **WHEN** the journal reconciles, **THEN** `C_fast_travel` is deducted exactly once.
36. `FOpenWorldFastTravelCreativeCostTest` — `Labcraft.OpenWorld.FastTravel.CreativeCost` — **GIVEN** Creative Mode and an otherwise eligible journey, **WHEN** cost is evaluated, **THEN** the payable cost is zero while readiness and memory admission still run.
37. `FOpenWorldPredictedTimeFormulaTest` — `Labcraft.OpenWorld.FastTravel.PredictedTime` — **GIVEN** a valid ordered route and movement profile, **WHEN** ETA is calculated, **THEN** it equals `T_access + Σ(d_e / max(v_e, v_floor) + t_e) + T_stream + T_arrival` and is finite and non-negative.
38. `FOpenWorldFastTravelTimeAdvanceTest` — `Labcraft.OpenWorld.FastTravel.TimeAdvance` — **GIVEN** a successful fast-travel commit, **WHEN** world time and off-screen systems update, **THEN** each receives `T_predicted` once without a real-time waiting timer.

### Persistence and Recovery

39. `FOpenWorldPreUnloadFailureRecoveryTest` — `Labcraft.OpenWorld.Recovery.PreUnloadFailure` — **GIVEN** destination streaming fails before source unload, **WHEN** recovery executes, **THEN** destination requests cancel, the source remains resident, reserved cost releases, and the player retains source ownership.
40. `FOpenWorldPostUnloadFailureRecoveryTest` — `Labcraft.OpenWorld.Recovery.PostUnloadFailure` — **GIVEN** streaming fails after source unload begins, **WHEN** the journal is reconciled, **THEN** the player and occupied vehicle restore at the committed destination recovery anchor or last valid safe house exactly once.
41. `FOpenWorldDeathBeforeCommitTest` — `Labcraft.OpenWorld.Recovery.DeathBeforeCommit` — **GIVEN** player death resolves before destination ownership commit, **WHEN** respawn is selected, **THEN** the transition cancels and source-region recovery applies.
42. `FOpenWorldDeathAfterCommitTest` — `Labcraft.OpenWorld.Recovery.DeathAfterCommit` — **GIVEN** player death resolves after destination ownership commit, **WHEN** respawn is selected, **THEN** destination recovery applies even if source actors remain visible.
43. `FOpenWorldSavePendingDuringStreamingTest` — `Labcraft.OpenWorld.Persistence.SavePending` — **GIVEN** a save request during a non-stable transition state, **WHEN** the request is accepted, **THEN** it remains pending until a stable boundary and no mixed-region snapshot is written.
44. `FOpenWorldSaveTransitionIdempotenceTest` — `Labcraft.OpenWorld.Persistence.SaveIdempotence` — **GIVEN** repeated save and transition callbacks for one transaction identifier, **WHEN** persistence commits, **THEN** one stable snapshot, one fee outcome, one time outcome, and one actor binding result.
45. `FOpenWorldTransitionJournalReloadTest` — `Labcraft.OpenWorld.Persistence.JournalReload` — **GIVEN** application close after a journal write but before pending-save confirmation, **WHEN** the profile reloads, **THEN** the last committed save and journal deterministically roll back or complete the transition without claiming the pending save succeeded.
46. `FOpenWorldBoundaryPersistentDuplicationTest` — `Labcraft.OpenWorld.Persistence.NoBoundaryDuplication` — **GIVEN** repeated crossings and stale load completions, **WHEN** facilities, vehicles, items, discoveries, and research records reconcile, **THEN** each persistent identity and one-time event exists exactly once.

### Performance and Budget Compliance

47. `FOpenWorldMemoryFractionCeilingTest` — `Labcraft.OpenWorld.Performance.MemoryFraction` — **GIVEN** measured resident memory and the configured ceiling, **WHEN** `F_used` is evaluated throughout every benchmark, **THEN** it equals `M_resident / 4,294,967,296` and never exceeds `1.0` for a passing run.
48. `FOpenWorldMemoryMitigationOrderTest` — `Labcraft.OpenWorld.Performance.MemoryMitigation` — **GIVEN** `F_used` reaches the configured warning threshold, **WHEN** mitigation runs, **THEN** it follows data priority, never reduces `D_stream` below `D_min`, and never releases required collision, recovery cells, the player, or the occupied vehicle.
49. `FOpenWorldFrameBudgetTraversalTest` — `Labcraft.OpenWorld.Performance.FrameBudget` — **GIVEN** each approved target-hardware profile and benchmark traversal after its configured warm-up, **WHEN** the capture window completes, **THEN** mean frame rate is at least 60 fps and 95th-percentile total frame time is at most 16.6 ms.
50. `FOpenWorldDrawCallCeilingTest` — `Labcraft.OpenWorld.Performance.DrawCalls` — **GIVEN** each approved traversal under the agreed draw-call counter, **WHEN** every captured frame is inspected, **THEN** no frame exceeds 2,000 submitted draw calls.
51. `FOpenWorldRegionLoadBalanceTest` — `Labcraft.OpenWorld.Performance.RegionLoadBalance` — **GIVEN** measured memory, draw calls, frame time, and valid allocations for every configured region, **WHEN** `B_i` is calculated, **THEN** every result is at most `1.0` and no under-budget resource masks an over-budget resource.
