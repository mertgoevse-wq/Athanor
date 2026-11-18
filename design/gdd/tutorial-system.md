# Tutorial System

> **Status**: Draft
> **System**: `tutorial-system`
> **Category**: Meta (tutorial plumbing)
> **Engine/Test Context**: Unreal Engine 5.4 / Unreal Automation Spec
> **Last Updated**: 2026-11-17
> **Implements Pillar**: Learning-first — every mechanic teaches real chemistry

## Summary

The Tutorial System provides isolated, replayable lessons and in-world mentor guidance across all 14 lab types. A shared lesson record preserves progression, completion, skips, retention results, and first-completion XP across both modes while keeping tutorial outcomes separate from world resources. Lessons prioritize safe practice, conceptual understanding, and eventual independent performance.

> **Quick reference** — Layer: `Feature` (inferred) · Priority: `MVP` (inferred) · Modes: `Standalone`, `Integrated` · Key actors: `Player`, `Lab Mentor`

## Overview

Players learn chemistry through a standalone Tutorial Mode and contextual tutorials delivered by each lab type's mentor NPC. Lessons progress from guided demonstrations through assisted practice to retention checks, using concise instructions, adaptive pacing, and optional hints. Standalone lessons provide consequence-free practice; integrated lessons respond to live equipment, procedures, safety risks, and storyline progress. Both modes write to one persistent progression record so educational content is consistent, replayable, and resistant to XP duplication.

## Player Fantasy

- **Immersion — student chemist:** Learn from a credible specialist whose character and teaching style fit the current lab while handling authentic equipment and procedures safely.
- **Understanding — informed practitioner:** Understand why each step works, recognize hazards and failure signals, and transfer concepts from instruction to independent lab work.
- **Mastery — capable scientist:** Complete lessons, pass delayed retention checks, and perform procedures without prompts. **Achievers** see explicit lesson completion and mastery progress; **Socializers** build a guidance relationship with mentors rather than receiving anonymous pop-ups.

## Detailed Rules

### Lesson Model

- Every lesson has a stable `LessonID`, `LabType`, `MentorID`, prerequisite list, ordered objectives, difficulty, base XP, hint set, accessibility alternatives, and retention check.
- Each of the 14 configured lab types owns a character-driven lesson track: clandestine, genetics, radiochemistry, nuclear physics, analysis, NMR spectroscopy, pharmacology, forensics, environmental, materials science, food and flavor, petrochemistry, cosmetic chemistry, and chemical biology.
- Educational steps use the sequence **Explain → Demonstrate → Guided Practice → Independent Practice → Retention Check**. A lesson may omit Demonstrate only when the interaction has no observable procedure.
- Instructions identify the chemistry concept, required action, expected observation, and relevant safety reason. Tutorials never present unsafe real-world conduct as consequence-free outside the simulation.

### Tutorial States

| State       | Meaning                                                      | Valid Transitions                                               |
| ----------- | ------------------------------------------------------------ | --------------------------------------------------------------- |
| `Locked`    | Prerequisites are unmet.                                     | `Available` when all prerequisites resolve.                     |
| `Available` | Lesson may be started or contextually offered.               | `Active` on acceptance.                                         |
| `Active`    | Objectives and tutorial presentation are running.            | `Paused`, `Completed`, or `Skipped`.                            |
| `Paused`    | Progress is retained but tutorial presentation is suspended. | `Active`, `Available` after an abandoned session, or `Skipped`. |
| `Completed` | Required objectives and retention threshold are satisfied.   | `Active` as replay; completion remains recorded.                |
| `Skipped`   | Player declined or exited without completion.                | `Active` as replay; skip history remains recorded.              |

- Only one lesson may be `Active` per player profile. A new lesson request queues behind the active lesson.
- Objective progress is monotonic within an attempt unless the lesson explicitly resets a failed procedure. Starting a new attempt resets attempt-local objectives, not persistent completion data.
- Completion occurs only after every required objective succeeds and the retention score meets the lesson threshold. A failed retention check returns the player to targeted Guided Practice, not to `Locked`.

### Standalone Mode

