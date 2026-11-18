# Lab Types

> **Status:** Draft
> **Last Updated:** 2026-11-17
> **Implements Pillars:** Scientific authenticity, discovery, mastery, recoverable failure

## Summary

Lab Types defines the 14 discipline credentials and their physical facilities across Labcraft’s six regions. Players discover facilities, satisfy prerequisite disciplines, commission the required workspace and instruments, and complete discipline-specific safety induction before a lab becomes operational. Unlock knowledge is global; access, contamination, configuration, and streaming state belong to each facility. Creative Mode starts with every credential and facility unlocked while retaining realistic reaction and equipment behavior.

> **Quick reference** — Layer: `Foundation` · Priority: `MVP` · Key dependencies: `Reaction Engine`, `Analytical Instruments`, `Inventory and Equipment`, `Open World`

## Overview

The system comprises **clandestine** chemistry for improvised synthesis, **genetics** for DNA manipulation, **radiochemistry** for radioactive tracers, **nuclear physics** for beam and detector experiments, **analysis** for general chemical identification, **NMR spectroscopy** for molecular structure elucidation, **pharmacology** for compound–biology response, **forensics** for evidence examination, **environmental** chemistry for air/water/soil monitoring, **materials science** for structure–property testing, **food and flavor** chemistry for composition and sensory analysis, **petrochemistry** for hydrocarbon characterization, **cosmetic chemistry** for formulation and stability, and **chemical biology** for chemical control of biological systems. Their distinct workspaces, instrument sets, safety protocols, and research paths are distributed across `University District`, `Industrial Park`, `Underground Network`, `Research Campus`, `Environmental Zone`, and `Cosmetic Valley`; region transitions stream seamlessly without discarding lab, sample, instrument, or research state.

## Player Fantasy

- **Immersion:** Enter a region, locate its specialist facility, pass its safety boundary, and work in a space whose layout, hazards, tools, and procedures identify the discipline before any label does.
- **Understanding:** Learn why each discipline needs different preparation, instruments, controls, and evidence standards; transfer valid knowledge between labs without treating their procedures as interchangeable.
- **Mastery:** Commission every lab, operate its signature instrument set correctly, resolve cross-discipline research, and become a traveling chemist capable of selecting the right facility for any problem.
- **Bartle alignment — Explorer:** Discovery leads progression: new regions reveal facilities, mentors, instruments, and research possibilities before optimization or completion becomes the focus.

## Detailed Rules

1. A **lab type** is a global discipline definition. A **facility** is a physical instance of that type in one region.
2. Every lab type follows `Hidden → Discovered → Eligible → Operational`. An operational facility may enter `Suspended` and return to `Operational` after remediation.
3. A facility becomes **Discovered** when the player enters its discovery volume or receives its verified location lead. Discovery alone grants no operating access.
4. A discovered lab becomes **Eligible** when every prerequisite lab credential and its authorization trigger are complete.
5. A facility becomes **Operational** only when its workspace passes inspection, every required instrument capability is installed and configured, and its safety induction is complete.
6. The first operational facility of a type grants its global credential. Other facilities of that type grant regional access only.
7. Losing facility access, calibration, or safety clearance suspends that facility but never removes the global credential.
8. Required instrument capabilities are exact tags. A different instrument satisfies a requirement only when its definition declares the required equivalence tag.
9. Optional instruments expand available procedures but never block commissioning.
10. One instrument may satisfy multiple capability tags, but it cannot serve simultaneous procedures unless explicitly rated for parallel operation.
11. Facility state, contamination, samples, instrument configuration, and active research persist independently of region streaming.
12. Creative Mode sets every credential and facility to `Operational`, bypasses access and regulatory blocks, and changes safety enforcement to advisory; realistic reaction, contamination, and equipment physics remain active.
13. All definitions below are data-driven; adding or changing availability, prerequisites, workspace tags, safety rules, or instrument tags requires no hardcoded gameplay branch.

