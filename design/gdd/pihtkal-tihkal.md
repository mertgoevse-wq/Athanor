# PiHKAL/TiHKAL

> **Status**: In Design
> **Author**: User + Claude Code
> **Last Updated**: 2026-11-17
> **Last Verified**: 2026-11-17
> **Category**: Core
> **Engine**: Unreal Engine 5.4 / Unreal Automation Spec
> **Content Rating**: 18+

## Summary

The PiHKAL/TiHKAL system presents an age-gated, educational catalogue of 234 historical compounds, with 80 simulation-only pathways: 50 phenethylamines and 30 tryptamines. It integrates with the reaction engine through a non-actionable projection that teaches scientific reasoning, history, safety, ethics, and analysis without exposing real-world synthesis instructions; accidents remain recoverable and never cause game over.

> **Quick reference** — Layer: `Foundation` (inferred from the brief) · Priority: `Post-MVP` (build order 8) · Key deps: `Reaction Engine`, `Inventory`, `Analytical Instruments`, `Skill Progression`, `Profile/Parental Controls`

## Overview

PiHKAL/TiHKAL is an 18+ educational content layer covering all 234 compounds documented across the two historical works while limiting interactive synthesis to 80 curated simulation pathways—50 phenethylamines and 30 tryptamines. Each pathway uses the reaction engine for abstract yield, purity, contamination, and safety outcomes, but exposes no real precursor identities, quantities, ratios, temperatures, pressures, timings, pH targets, apparatus configurations, procurement, concealment, dosing, consumption, or bioassay guidance. Versioned legal disclaimers, safety instruction, and historical context frame every interaction; failures lead to analysis, cleanup, and retry rather than game over.

## Player Fantasy

- **Immersion — scholarly chemist:** Safely reconstruct the scientific and historical context of notable compounds inside a controlled virtual laboratory, with consequences presented as hazards to understand rather than thrills to pursue.
- **Understanding — scientific reader:** Interpret abstract reaction behavior, contamination signals, and analytical evidence to explain why a simulated pathway succeeded or failed.
- **Mastery — pathway scholar:** Earn verified and mastery results across all 80 playable pathways, building a complete research archive without performing or enabling real-world synthesis.
- **Bartle alignment:** **Achievers** pursue pathway completion and mastery bands; **Explorers** uncover compound records, historical links, structural families, and analytical observations across the 234-entry catalogue.

## Detailed Rules

### Content Model

1. The catalogue contains exactly 234 unique compound records. Exactly 80 records are playable: 50 phenethylamines and 30 tryptamines; the remaining 154 are reference-only.
2. Every record includes educational history, high-level chemistry concepts, hazard categories, ethics, jurisdiction-sensitive legal context, and non-actionable analytical interpretation.
3. Playable pathways contain abstract operation identifiers and learning objectives only. Real recipe fields are prohibited from content assets, UI, logs, telemetry, save data, exports, search previews, and accessibility text.
4. The system consumes a `SafeEducationalReactionResult` from the reaction engine: normalized yield, purity, contamination severity, safety events, and abstract observations. It must not expose the engine's raw recipe/setup payload.

### Age Gate and Access

1. PiHKAL/TiHKAL content is hidden until the active profile attests that the player is at least 18, accepts the current disclaimer version, completes the educational-use acknowledgement, and passes available platform parental controls.
2. The gate appears before any gated title, thumbnail, search result, compound metadata, pathway state, or imported save detail is rendered.
3. Verification is session-scoped. A cold launch, profile switch, disclaimer-policy update, or parental-control change requires a new gate evaluation.
4. The system stores only the gate result, policy version, and session identifier; it does not store a date of birth.
5. Declining, failing, cancelling, timing out, or receiving an unknown parental-control result denies access and returns the player to non-gated content without penalty.
6. Creative Mode never bypasses the age gate, disclaimer, educational-use acknowledgement, content redaction, or platform parental controls.

### Pathway Unlocks

1. Story/Tutorial access requires: content access granted; the pathway's prerequisite concept modules completed; its virtual safety module completed; required instrument certification unlocked; and every prerequisite node in the pathway graph completed at `Verified` or better.
2. Reference-only records can be studied but never started as synthesis simulations.
3. Creative Mode unlocks all 80 playable pathways after content access is granted. It removes progression requirements, not content-safety boundaries; hazard information remains visible even when mechanical safety penalties are disabled.
4. Unlocks are data-driven, reevaluated when prerequisites or content versions change, and never inferred from client-visible UI state alone.