1. The player launches a lesson from Tutorial Mode, a lesson catalogue, or a replay prompt.
2. The system records the return context, loads an isolated scenario snapshot, and spawns the lesson's mentor representation or remote guidance channel.
3. Tutorial equipment and materials are scenario-owned: they do not consume inventory, create saleable outputs, alter quests, or persist damage/injury.
4. On completion, skip, or exit, only the tutorial record and eligible first-completion XP persist; the previous world context is restored.
5. Standalone and integrated variants with the same `LessonID` share completion status and cannot each award first-completion XP.

### Integrated Mode and Mentor Triggers

- An integrated offer may trigger when the player first enters a lab type, first selects unfamiliar equipment, begins an unmastered procedure, approaches a safety-critical step, fails the same objective twice in one attempt, or explicitly asks the relevant mentor for help.
- A contextual offer fires only when its lesson is `Available`, no tutorial is active, its context predicate is true, its offer cooldown has elapsed, and the mentor can communicate without interrupting a hazard response, cinematic, or blocking dialogue.
- The lab's mentor delivers the lesson in character; instructional accuracy and safety language override characterization.
- Declining an offer records dismissal for that context and suppresses repeat offers until the context changes, the cooldown expires, or the player requests help.
- When a mentor is unavailable, the offer queues. Safety-critical guidance may use an approved remote or system channel, clearly attributed as fallback guidance.

### Completion, Skip, and Replay

- The profile stores per `LessonID`: current state, highest completed stage, attempt count, completion timestamp, best retention score, last retention timestamp, skip count, last mode, and first-completion XP award flag.
- Tutorials may be skipped from `Active` or `Paused`. Skipping never marks completion, grants XP, satisfies lesson prerequisites, or erases partial attempt telemetry.
- Before skipping a safety-critical lesson, the player receives a concise hazard acknowledgement; declining it returns to the lesson. This acknowledgement is not completion evidence.
- Completed and skipped lessons remain replayable from the catalogue or mentor dialogue. Replay may update the best retention score but grants no completion XP and does not repeat one-time narrative rewards.
- Save writes are idempotent by `LessonID` and award flag. When two completion events arrive, the first committed award wins and later duplicates reconcile to the same record.

## Formulas

### Tutorial Completion XP

The `TutorialCompletionXP` formula is defined as:

`TutorialCompletionXP = round(B × (1 + W_d × D) × (1 + W_r × R))`

**Variables:**

| Variable | Type  | Range     | Source     | Description                      |
| -------- | ----- | --------- | ---------- | -------------------------------- |
| `B`      | int   | 25–100 XP | data file  | Lesson base XP.                  |
| `W_d`    | float | 0.00–0.50 | data file  | Maximum difficulty bonus weight. |
| `D`      | float | 0.00–1.00 | calculated | Normalized lesson difficulty.    |
| `W_r`    | float | 0.00–0.25 | data file  | Maximum retention bonus weight.  |
| `R`      | float | 0.00–1.00 | calculated | Retention score divided by 100.  |

**Output Range:** 25–188 XP for configured ranges; awarded once per `LessonID`, with replay output forced to 0 XP.
**Example:** `B=60`, `W_d=0.5`, `D=0.6`, `W_r=0.2`, `R=0.8` gives `round(60 × 1.3 × 1.16) = 90 XP`.

### Adaptive Pacing

The `StepPacingSeconds` formula is defined as:

`StepPacingSeconds = clamp(B_t × (1 + 0.50 × D) × (1 - 0.30 × M), P_min, P_max)`

**Variables:**

| Variable | Type  | Range     | Source     | Description                                                 |
| -------- | ----- | --------- | ---------- | ----------------------------------------------------------- |
| `B_t`    | float | 10–60 s   | data file  | Authored baseline time for the step.                        |
| `D`      | float | 0.00–1.00 | calculated | Normalized lesson difficulty.                               |
| `M`      | float | 0.00–1.00 | calculated | Player mastery from prior completion and retention history. |
| `P_min`  | float | 8–20 s    | data file  | Minimum target step window.                                 |
| `P_max`  | float | 60–90 s   | data file  | Maximum target step window.                                 |

**Output Range:** `P_min` to `P_max`; no timed failure is applied when an accessibility accommodation disables timing.
**Example:** `B_t=30`, `D=0.6`, `M=0.5`, `P_min=10`, `P_max=75` gives `33.15 s`.