| Lab type | Regions | Prerequisite / authorization | Workspace and safety requirement | Required instrument set |
|---|---|---|---|---|
| `analysis` | University District; Industrial Park; Research Campus; Environmental Zone; Cosmetic Valley | None; complete introductory analytical induction | General sample-preparation room; sample identity, solvent segregation, waste routing, and instrument interlocks | Analytical balance, HPLC/UHPLC, GC-MS, FTIR, UV-Vis |
| `clandestine` | Underground Network | `analysis`; obtain an Underground facility lead | Concealed ventilated wet lab; chemical hygiene, pressure/heat control, fire response, controlled waste | Fume hood, hotplate-stirrer, vacuum manifold, GC-MS, FTIR |
| `genetics` | Research Campus; University District | `analysis`; complete genetics mentor authorization | Separated pre-PCR, post-PCR, and culture zones; aseptic technique, biohazard containment, decontamination | Biosafety cabinet, gradient PCR, real-time PCR, centrifuge, electrophoresis, NGS library preparation |
| `radiochemistry` | Research Campus; Industrial Park | `analysis`; earn radiological-work authorization | Shielded hot-cell boundary; ALARA workflow, dosimetry, contamination surveys, controlled radioactive waste | Hot cell, survey meter, gamma spectrometer, liquid scintillation counter, radio-HPLC |
| `nuclear_physics` | Research Campus | `radiochemistry` and `materials_science`; complete beamline authorization | Interlocked exclusion bay; beam-off verification, radiation boundary, detector high-voltage procedure | Simulated beamline, particle detector array, gamma detector, dosimetry, data-acquisition console |
| `nmr_spectroscopy` | University District; Research Campus | `analysis`; complete magnet-room induction | RF-controlled magnet room with clear quench route; ferromagnetic screening, magnet exclusion, cryogen response | NMR magnet/console, multinuclear probe, autosampler, variable-temperature controller, 1D/2D acquisition |
| `pharmacology` | Research Campus; University District | `analysis` and `nmr_spectroscopy`; complete pharmacology authorization | Separated chemistry and cell-assay areas; biosafety, dosing traceability, sharps and exposure control | Biosafety cabinet, incubator, plate reader, LC-MS/MS, HTS workstation |
| `forensics` | University District | `analysis`; receive forensic evidence authorization | Secured evidence intake with separated trace and biological rooms; chain of custody, contamination control, biohazard handling | GC-MS, FTIR/Raman, comparison microscope, PCR, analytical balance |
| `environmental` | Environmental Zone; Industrial Park | `analysis`; complete field-sampling certification | Dirty receiving separated from clean analysis; sample preservation, field hazard, decontamination | ICP-MS or ICP-OES, ion chromatography, GC-MS, TOC analyzer, field meters |
| `materials_science` | Industrial Park; Research Campus | `analysis`; complete materials workshop induction | High-temperature and mechanical-preparation bay; heat, pressure, nanoparticle dust, and machine guarding | XRD, SEM, DSC/TGA, DMA, AFM |
| `food_flavor` | Cosmetic Valley; University District | `analysis`; complete food-safe laboratory induction | Food-grade preparation and sensory area separated from solvent work; allergen, ingestion, and sensory-exposure controls | Headspace sampler, GC-MS, HPLC, refractometer, sensory booth |
| `petrochemistry` | Industrial Park | `analysis` and `materials_science`; obtain industrial process clearance | Explosion-rated hydrocarbon bay; ignition control, VOC containment, pressure and spill response | GC×GC, simulated-distillation GC, FTIR, viscometer, flash-point analyzer |
| `cosmetic_chemistry` | Cosmetic Valley | `analysis` and `food_flavor`; complete formulation authorization | Hygienic formulation room with stability and microbial areas; GMP hygiene, allergen segregation, challenge-test containment | Rheometer, pH meter, particle analyzer, stability chamber, HPLC |
| `chemical_biology` | Research Campus | `genetics` and `pharmacology`; complete dual-discipline authorization | Separated synthesis, protein, and live-cell zones; combined chemical/biological containment and decontamination | LC-MS/HRMS, FPLC, plate reader, confocal microscope, flow cytometer |

## Formulas

