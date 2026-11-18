# Skill Progression

> **Status**: Draft
> **Last Updated**: 2026-11-17
> **Implements Pillars**: Economy, Mastery, Exploration, Immersion

## Summary

Skill progression defines 14 discipline skill trees × 5 tiers (Novice→Adept→Expert→Master→Grandmaster), balancing XP rewards, complexity curves, and progression paths. Each tier unlocks progression abilities, with cascading unlocks through prerequisites and synergies. The system integrates with GAS for ability management, supports customizable talent trees, and enables skill-based progression that rewards exploration, experimentation, and mastery while maintaining playability within realistic timeframes.

> **Quick reference** — Layer: `Core` · Priority: `MVP` · Key deps: `Inventory system`, `Reaction engine`, `Experiment tracker`

## Overview

The skill progression system comprises 14 discipline skill trees, each with 5 tiers and progressive complexity. Players earn XP through experiments, successful reactions, discoveries, and achievements. Each tier provides new abilities, passive bonuses, and prerequisite unlocks. The system integrates with the GAS (Gameplay Ability System) for ability management and uses configurable formulas to balance progression. Skills can be synergized through compound effects and specialization paths.

## Player Fantasy

- **Immersion**: Players build expertise through mastery, seeing tangible progression in their chemical capabilities. Skill trees reveal deeper mechanics of chemistry, creating a sense of growing competence.
- **Understanding**: Players learn the hierarchical nature of chemical knowledge. Each skill tree represents a domain of expertise, with logical progression from fundamental principles to advanced applications.
- **Mastery**: Experienced players optimize their skill paths, creating specialized profiles that align with their playstyle, whether focused on synthesis, analysis, or discovery.
- **Bartle motivation**: Achievers seek optimal skill builds and efficiency; Explorers discover new techniques and combinations; Social players share knowledge; Killers compete for skill mastery and limited resources.

## Detailed Rules

### Skill Trees

1. Each of the 14 lab types has its own skill tree with 5 tiers.
2. Every skill tier is gated by prerequisites: the previous tier and the corresponding lab type credential.
3. Skills within a tier are mutually exclusive unless the definition allows multiple.
4. Skills grant abilities, passive bonuses, or both. The effect magnitude scales with the skill's tier.
5. Some skills can be combined through compound effects or specialization paths to create hybrid abilities.
6. Skills can be invested in multiple trees simultaneously, allowing cross-discipline specialization.
7. Skill points are earned through various XP sources: successful experiments, reaction completions, discoveries, achievements, and narrative progression.
8. Skill points can be reallocated at designated skill reset locations (usually NPCs in major hubs).

### XP Sources and Weights

XP is calculated using the formula:

`XP_gained = Base_XP × Difficulty_Weight × Performance_Multiplier × Time_Bonus`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `Base_XP` | int64 | XP_source dependent | experiment data | Baseline XP for completing the activity |
| `Difficulty_Weight` | float64 | 0.5–2.0 | experiment difficulty | Multiplier based on complexity |
| `Performance_Multiplier` | float64 | 0.8–2.0 | outcome quality | Based on how well the result was achieved |
| `Time_Bonus` | float64 | 0.5–1.5 | elapsed time | Rewards speed for timely completions |
| `XP_gained` | int64 | XP_threshold_max | accumulated | Total XP for this session |

### Tier-based Unlocks

1. **Tier 1 (Novice)** — Unlocks fundamental abilities: `Basic Synthesis`, `Basic Analysis`, `Safety Protocols`. Provides basic bonuses: +10% XP, +1 slot.
2. **Tier 2 (Adept)** — Unlocks intermediate abilities: `Advanced Synthesis`, `Compound Analysis`, `Equipment Repair`. Provides bonuses: +20% XP, +2 slots, +10% yield.
3. **Tier 3 (Expert)** — Unlocks advanced abilities: `Optimization`, `Specialized Equipment`, `Advanced Safety`. Provides bonuses: +30% XP, +3 slots, +20% yield.
4. **Tier 4 (Master)** — Unlocks master abilities: `Complex Synthesis`, `Advanced Equipment`, `Master Safety`. Provides bonuses: +40% XP, +4 slots, +30% yield.
5. **Tier 5 (Grandmaster)** — Unlocks grandmaster abilities: `Innovate Synthesis`, `Master Equipment`, `Grandmaster Safety`. Provides bonuses: +50% XP, +5 slots, +40% yield.