### Hint Frequency

The `HintIntervalSeconds` formula is defined as:

`HintIntervalSeconds = clamp(H_b + H_m × M - H_f × F, H_min, H_max)`

**Variables:**

| Variable | Type  | Range     | Source     | Description                                              |
| -------- | ----- | --------- | ---------- | -------------------------------------------------------- |
| `H_b`    | float | 30–60 s   | data file  | Base inactivity interval before a hint becomes eligible. |
| `H_m`    | float | 0–30 s    | data file  | Extra interval applied for mastery.                      |
| `M`      | float | 0.00–1.00 | calculated | Player mastery.                                          |
| `H_f`    | float | 5–15 s    | data file  | Interval reduction per failed attempt.                   |
| `F`      | int   | 0–3       | calculated | Consecutive failures, capped before evaluation.          |
| `H_min`  | float | 15–30 s   | data file  | Minimum hint interval.                                   |
| `H_max`  | float | 60–90 s   | data file  | Maximum hint interval.                                   |

**Output Range:** `H_min` to `H_max`; hints require inactivity and never interrupt an active player action or repeat the same hint consecutively.
**Example:** `H_b=45`, `H_m=20`, `M=0.5`, `H_f=10`, `F=2`, `H_min=15`, `H_max=75` gives `35 s`.

### Lesson Difficulty Curve

The `LessonDifficulty` formula is defined as:

`LessonDifficulty(n) = D_0` when `N = 1`; otherwise `clamp(D_0 + G × (n / (N - 1))^E, 0, 1)`

**Variables:**

| Variable | Type  | Range        | Source     | Description                                         |
| -------- | ----- | ------------ | ---------- | --------------------------------------------------- |
| `n`      | int   | 0–`N-1`      | calculated | Zero-based lesson position in a lab track.          |
| `N`      | int   | 1–50         | data file  | Number of lessons in the lab track.                 |
| `D_0`    | float | 0.00–0.40    | data file  | Starting difficulty.                                |
| `G`      | float | 0.00–`1-D_0` | data file  | Total difficulty growth.                            |
| `E`      | float | 0.50–2.00    | data file  | Curve exponent; above 1 delays the steepest growth. |

**Output Range:** 0.00–1.00; a one-lesson track returns `D_0` and cannot divide by zero.
**Example:** `n=4`, `N=9`, `D_0=0.2`, `G=0.7`, `E=1.5` gives approximately `0.447`.

### Retention Check Score

The `RetentionScore` formula is defined as:

`RetentionScore = min(100 × (W_a × A + W_p × P + W_s × S + W_e × E), SafetyCap)`

**Variables:**

| Variable    | Type  | Range     | Source     | Description                                          |
| ----------- | ----- | --------- | ---------- | ---------------------------------------------------- |
| `A`         | float | 0.00–1.00 | calculated | Concept-answer accuracy.                             |
| `P`         | float | 0.00–1.00 | calculated | Correct procedure and ordering.                      |
| `S`         | float | 0.00–1.00 | calculated | Safe identification and response.                    |
| `E`         | float | 0.00–1.00 | calculated | Explanation or observation interpretation.           |
| `W_a`       | float | 0.15–0.35 | data file  | Accuracy weight.                                     |
| `W_p`       | float | 0.20–0.40 | data file  | Procedure weight.                                    |
| `W_s`       | float | 0.25–0.50 | data file  | Safety weight.                                       |
| `W_e`       | float | 0.10–0.25 | data file  | Explanation weight.                                  |
| `SafetyCap` | float | 59 or 100 | calculated | 59 after a critical safety violation; otherwise 100. |

**Output Range:** 0–100; weights must total 1.00, the default pass threshold is 70, and a critical safety violation prevents a passing score.
**Example:** weights `0.25/0.30/0.35/0.10` with component scores `0.8/0.9/1.0/0.7` produces `89`; the same attempt with a critical safety violation is capped at `59`.

## Edge Cases

### Tutorial Skip States