### Simulation Flow

1. **Select:** Choose an unlocked pathway and review its historical, ethical, legal, and hazard context.
2. **Plan:** Fill abstract material, equipment, safety, and analysis slots; no real-world values or substitutions are displayed.
3. **Check:** The simulation validates virtual PPE, containment, ventilation category, equipment compatibility, waste plan, and required material slots.
4. **Run:** Execute abstract phases—setup, transformation, isolation, purification, and analysis—through fictionalized controls and normalized ranges.
5. **Resolve:** Read the reaction engine's safe result, calculate displayed yield/purity bands, record safety events, and quarantine contaminated virtual batches.
6. **Learn:** Show a debrief connecting decisions to high-level chemical principles and safety practice. Failure always offers remediation, checkpoint restore, or retry; accidents never trigger game over.
7. **Complete:** A pathway is `Completed` at `Verified` purity or better with all mandatory safety checks passed. `Mastered` additionally requires the mastery purity band and no unresolved contamination or critical safety event.

### Educational and Legal Framing

- Each session begins with a plain-language statement that the experience is a simulation, not instructions, medical advice, legal advice, or encouragement to manufacture, obtain, possess, distribute, or consume controlled substances.
- Legal status is labelled jurisdiction-dependent and date-sensitive; the game never claims universal legality. Content release requires jurisdiction/platform legal review outside this GDD.
- Educational feedback focuses on history, scientific method, hazard recognition, analytical reasoning, uncertainty, ethics, and responsible laboratory practice.
- The system provides no dosing, subjective-effect optimization, consumption, human testing, concealment, evasion, procurement, or real-world troubleshooting guidance.
- Safety failures pause the simulation, preserve progress, explain the violated principle, and route the player to a recoverable remediation task.

## Formulas

All tunable inputs are external data values. Formula outputs are simulation scores only and must not be mapped to real laboratory conditions.

### Pathway Difficulty Scaling

The `PathwayDifficulty` formula is defined as:

`D = clamp(1, 5, 1 + round_half_up(4 × (0.25C + 0.25H + 0.20L + 0.20A + 0.10R)))`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---:|---:|---|---|
| `D` | int | 1–5 | calculated | Displayed difficulty tier. |
| `C` | float | 0–1 | data file | Conceptual-complexity score. |
| `H` | float | 0–1 | data file | Hazard-management complexity, not hazard severity instructions. |
| `L` | float | 0–1 | data file | Normalized abstract phase count/coordination load. |
| `A` | float | 0–1 | data file | Analytical-interpretation burden. |
| `R` | float | 0–1 | data file | Prerequisite-depth score. |

**Output Range:** 1 to 5; invalid inputs are rejected during content validation rather than silently clamped.

**Example:** For `C=0.75`, `H=1.00`, `L=0.50`, `A=0.75`, `R=0.50`, the weighted score is `0.7375`; `D = 1 + round_half_up(2.95) = 4`.

### Synthesis Yield Calculation

The `DisplayedYield` formula is defined as:

`Y = clamp(0, 100, Y_RE × (0.70 + 0.30Q) × (1 - 0.50K))`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---:|---:|---|---|
| `Y` | float | 0–100 | calculated | Displayed simulated yield percentage. |
| `Y_RE` | float | 0–100 | reaction engine | Safe normalized base yield; no raw conditions accompany it. |
| `Q` | float | 0–1 | calculated | Mean performance across abstract phases. |
| `K` | float | 0–1 | reaction engine | Normalized contamination severity. |

**Output Range:** 0% to 100%; non-finite engine output produces `ResultUnavailable`, not a numeric result.

**Example:** `Y_RE=82`, `Q=0.90`, `K=0.10` gives `Y = 82 × 0.97 × 0.95 = 75.6%` after one-decimal display rounding.

### Purity and Completion Thresholds

The `DisplayedPurity` formula is defined as:

`P = clamp(0, 100, P_RE × (1 - K))`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---:|---:|---|---|
| `P` | float | 0–100 | calculated | Displayed simulated purity percentage. |
| `P_RE` | float | 0–100 | reaction engine | Safe normalized pre-contamination purity. |
| `K` | float | 0–1 | reaction engine | Normalized contamination severity. |
| `B` | enum | 4 values | calculated | `Contaminated`, `Instructional`, `Verified`, or `Mastery`. |