### Facility Commissioning Readiness Index ($R_{comm}$)
$$R_{comm} = 0.40 \cdot C_{safety} + 0.30 \cdot C_{inst} + 0.20 \cdot C_{vent} + 0.10 \cdot C_{admin}$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $R_{comm}$ | float64 | $0.0 - 1.0$ | Calculated | Overall commissioning readiness score (threshold $\ge 0.85$ to operate) |
| $C_{safety}$ | float64 | $0.0 - 1.0$ | Inspection | Safety protocol compliance (eyewashes, showers, spill kits) |
| $C_{inst}$ | float64 | $0.0 - 1.0$ | Calibration | Instrument installation and baseline calibration completion |
| $C_{vent}$ | float64 | $0.0 - 1.0$ | Engineering | Ventilation and fume hood face-velocity certification ($0.5\text{ m/s}$) |
| $C_{admin}$ | float64 | $0.0 - 1.0$ | Credentials | Administrative licensing and regulatory permits filed |

### Daily Facility Operating Overhead ($O_{daily}$)
$$O_{daily} = O_{base} \cdot T_{tier}^{1.2} \cdot (1.0 + 0.15 \cdot N_{hazmat})$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $O_{daily}$ | float64 | $\$50 - \$25,000$ | Economy Model | Daily recurring maintenance and utility cost |
| $O_{base}$ | float64 | $\$50 - \$2,000$ | Facility Config | Base facility daily footprint cost |
| $T_{tier}$ | int32 | $1 - 5$ | Progression | Operational tier of facility equipment |
| $N_{hazmat}$ | int32 | $0 - 10$ | Active Reagents | Number of active Category 3+ hazardous materials stored |

### Cross-Lab Contamination Transfer Risk ($P_{contam}$)
$$P_{contam} = \text{clamp}\left(\frac{\text{ToxicityTier}_{source} - \text{CleanlinessLevel}_{dest}}{5.0}, 0.0, 1.0\right)$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $P_{contam}$ | float64 | $0.0 - 1.0$ | Calculated | Probability of sample or surface contamination on equipment transfer |
| $\text{ToxicityTier}_{source}$ | int32 | $0 - 5$ | Source Lab | Hazard rating of originating facility |
| $\text{CleanlinessLevel}_{dest}$ | int32 | $0 - 5$ | Destination Lab | ISO cleanroom or cleanliness classification of target lab |

## Edge Cases

- **Lab contamination between types:** If an instrument, sample, or portable tool crosses into a facility with an incompatible contamination class, quarantine it and block dependent procedures until the required decontamination check passes; never transfer contamination silently.
- **Duplicate lab unlock:** If the player qualifies at a second facility of an already credentialed type, retain the existing credential and grant only the new facility access; do not repeat credential rewards or prerequisite events.
- **Region streaming failure:** If destination streaming fails before source unload, cancel the crossing and keep the player in the loaded source region. If the source is already partially unloaded, restore the player at the last safe-house checkpoint and reload persisted lab and research state.
- **Instrument misconfiguration:** If any required capability is absent, uncalibrated, incompatible, or configured outside the selected procedure’s valid profile, block only that procedure and list every failed validation; do not substitute or auto-correct silently.
- **Safety protocol violation:** If a blocking violation exists before a procedure, prevent its start. If a critical violation occurs during operation, trigger emergency shutdown, mark the facility `Suspended`, preserve the save, and provide a recoverable remediation task.
- **Cross-lab research conflict:** If two projects attempt to consume the same sample or reserve the same unique instrument, preserve the first confirmed reservation and queue the other project; require explicit player confirmation before splitting or consuming shared material.

## Dependencies

- **Upstream (Depends on):**
  - `Open World` (`design/gdd/open-world.md`) — region boundaries, facility coordinates, discovery volumes, and World Partition streaming.
  - `Analytical Instruments` (`design/gdd/analytical-instruments.md`) — instrument archetype definitions, capability tags, and equivalence rules for commissioning.
- **Downstream (Depended on by):**
  - `Skill Progression` (`design/gdd/skill-progression.md`) — 14 discipline skill trees correspond 1:1 to lab types; commissioning grants credential gates.
  - `Storyline & Quests` (`design/gdd/storyline-quests.md`) — 14 narrative storylines with mentor/rival/regulator triads per lab type.
  - `Inventory System` (`design/gdd/inventory-system.md`) — facility storage profiles and cross-lab transfer rules.
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — environmental parameters, fume-hood interlocks, and specialized reactor capabilities.

## Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `CommissioningThreshold` | float64 | $0.85$ | $0.70 - 0.95$ | Overall readiness index required to commission a new facility |
| `DailyMaintenanceDecayRate` | float64 | $0.02\text{ day}^{-1}$ | $0.005 - 0.05\text{ day}^{-1}$| Rate at which unmaintained lab facilities lose operational readiness |
| `FumeHoodFaceVelocityMPerSec`| float64 | $0.50\text{ m/s}$ | $0.30 - 0.80\text{ m/s}$ | Standard face velocity required for toxic synthesis containment |
| `ContaminationQuarantineHours`| float64 | $12.0\text{ h}$ | $2.0 - 48.0\text{ h}$ | Required decontamination cycle time for flagged cross-lab apparatus |
| `FacilitySuspensionGracePeriod`| float64 | $48.0\text{ h}$ | $12.0 - 168.0\text{ h}$| Time granted to remediate regulatory violations before permanent lock |

## Acceptance Criteria

1. `Labcraft.LabTypes.Unlock.Discovery` — **GIVEN** a hidden facility, **WHEN** the player enters its discovery volume, **THEN** its state becomes `Discovered` and no credential is granted.
2. `Labcraft.LabTypes.Unlock.Lead` — **GIVEN** a hidden facility, **WHEN** its verified location lead is awarded, **THEN** the same facility becomes `Discovered`.
3. `Labcraft.LabTypes.Unlock.MissingPrerequisite` — **GIVEN** a discovered facility with an unmet prerequisite, **WHEN** eligibility is evaluated, **THEN** it remains `Discovered` and names the missing credential.
4. `Labcraft.LabTypes.Unlock.Eligible` — **GIVEN** all prerequisites and authorization are complete, **WHEN** eligibility is evaluated, **THEN** the facility becomes `Eligible`.
5. `Labcraft.LabTypes.Unlock.WorkspaceFailure` — **GIVEN** an eligible facility with a failed workspace inspection, **WHEN** commissioning is requested, **THEN** it does not become `Operational`.
6. `Labcraft.LabTypes.Unlock.SafetyFailure` — **GIVEN** an eligible facility without completed safety induction, **WHEN** commissioning is requested, **THEN** it does not become `Operational`.
7. `Labcraft.LabTypes.Unlock.Success` — **GIVEN** an eligible facility with valid workspace, instruments, and safety induction, **WHEN** commissioning completes, **THEN** it becomes `Operational` and grants its credential once.
8. `Labcraft.LabTypes.Unlock.SuspendRestore` — **GIVEN** an operational facility, **WHEN** a critical safety violation is remediated, **THEN** it transitions `Operational → Suspended → Operational` without removing its credential.
9. `Labcraft.LabTypes.Unlock.Duplicate` — **GIVEN** an existing credential, **WHEN** a second facility of that type becomes operational, **THEN** regional access is added and credential rewards are not repeated.
10. `Labcraft.LabTypes.Unlock.CreativeMode` — **GIVEN** a new Creative Mode save, **WHEN** lab state initializes, **THEN** all 14 credentials and every configured facility are operational.
11. `Labcraft.LabTypes.Region.ValidAvailability` — **GIVEN** each configured lab-region pair in the table, **WHEN** regional definitions load, **THEN** exactly one discoverable facility definition exists for that pair.
12. `Labcraft.LabTypes.Region.InvalidAvailability` — **GIVEN** a lab-region pair absent from the table, **WHEN** regional definitions load, **THEN** no facility is generated for that pair.
13. `Labcraft.LabTypes.Region.Coverage` — **GIVEN** the complete facility dataset, **WHEN** its region keys are enumerated, **THEN** all six configured regions are represented and no unknown region key exists.
14. `Labcraft.LabTypes.Region.CredentialPersistence` — **GIVEN** a credential earned in one region, **WHEN** the player enters another region containing that lab type, **THEN** the credential remains valid while local facility access remains independently enforced.
15. `Labcraft.LabTypes.Prerequisite.Analysis` — **GIVEN** the `analysis` introduction is complete, **WHEN** eligibility is checked, **THEN** no lab credential prerequisite is required.
16. `Labcraft.LabTypes.Prerequisite.NuclearPhysics` — **GIVEN** only one of `radiochemistry` or `materials_science` is credentialed, **WHEN** nuclear-physics eligibility is checked, **THEN** it remains locked and identifies the other prerequisite.
17. `Labcraft.LabTypes.Prerequisite.Pharmacology` — **GIVEN** `analysis` and `nmr_spectroscopy` credentials, **WHEN** pharmacology authorization completes, **THEN** pharmacology becomes eligible.
18. `Labcraft.LabTypes.Prerequisite.Petrochemistry` — **GIVEN** `analysis` without `materials_science`, **WHEN** petrochemistry eligibility is checked, **THEN** eligibility fails specifically on `materials_science`.
19. `Labcraft.LabTypes.Prerequisite.ChemicalBiology` — **GIVEN** both `genetics` and `pharmacology` credentials, **WHEN** chemical-biology authorization completes, **THEN** chemical biology becomes eligible.
20. `Labcraft.LabTypes.Instruments.AllDefinitions` — **GIVEN** the 14 lab definitions, **WHEN** required instrument sets are enumerated, **THEN** every lab has a non-empty, distinct required capability set matching its table row.
21. `Labcraft.LabTypes.Instruments.MissingRequired` — **GIVEN** any lab with one required capability absent, **WHEN** commissioning runs, **THEN** it fails and reports that exact capability.
22. `Labcraft.LabTypes.Instruments.OptionalAbsent` — **GIVEN** all required capabilities and no optional instruments, **WHEN** commissioning runs, **THEN** instrument validation passes.
23. `Labcraft.LabTypes.Instruments.EquivalentTag` — **GIVEN** a substitute instrument carrying the required equivalence tag, **WHEN** validation runs, **THEN** the capability is satisfied.
24. `Labcraft.LabTypes.Instruments.InvalidSubstitute` — **GIVEN** a substitute without the required equivalence tag, **WHEN** validation runs, **THEN** the capability remains unsatisfied.
25. `Labcraft.LabTypes.Instruments.Misconfigured` — **GIVEN** an installed required instrument with an invalid configuration profile, **WHEN** a dependent procedure starts, **THEN** only that procedure is blocked and every failed setting is reported.
26. `Labcraft.LabTypes.Instruments.Reservation` — **GIVEN** a unique instrument reserved by one active project, **WHEN** another project requests it, **THEN** the second project is queued without interrupting the first.
27. `Labcraft.LabTypes.Streaming.SeamlessTransition` — **GIVEN** an active research project in the source region, **WHEN** the player crosses into a successfully streamed destination, **THEN** player control continues and the research project retains identical state.
28. `Labcraft.LabTypes.Streaming.FacilityPersistence` — **GIVEN** configured instruments, samples, and contamination in a facility, **WHEN** its region unloads and reloads, **THEN** all persisted values are restored exactly once.
29. `Labcraft.LabTypes.Streaming.PreUnloadFailure` — **GIVEN** destination streaming fails before source unload, **WHEN** the crossing timeout is reached, **THEN** the source remains loaded and the player does not cross.
30. `Labcraft.LabTypes.Streaming.PartialUnloadFailure` — **GIVEN** streaming fails after source unload begins, **WHEN** recovery executes, **THEN** the player returns to the last safe house and persisted lab state is restored.
31. `Labcraft.LabTypes.Streaming.RepeatedBoundary` — **GIVEN** rapid repeated movement across a region boundary, **WHEN** streaming requests coalesce, **THEN** no facility, credential, sample, or research task is duplicated.
32. `Labcraft.LabTypes.Streaming.LockedDestination` — **GIVEN** a successfully streamed region containing an ineligible facility, **WHEN** the player reaches that facility, **THEN** the region remains usable while the facility remains locked.
33. `Labcraft.LabTypes.Edge.Contamination` — **GIVEN** incompatible contamination on transferred equipment, **WHEN** it enters another lab, **THEN** it is quarantined and dependent procedures remain blocked until decontamination passes.
34. `Labcraft.LabTypes.Edge.CriticalSafety` — **GIVEN** an operating procedure, **WHEN** a critical safety violation occurs, **THEN** emergency shutdown runs, the facility becomes `Suspended`, and the save remains recoverable.
35. `Labcraft.LabTypes.Edge.SharedSampleConflict` — **GIVEN** two projects reference the same consumable sample, **WHEN** both attempt consumption, **THEN** only the first confirmed reservation proceeds and the second awaits explicit player action.