- **If the player skips before any objective completes:** set `Skipped`, retain the attempt count, and award no completion, prerequisite credit, or XP.
- **If the player skips after partial progress:** preserve telemetry and highest stage for diagnostics, but restart attempt-local objectives on replay.
- **If the player requests to skip a safety-critical lesson:** require hazard acknowledgement; cancellation returns to `Active`, while confirmation sets `Skipped` without granting mastery.

### Mentor NPC Unavailability

- **If the assigned mentor is absent, incapacitated, or blocked by narrative state:** queue noncritical guidance until the mentor becomes available.
- **If immediate safety guidance is required while the mentor is unavailable:** use the lesson's approved remote/system fallback and preserve the assigned mentor identity in the lesson record.
- **If no approved fallback exists:** pause the tutorial before the hazardous interaction and offer Standalone Mode or safe exit.

### Tutorial Progress Desync

- **If local objective progress exceeds the persisted record:** reconcile to the last committed objective boundary and replay only the uncommitted step.
- **If duplicate completion or XP events arrive:** commit once by `LessonID` and award flag; all later events resolve without another reward.
- **If lesson content changes version after completion:** preserve completion, mark the revised retention check available, and require recertification only when its safety outcome changed.

### Standalone Mode Transitions

- **If Standalone Mode starts during integrated play:** serialize the return context before loading the isolated scenario and restore it on every exit path.
- **If the standalone scenario creates items, damage, injury, quest flags, or economy changes:** discard them on exit; persist only the tutorial record and eligible XP.
- **If the return context is no longer loadable:** return the player to the nearest valid safe hub and retain tutorial results.

### Interrupted Tutorials

- **If a pause, disconnect, crash, or application close interrupts a lesson:** persist the last objective boundary and resume in `Paused` with a recap.
- **If a cinematic, hazard response, or blocking dialogue begins:** suspend prompts immediately and resume only after the higher-priority state ends.
- **If lesson content becomes unavailable between interruption and resume:** return the lesson to `Available`, retain history, and explain that the attempt must restart.

### Accessibility Requirements

- **If timing accommodation is enabled:** remove timed failure and pacing penalties while keeping chemistry and safety outcomes unchanged.
- **If the player cannot use the lesson's default input or sensory channel:** provide remappable controls and an equivalent keyboard/gamepad alternative to hand tracking, plus text, icon, audio, and narration alternatives without color- or audio-only information.
- **If text scaling, subtitles, screen-reader output, reduced motion, or extended hint timing is enabled:** every tutorial prompt, mentor line, objective, and retention check must honor it; accommodations never reduce XP or mastery eligibility.

## Dependencies

- **Upstream (Depends on):**
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — executes live introductory chemical kinetics, stoichiometry, and thermal balance equations during lessons.
  - `Glassware Physics` (`design/gdd/glassware-physics.md`) — provides volumetric vessel manipulation, meniscus alignment, and pouring dynamics.
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — defines containment protocols, PPE usage verification, and incident response scenarios (fume hoods, eyewash stations).
- **Downstream (Depended on by):**
  - `Lab Types & Facilities` (`design/gdd/lab-types.md`) — hooks facility induction training and apprentice certification requirements.
  - `Skill Progression` (`design/gdd/skill-progression.md`) — awards foundational discipline experience points upon successful tutorial completion.
  - `Webcam Hand Tracking & Input` (`design/gdd/webcam-hand-tracking.md`) — provides gesture calibration and tactile practice drills during initial onboarding.

## Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `RetentionMasteryThreshold` | float64 | $70.0$ | $50.0 - 90.0$ | Minimum score percentage required to pass a tutorial retention check |
| `MentorIdlePromptDelaySec` | float64 | $15.0\text{ s}$ | $5.0 - 45.0\text{ s}$ | Time without player action before mentor offers contextual hints |
| `DemonstrationPlaybackSpeed` | float64 | $1.00$ | $0.50 - 2.00$ | Speed multiplier for mentor ghost-hand procedural demonstrations |
| `TutorialSafetyDamageDamping` | float64 | $0.20$ | $0.00 - 1.00$ | Damage reduction multiplier applied during guided training accidents |
| `MaxConsecutiveHintCount` | int32 | $3$ | $1 - 5$ | Number of progressive hints before mentor offers direct manual override |