`B(P) = Contaminated` for `P < 70`; `Instructional` for `70 ≤ P < 90`; `Verified` for `90 ≤ P < 98`; `Mastery` for `P ≥ 98`.

**Output Range:** 0% to 100%. Only `Verified` and `Mastery` satisfy pathway-completion prerequisites; thresholds are content configuration values validated in ascending order.

**Example:** `P_RE=96`, `K=0.08` gives `P=88.32%`, therefore `B=Instructional`; the debrief is retained, but the pathway is not complete.

### Age Verification Timing

The `GateRequired` formula is defined as:

`G = N ∨ S ∨ V ∨ P`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---:|---:|---|---|
| `G` | bool | 0–1 | calculated | Whether the gate must appear before content render. |
| `N` | bool | 0–1 | session state | No successful verification exists in the current session. |
| `S` | bool | 0–1 | profile system | Active profile changed. |
| `V` | bool | 0–1 | data file/session state | Disclaimer policy version changed. |
| `P` | bool | 0–1 | platform service | Parental-control state changed or became unknown. |

**Output Range:** `false` or `true`; evaluation occurs synchronously before any gated asset is requested. Unknown state sets `G=true`.

**Example:** A verified session with no profile or policy change has `G=0`; switching profiles sets `S=1`, so `G=1` immediately.

### Content Access Gating

The `ContentAccess` formula is defined as:

`X = I18 × ID × IE × IP`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---:|---:|---|---|
| `X` | bool | 0–1 | calculated | Access to all PiHKAL/TiHKAL content. |
| `I18` | bool | 0–1 | gate response | Player attests age 18 or older. |
| `ID` | bool | 0–1 | gate response | Current legal disclaimer accepted. |
| `IE` | bool | 0–1 | gate response | Educational-use acknowledgement accepted. |
| `IP` | bool | 0–1 | platform service | Platform parental controls explicitly permit access. |

**Output Range:** `0` (deny and unload) or `1` (allow this session). No partial preview state exists.

**Example:** `I18=1`, `ID=1`, `IE=1`, `IP=0` yields `X=0`; access remains denied even in Creative Mode.

## Edge Cases

### Age-Gate Bypass Attempts

- **If a deep link, search result, imported save, debug command, mod, or stale widget requests gated content before `X=1`:** reject the request, unload any queued gated asset, show the age gate, and expose no compound metadata.
- **If age, disclaimer, or parental-control state cannot be resolved:** fail closed, preserve non-gated progress, and permit retry without penalty.
- **If the active profile changes while gated content is open:** close the content immediately, clear transient gated data, and require a fresh evaluation.

### Synthesis Failure States

- **If an abstract phase fails or a recoverable safety event occurs:** pause the pathway, preserve the latest safe checkpoint, show a principle-focused debrief, and offer remediation or retry; never trigger game over.
- **If the reaction engine returns missing, non-finite, or incompatible data:** mark `ResultUnavailable`, award no completion, retain consumed virtual resources at the pre-run checkpoint, and log a content-validation error.
- **If several failure events occur together:** resolve critical safety, contamination, missing material, then performance feedback in that priority order.

### Contaminated Pathway Results

- **If `K>0` or `B=Contaminated`:** quarantine the virtual batch, block completion/publication rewards, create an analysis/remediation objective, and prohibit consumption or human-testing interactions.
- **If remediation improves the result:** save a new result revision while retaining the original contaminated record for educational comparison and audit.

### Missing Precursor Chemicals

- **If any abstract required-material slot is empty at validation:** do not start or consume inventory; highlight the missing slot category without naming substitutes, vendors, acquisition routes, or real quantities.
- **If a material disappears after checkpoint restore or content update:** pause before the next phase and return all remaining virtual materials to the checkpoint inventory state.

### Pathway Completion Tracking

- **If the same pathway result is submitted more than once:** use the pathway ID plus result revision ID as an idempotency key; grant completion, unlocks, and rewards once.
- **If prerequisite data changes after completion:** retain the historical result, recompute future unlock eligibility, and never revoke already earned educational archive entries.
- **If save migration finds an unknown pathway ID:** quarantine that record as legacy data, show no gated metadata until access is granted, and do not count it toward totals.

### Disclaimer Display Timing

- **If the disclaimer asset is missing, outdated, untranslated, or fails to render:** deny access; a blank, partial, or fallback-free screen cannot count as acceptance.
- **If the policy version changes mid-session:** finish the current non-interactive debrief, then close gated navigation and require acceptance before the next interactive action.
- **If accessibility narration is enabled:** narrate the complete disclaimer before enabling acceptance; skipping narration does not preselect acceptance.