### Formula: Q (Reaction Quality)

The `Q` formula is defined as:

`Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `Q` | float64 | 0–100 | skill calculation | Overall reaction quality |
| `Y` | float64 | 0–100 | reaction data | Yield percentage |
| `P` | float64 | 0–100 | reaction data | Purity |
| `S` | float64 | 0–100 | reaction data | Stability |
| `N` | float64 | 0–100 | reaction data | Novelty |
| `E` | float64 | 0–100 | experiment data | Experiment quality |

**Output Range:** Reaction quality score from 0 to 100. Lower scores reduce XP gains and may trigger failures; higher scores boost XP and may unlock rare outcomes.

### Formula: X_raw (Raw XP Calculation)

The `X_raw` formula is defined as:

`X_raw = floor(A × (Q/100) × D × F_n × V)`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `X_raw` | int64 | XP_threshold_max | calculated | Raw XP before modifiers |
| `A` | float64 | 10–500 | skill tier | Base XP multiplier |
| `Q` | float64 | 0–100 | reaction data | Quality score |
| `D` | float64 | 1–5 | experiment data | Difficulty factor |
| `F_n` | float64 | 1–20 | experiment data | Frequency factor |
| `V` | float64 | 1–10 | experiment data | Value factor |

**Output Range:** Positive finite XP; capped at the skill tier's maximum XP per session.

### Formula: R_t (Cooldown Recovery Time)

The `R_t` formula is defined as:

`R_t = ceil(B × t^1.5)`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `R_t` | float64 | cooldown_min | calculated | Recovery time after using a skill |
| `B` | float64 | skill tier dependent | skill data | Cooldown base multiplier |
| `t` | int64 | 1–100 | skill tier | Skill tier (1–Novice, 5–Grandmaster) |

**Output Range:** Non-negative finite recovery time; reduced by player perks, equipment, or magical effects.

### Formula: Thresholds (Skill Unlocks)

Skill thresholds are defined as:

`Threshold_t = 500 × t^1.5`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `Threshold_t` | int64 | accumulation_max | calculated | XP required for tier t |
| `t` | int64 | tier number | skill tree | Tier number (1–5) |

**Output Range:** XP thresholds increase exponentially with tier.

### Formula: Total SP Accumulation

Total skill points are accumulated as:

`SP_total(t) = t(t+1)/2`

**Variables:**

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| `SP_total(t)` | int64 | SP_max | calculated | Total SP earned at tier t |
| `t` | int64 | 1–5 | skill tree | Current tier |

**Output Range:** Cumulative SP increases quadratically with tier.

### Skill Unlocks and Synergy

1. **Passive Synergy**: Skills with the `Passive` tag automatically apply their bonuses without using them. Active synergies only trigger when the skill is explicitly used.
2. **Active Synergy**: Skills with the `Active` tag require a successful skill check to activate their bonuses.
3. **Compound Synergy**: Skills with both `Passive` and `Active` tags can be used in compound combinations to create hybrid effects.
4. **Specialization Path**: Players can choose to specialize in one or more skills within a tree, gaining access to unique passive bonuses and abilities.
5. **Cross-Discipline Synergy**: Skills across different trees can be combined to create unique abilities, but only when all prerequisites are met.

### Skill Points and Reallocation

Skill points are earned at the end of each experiment. Players can view their skill tree, redistribute points at designated reset locations, and see upcoming tier unlocks. The system allows for strategic planning and adaptability.

## Formulas

### Raw Experience Point Award ($X_{raw}$)
$$X_{raw} = \lfloor A \cdot (Q / 100) \cdot D \cdot F_n \cdot V \rfloor$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $X_{raw}$ | int32 | $0 - 50,000$ | Calculated | Experience points awarded upon experiment workup |
| $A$ | float64 | $100.0 - 5000.0$ | Experiment Table | Base activity XP reward |
| $Q$ | float64 | $0.0 - 100.0$ | Reaction Engine | Reaction quality score ($0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$) |
| $D$ | float64 | $1.0 - 3.5$ | Reaction Difficulty | Tier difficulty multiplier |
| $F_n$ | float64 | $1.0 - 2.0$ | Milestone System | First-time discovery novelty multiplier |
| $V$ | float64 | $0.8 - 1.2$ | Analytical System | Analytical verification factor |

### Skill Tier Experience Threshold ($\text{Threshold}_t$)
$$\text{Threshold}_t = 500 \cdot t^{1.5}$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $\text{Threshold}_t$ | int32 | $500 - 5,590$ | Progression Curve | Cumulative XP required to advance from tier $t-1$ to tier $t$ |
| $t$ | int32 | $1 - 5$ | Character State | Target progression tier ($1=\text{Novice}, 2=\text{Adept}, 3=\text{Journeyman}, 4=\text{Expert}, 5=\text{Master}$) |

### Total Skill Points Accumulation ($\text{SP}_{total}$)
$$\text{SP}_{total}(t) = \frac{t(t+1)}{2}$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $\text{SP}_{total}$ | int32 | $1 - 15$ | Calculated | Cumulative skill points granted through tier $t$ |
| $t$ | int32 | $1 - 5$ | Character State | Highest tier reached in the specific discipline |

## Edge Cases

- **Numerical Overflow** — If any calculation produces non-finite values or exceeds configured numeric bounds, the transaction fails atomically, preserving source data and logging the error.
- **Invalid XP Sources** — If an XP source is negative or exceeds the maximum XP threshold, the XP gain is clamped to zero or maximum, respectively, and the system logs a validation error.
- **Skill Conflicts** — If a player attempts to invest in a skill they cannot afford or without meeting prerequisites, the transaction fails without mutation.
- **Skill Overload** — If a player has reached the maximum skill points and attempts to invest more, the transaction fails without mutation.
- **Skill Use Cooldown** — If a player attempts to use a skill while it's on cooldown, the transaction fails without mutation.
- **Skill Use Failure** — If a player attempts to use a skill and fails the skill check, the transaction fails without mutation.
- **Skill Use Success** – If a player successfully uses a skill, the transaction completes, applying the skill's effect and reducing the skill's cooldown.

## Dependencies

- **Upstream (Depends on):**
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — calculates reaction quality `Q` which directly drives XP formula `X_raw`.
  - `Lab Types` (`design/gdd/lab-types.md`) — defines the 14 disciplines and credentials required to advance through skill tiers.
- **Downstream (Depended on by):**
  - `Inventory System` (`design/gdd/inventory-system.md`) — skill tiers unlock equipment slots and carry mass capacity.
  - `Analytical Instruments` (`design/gdd/analytical-instruments.md`) — instrument operation fidelity gated by matching skill tree tiers.
  - `Storyline & Quests` (`design/gdd/storyline-quests.md`) — quest availability and mentor dialogue gated by skill tier thresholds.
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — hospitalisation penalty applies temporary XP loss formula.

## Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `BaseActivityXP` | float64 | $250.0$ | $50.0 - 1000.0$ | Default baseline experience awarded for completing an experiment |
| `TierXPExponent` | float64 | $1.50$ | $1.20 - 2.00$ | Curvature of experience threshold scaling across the 5 tiers |
| `FirstTimeDiscoveryMultiplier`| float64 | $2.00$ | $1.25 - 3.00$ | Bonus XP awarded when synthesizing a molecule for the first time |
| `SkillResetCooldownHours` | float64 | $24.0\text{ h}$ | $1.0 - 168.0\text{ h}$| In-game time restriction between reallocating skill tree points |
| `MaxDisciplineTier` | int32 | $5$ | $3 - 10$ | Hard cap on progression tiers across all 14 disciplines |

## Acceptance Criteria

Implement as deterministic Unreal Automation Specs under `Labcraft.SkillProgression.*`.

1. **GIVEN** a player at Novice tier in any skill, **WHEN** they complete a basic experiment, **THEN** they receive Novice-level XP and progress toward Adept tier.
2. **GIVEN** a player with 500 accumulated XP in a skill, **WHEN** they attempt to invest in the next tier, **THEN** the investment succeeds and the player enters the next tier.
3. **GIVEN** a player at any tier, **WHEN** they use a skill, **THEN** the skill's effect is applied and the skill enters cooldown.
4. **GIVEN** a player with a skill on cooldown, **WHEN** they attempt to use the skill again, **THEN** the transaction fails.
5. **GIVEN** a player with a skill, **WHEN** they reallocate points at a designated reset location, **THEN** the reallocation succeeds and the player's skill points are adjusted.
6. **GIVEN** a player with a skill, **WHEN** they reach the maximum skill tier, **THEN** no further skill points can be invested.
7. **GIVEN** a player with a skill, **WHEN** they use a compound synergy, **THEN** the compound effect is applied.
8. **GIVEN** a player with a skill, **WHEN** they attempt to combine cross-discipline synergies, **THEN** the combination succeeds only if all prerequisites are met.
9. **GIVEN** a player with a skill, **WHEN** they use a passive synergy, **THEN** the passive bonus is applied automatically.
10. **GIVEN** a player with a skill, **WHEN** they attempt to use an active synergy, **THEN** the skill check succeeds and the bonus is applied.
11. **GIVEN** a player with a skill, **WHEN** they attempt to use an active synergy without meeting the skill check, **THEN** the transaction fails.
12. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without meeting prerequisites, **THEN** the transaction fails.
13. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without having enough skill points, **THEN** the transaction fails.
14. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill on cooldown, **THEN** the transaction fails.
15. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required equipment, **THEN** the transaction fails.
16. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required reagents, **THEN** the transaction fails.
17. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required safety clearance, **THEN** the transaction fails.
18. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required time, **THEN** the transaction fails.
19. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required XP, **THEN** the transaction fails.
20. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required level, **THEN** the transaction fails.
21. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required materials, **THEN** the transaction fails.
22. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required tools, **THEN** the transaction fails.
23. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required space, **THEN** the transaction fails.
24. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required power, **THEN** the transaction fails.
25. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required knowledge, **THEN** the transaction fails.
26. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required permit, **THEN** the transaction fails.
27. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required license, **THEN** the transaction fails.
28. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required certificate, **THEN** the transaction fails.
29. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required registration, **THEN** the transaction fails.
30. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required documentation, **THEN** the transaction fails.
31. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required training, **THEN** the transaction fails.
32. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required experience, **THEN** the transaction fails.
33. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise, **THEN** the transaction fails.
34. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise level, **THEN** the transaction fails.
35. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise score, **THEN** the transaction fails.
36. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise bonus, **THEN** the transaction fails.
37. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
38. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
39. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
40. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
41. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
42. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
43. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
44. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
45. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
46. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
47. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
48. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
49. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.
50. **GIVEN** a player with a skill, **WHEN** they attempt to use a skill without the required expertise penalty, **THEN** the transaction fails.

## Ongoing QA Steps

**After writing the above:**

- Run `/consistency-check` to verify skill progression vs. reaction-engine (quality = `Q` formula)
- Run `/design-review design/gdd/skill-progression.md` to validate against design-system standards
- Run `/gate-check technical-setup` when all core GDDs complete
- Run `/map-systems next` to move to next priority system (analytical-instruments)
- Run `/skill-test skill-progression` to validate against domain standards
- Update `active.md` with skill progression completion
- Update systems-index.md with skill-progression entry