## Acceptance Criteria

The following behaviors are intended for deterministic Unreal Automation Specs using profile, lesson, mentor, clock, and persistence test doubles.

### Tutorial Flow

1. **GIVEN** a lesson whose prerequisites are unmet, **WHEN** the profile is evaluated, **THEN** its state remains `Locked` and start is unavailable.
2. **GIVEN** a locked lesson whose final prerequisite becomes complete, **WHEN** progression is reevaluated, **THEN** its state changes once to `Available`.
3. **GIVEN** an available lesson and no active tutorial, **WHEN** the player accepts it, **THEN** it becomes `Active` and begins at Explain.
4. **GIVEN** an active lesson, **WHEN** the player completes its authored stages, **THEN** they occur in Explain, Demonstrate when present, Guided Practice, Independent Practice, Retention Check order.
5. **GIVEN** all objectives succeed and retention meets 70, **WHEN** completion is committed, **THEN** the lesson becomes `Completed`.
6. **GIVEN** all objectives succeed but retention is below 70, **WHEN** the check resolves, **THEN** the lesson returns to targeted Guided Practice and is not completed.
7. **GIVEN** an active lesson, **WHEN** a pause request is accepted, **THEN** its state becomes `Paused` at the last objective boundary.
8. **GIVEN** a paused lesson, **WHEN** the player resumes, **THEN** it becomes `Active` and presents a recap before the next uncommitted step.
9. **GIVEN** another tutorial is active, **WHEN** a second lesson is requested, **THEN** the second request queues and does not replace the active lesson.

### Standalone and Integrated Modes

10. **GIVEN** integrated world play, **WHEN** Standalone Mode starts, **THEN** the return context is persisted before the isolated scenario loads.
11. **GIVEN** a standalone scenario changes items, damage, injury, quests, and economy state, **WHEN** the scenario exits, **THEN** none of those changes appear in the restored world.
12. **GIVEN** a standalone lesson completes, **WHEN** integrated play resumes, **THEN** its shared `LessonID` is complete in both modes.
13. **GIVEN** the return context cannot load, **WHEN** standalone play exits, **THEN** the player reaches a valid safe hub with tutorial completion retained.
14. **GIVEN** a lesson completed in integrated mode, **WHEN** its standalone variant is replayed, **THEN** no second first-completion XP award occurs.

### Mentor Integration

15. **GIVEN** a player first enters a lab with an available introductory lesson, no active tutorial, and an available mentor, **WHEN** the context predicate becomes true, **THEN** that lab's mentor offers the lesson once.
16. **GIVEN** unfamiliar equipment and an eligible equipment lesson, **WHEN** the player selects the equipment, **THEN** the assigned mentor offers the contextual lesson after all trigger guards pass.
17. **GIVEN** the same objective has failed twice in one attempt, **WHEN** the second failure resolves, **THEN** the mentor offers targeted help without resetting successful objectives.
18. **GIVEN** the player declines a contextual offer, **WHEN** the unchanged context repeats before cooldown expiry, **THEN** no duplicate offer appears.
19. **GIVEN** a declined offer, **WHEN** the player explicitly asks the mentor for help, **THEN** the lesson may start without waiting for the offer cooldown.
20. **GIVEN** the mentor is unavailable for noncritical guidance, **WHEN** its trigger fires, **THEN** the offer queues without blocking play.
21. **GIVEN** immediate safety guidance and an unavailable mentor, **WHEN** an approved fallback exists, **THEN** fallback guidance appears and is attributed as remote/system delivery.
22. **GIVEN** immediate safety guidance and no approved fallback, **WHEN** the hazardous interaction is attempted, **THEN** the tutorial pauses before the hazard and offers Standalone Mode or safe exit.

### Completion, Skip, Replay, and Persistence