## Dependencies

- **Upstream (Depends on):**
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — calculates multi-step synthetic pathway kinetics, stoichiometric yields, and thermal control profiles.
  - `Analytical Instruments` (`design/gdd/analytical-instruments.md`) — evaluates synthetic purity via simulated 1H-NMR chemical shifts, MS fragmentation, and HPLC retention times.
  - `Storyline & Quests` (`design/gdd/storyline-quests.md`) — integrates pathways into historical pharmacological research arcs, academic symposiums, and clandestine commissions.
- **Downstream (Depended on by):**
  - `Inventory & Equipment` (`design/gdd/inventory-system.md`) — tracks controlled precursor reagent lot numbers, DEA schedule compliance, and secure safe storage.
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — triggers regulatory inspections, DEA audits, and ventilation requirements for volatile amines.
  - `Character Customization & RPG Systems` (`design/gdd/character-customization.md`) — alters Academic Respect and Regulatory Heat reputation axes upon synthesis verification.

## Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `EducationalPurityTargetMin` | float64 | $95.0\%$ | $80.0 - 99.0\%$ | Minimum chromatographic purity required to validate a landmark synthetic pathway |
| `RegulatoryAuditProbability` | float64 | $0.25$ | $0.05 - 0.75$ | Baseline chance of DEA/regulatory inspection upon ordering scheduled precursor chemicals |
| `PrecursorShelfLifeDays` | float64 | $30.0\text{ days}$ | $7.0 - 90.0\text{ days}$| In-game time before delicate substituted benzaldehydes degrade without inert gas storage |
| `DisclaimerReconfirmationHours`| float64 | $24.0\text{ h}$ | $1.0 - 168.0\text{ h}$| Interval after which 18+ educational disclaimer must be re-acknowledged by player |
| `AcademicReputationBonus` | float64 | $15.0$ | $5.0 - 50.0$ | Academic respect gained when presenting an authentic total synthesis paper |

## Acceptance Criteria

Implement as deterministic Unreal Automation Specs under `FAthanorPihtkalTihkalSpec`; each criterion maps to one independent `It` case with isolated fixtures.

### Age Gating

1. **GIVEN** a new session with no gate record, **WHEN** PiHKAL/TiHKAL navigation is requested, **THEN** the gate renders before any gated metadata or asset request.
2. **GIVEN** the player attests an age below 18, **WHEN** the gate is submitted, **THEN** access is denied and the player returns to non-gated content.
3. **GIVEN** the player attests age 18 and all other indicators equal 1, **WHEN** the gate is submitted, **THEN** `X=1` for the current session.
4. **GIVEN** age attestation is accepted but the disclaimer is declined, **WHEN** access is calculated, **THEN** `X=0` and no preview is shown.
5. **GIVEN** a verified profile, **WHEN** the active profile changes, **THEN** open gated content closes and `G=1` before further interaction.
6. **GIVEN** a verified session, **WHEN** the disclaimer policy version changes, **THEN** `G=1` and the new version must be accepted.
7. **GIVEN** platform parental controls explicitly deny access, **WHEN** all local acknowledgements are accepted, **THEN** `X=0`.
8. **GIVEN** parental-control state is unknown or times out, **WHEN** access is calculated, **THEN** the system fails closed with a retry option.
9. **GIVEN** Creative Mode is active, **WHEN** the age gate has not passed, **THEN** all 234 records and all 80 pathways remain hidden.

### Pathway Unlocks

10. **GIVEN** Story Mode and an incomplete concept prerequisite, **WHEN** a pathway unlock is evaluated, **THEN** it remains locked and identifies only the required learning module.
11. **GIVEN** the concept prerequisite is complete but the safety module is incomplete, **WHEN** unlock is evaluated, **THEN** the pathway remains locked.
12. **GIVEN** all modules are complete but a graph prerequisite is below `Verified`, **WHEN** unlock is evaluated, **THEN** the dependent pathway remains locked.
13. **GIVEN** access is granted and every configured prerequisite is satisfied, **WHEN** unlock is evaluated, **THEN** the playable pathway opens.
14. **GIVEN** a reference-only record, **WHEN** the player requests simulation, **THEN** no start action exists and the educational record remains readable.
15. **GIVEN** Creative Mode with `X=1`, **WHEN** the pathway list loads, **THEN** exactly 80 playable pathways are unlocked regardless of progression.
16. **GIVEN** a prerequisite configuration update, **WHEN** the content version reloads, **THEN** future unlock eligibility is recomputed from data without deleting historical archive entries.
17. **GIVEN** corrupted progression data, **WHEN** unlock evaluation runs, **THEN** pathways fail locked, non-gated progress is preserved, and a recoverable error is logged.