23. **GIVEN** an active skippable lesson, **WHEN** the player confirms skip, **THEN** it becomes `Skipped` with no XP, prerequisite credit, or completion timestamp.
24. **GIVEN** a safety-critical lesson, **WHEN** the player requests skip but rejects hazard acknowledgement, **THEN** the lesson remains `Active`.
25. **GIVEN** a skipped lesson, **WHEN** the player replays it, **THEN** attempt-local objectives restart while skip history and attempt count remain.
26. **GIVEN** a completed lesson, **WHEN** it is replayed and earns a higher retention score, **THEN** the best score updates while completion XP remains unchanged.
27. **GIVEN** two completion events for the same `LessonID`, **WHEN** both are processed, **THEN** exactly one XP award is committed.
28. **GIVEN** an interrupted lesson with a committed objective boundary, **WHEN** the profile reloads, **THEN** it resumes `Paused` from that boundary rather than from transient progress.
29. **GIVEN** a completed lesson receives a content version update without changed safety outcomes, **WHEN** the profile loads, **THEN** completion remains and the revised retention check is optional.
30. **GIVEN** a completed lesson receives a content version update with changed safety outcomes, **WHEN** the profile loads, **THEN** completion history remains and recertification is explicitly required.

### Formula Verification

31. **GIVEN** a first completion using `B=60`, `W_d=0.5`, `D=0.6`, `W_r=0.2`, and `R=0.8`, **WHEN** XP is calculated, **THEN** `TutorialCompletionXP` equals 90.
32. **GIVEN** the same lesson is replayed, **WHEN** XP is calculated, **THEN** the awarded XP equals 0 regardless of score.
33. **GIVEN** `B_t=30`, `D=0.6`, `M=0.5`, `P_min=10`, and `P_max=75`, **WHEN** pacing is calculated, **THEN** `StepPacingSeconds` equals 33.15 within floating-point tolerance.
34. **GIVEN** a calculated pacing value below `P_min`, **WHEN** pacing is evaluated, **THEN** the output equals `P_min`.
35. **GIVEN** `H_b=45`, `H_m=20`, `M=0.5`, `H_f=10`, `F=2`, `H_min=15`, and `H_max=75`, **WHEN** hint frequency is calculated, **THEN** `HintIntervalSeconds` equals 35.
36. **GIVEN** an active player action before a hint interval expires, **WHEN** the hint scheduler evaluates, **THEN** no hint interrupts the action.
37. **GIVEN** a one-lesson track with `D_0=0.2`, **WHEN** lesson difficulty is evaluated, **THEN** the result is 0.2 without division by zero.
38. **GIVEN** `n=4`, `N=9`, `D_0=0.2`, `G=0.7`, and `E=1.5`, **WHEN** difficulty is calculated, **THEN** the result is approximately 0.447 within tolerance.
39. **GIVEN** retention weights that do not total 1.00, **WHEN** lesson data is validated, **THEN** validation fails with the lesson and weight total identified.
40. **GIVEN** component scores `0.8/0.9/1.0/0.7` and weights `0.25/0.30/0.35/0.10`, **WHEN** retention is calculated without a critical violation, **THEN** the score equals 89.
41. **GIVEN** a raw retention score above 70 and a critical safety violation, **WHEN** retention is calculated, **THEN** the score is capped at 59 and cannot pass.

### Edge Cases and Accessibility

42. **GIVEN** local progress beyond the last committed objective, **WHEN** a desync reconciliation occurs, **THEN** progress returns to that boundary and only the uncommitted step replays.
43. **GIVEN** a cinematic or hazard response starts during an active tutorial, **WHEN** priority changes, **THEN** prompts suspend immediately and resume only after the blocking state ends.
44. **GIVEN** timing accommodation is enabled, **WHEN** the player exceeds `StepPacingSeconds`, **THEN** no failure, XP reduction, or mastery penalty is applied.
45. **GIVEN** hand tracking is unavailable, **WHEN** a manipulation lesson starts, **THEN** an equivalent remappable keyboard or gamepad path can complete every required objective.
46. **GIVEN** a prompt communicates state by color or audio, **WHEN** accessibility validation runs, **THEN** a text/icon or narration/subtitle equivalent is also present.
47. **GIVEN** text scaling, subtitles, screen-reader output, or reduced motion is enabled, **WHEN** tutorial UI and mentor guidance appear, **THEN** all prompts, objectives, and retention content honor the active settings.
48. **GIVEN** two players complete identical outcomes using default and accommodated interactions, **WHEN** completion and XP are evaluated, **THEN** both receive identical mastery eligibility and formula inputs.