### Synthesis Results

18. **GIVEN** `C=0.75`, `H=1`, `L=0.5`, `A=0.75`, `R=0.5`, **WHEN** difficulty is calculated, **THEN** `D=4`.
19. **GIVEN** any difficulty input outside `0–1`, **WHEN** content validation runs, **THEN** the asset is rejected rather than silently clamped.
20. **GIVEN** `Y_RE=82`, `Q=0.90`, `K=0.10`, **WHEN** displayed yield is calculated, **THEN** one-decimal output is `75.6%`.
21. **GIVEN** a non-finite reaction-engine yield, **WHEN** result resolution runs, **THEN** status is `ResultUnavailable` and no completion is awarded.
22. **GIVEN** `P_RE=96` and `K=0.08`, **WHEN** purity is calculated, **THEN** `P=88.32%` and band is `Instructional`.
23. **GIVEN** `P=89.99%`, **WHEN** completion is evaluated, **THEN** the pathway is not complete.
24. **GIVEN** `P=90%` and all mandatory safety checks passed, **WHEN** completion is evaluated, **THEN** status is `Completed` with `Verified` band.
25. **GIVEN** `P=98%`, no unresolved contamination, and no critical safety event, **WHEN** mastery is evaluated, **THEN** status is `Mastered`.
26. **GIVEN** `P=100%` but a critical safety event remains unresolved, **WHEN** mastery is evaluated, **THEN** mastery is withheld and remediation is offered.
27. **GIVEN** a recoverable lab accident, **WHEN** the event resolves, **THEN** the latest safe checkpoint, cleanup task, and retry are available and no game-over state is entered.

### Required Edge Cases

28. **GIVEN** a deep link to a gated compound while `X=0`, **WHEN** the link resolves, **THEN** no compound title, thumbnail, metadata, or pathway state is exposed.
29. **GIVEN** `K>0`, **WHEN** a result is stored, **THEN** the virtual batch is quarantined and analysis/remediation is created.
30. **GIVEN** an abstract required-material slot is empty, **WHEN** pre-run validation executes, **THEN** the pathway does not start and inventory is unchanged.
31. **GIVEN** an identical pathway ID and result revision ID is submitted twice, **WHEN** tracking processes both, **THEN** completion and rewards are granted exactly once.
32. **GIVEN** the disclaimer asset is missing or fails to render, **WHEN** the gate opens, **THEN** acceptance is disabled and access remains denied.
33. **GIVEN** safety, contamination, and missing-material events occur in one tick, **WHEN** failure resolution runs, **THEN** they resolve in safety → contamination → missing-material → performance order.

### Educational Content Delivery

34. **GIVEN** the content manifest loads, **WHEN** catalogue totals are audited, **THEN** exactly 234 unique records exist.
35. **GIVEN** the content manifest loads, **WHEN** playable records are counted, **THEN** exactly 50 phenethylamines and 30 tryptamines are playable and 154 records are reference-only.
36. **GIVEN** any playable record, **WHEN** schema validation runs, **THEN** history, high-level concepts, hazards, ethics, legal-context label, and analysis-learning fields are present.
37. **GIVEN** any content asset, UI string, log, telemetry event, save field, export, or accessibility label, **WHEN** prohibited-field scanning runs, **THEN** no real precursor identity, quantity, ratio, temperature, pressure, timing, pH target, apparatus configuration, procurement, concealment, dosing, consumption, or bioassay guidance is present.
38. **GIVEN** a pathway starts, **WHEN** the first interactive control becomes available, **THEN** the historical/ethical/legal/hazard context has already been displayed.
39. **GIVEN** a failed pathway, **WHEN** the debrief renders, **THEN** it explains at least one high-level principle, identifies the safety category, and offers a recoverable next action without real-world troubleshooting.
40. **GIVEN** legal context is displayed, **WHEN** the player opens any compound record, **THEN** it states that laws vary by jurisdiction and date and does not claim universal legality.
41. **GIVEN** screen narration is enabled, **WHEN** the disclaimer renders, **THEN** its complete text is available to narration before acceptance is enabled and no acceptance value is preselected.
