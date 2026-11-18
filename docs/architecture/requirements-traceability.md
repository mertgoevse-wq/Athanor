# Architecture Traceability Index
Last Updated: 2026-11-18
Engine: Unreal Engine 5.4 (target) / 5.8 (reference)

## Coverage Summary
- Total requirements: 130
- Covered: 12 (9.2%)
- Partial: 0
- Gaps: 118 (90.8%)

## Full Matrix

| TR-ID | GDD | Requirement | ADR | Story | Test File | Status |
|-------|-----|-------------|-----|-------|-----------|--------|
| TR-reaction-001 | reaction-engine.md | §3.1 Hybrid Kinetic Solvers (Stiff ODE CVODE, LSODA, Gillespie SSA) | ADR-0001 | — | — | NO STORY |
| TR-reaction-002 | reaction-engine.md | §3.2 Fixed 100 Hz Substepping Rate | ADR-0001 | — | — | NO STORY |
| TR-reaction-003 | reaction-engine.md | §8.1 Mass Conservation Tolerance (< 10⁻⁶) | ADR-0001 | — | — | NO STORY |
| TR-reaction-004 | reaction-engine.md | §3.2 Thermodynamic & Activity Models (Van 't Hoff, Debye-Hückel, Pitzer, UNIFAC-Dortmund VLE) | — | — | — | ❌ NO ADR |
| TR-reaction-005 | reaction-engine.md | §3.3 3-Node Thermal Model (Fluid, Glass In/Out, Environment) | — | — | — | ❌ NO ADR |
| TR-reaction-006 | reaction-engine.md | §3.4 Reaction Quality & Skill Rewards | — | — | — | ❌ NO ADR |
| TR-reaction-007 | reaction-engine.md | §3.5 AI Bridge & Prediction Fallback Hierarchy | — | — | — | ❌ NO ADR |
| TR-reaction-008 | reaction-engine.md | §3.6 GPU Compute Acceleration & Determinism | — | — | — | ❌ NO ADR |
| TR-reaction-009 | reaction-engine.md | §3.7 250,000+ Chemical Substance Database Architecture | — | — | — | ❌ NO ADR |
| TR-reaction-010 | reaction-engine.md | §3.8 Unscripted Sandbox Reactivity Engine | — | — | — | ❌ NO ADR |
| TR-glassware-001 | glassware-physics.md | §2.1 ASTM Ground-Glass Joint DAG | ADR-0002 | — | — | NO STORY |
| TR-glassware-002 | glassware-physics.md | §2.2 Torricelli Outflow & Dynamic Spill | ADR-0002 | — | — | NO STORY |
| TR-glassware-003 | glassware-physics.md | §2.3 Center-of-Mass Terrain Placement | ADR-0002 | — | — | NO STORY |
| TR-glassware-004 | glassware-physics.md | §3.1 Photorealistic Borosilicate 3.3 Optics (Cauchy dispersion, Fresnel) | ADR-0004 | — | — | NO STORY |
| TR-glassware-005 | glassware-physics.md | §3.2 Young-Dupré Meniscus Shading | ADR-0004 | — | — | NO STORY |
| TR-glassware-006 | glassware-physics.md | §3.3 Frosted Joint Scattering (Beckmann α=0.28) | ADR-0004 | — | — | NO STORY |
| TR-inventory-001 | inventory-system.md | §1.2 Equipment Slots vs Chemical Mass | ADR-0003 | — | — | NO STORY |
| TR-inventory-002 | inventory-system.md | §2.1 Two-Phase Reaction Reservation | ADR-0003 | — | — | NO STORY |
| TR-inventory-003 | inventory-system.md | §3.1 Thermal Expansion & Density Bounds | ADR-0003 | — | — | NO STORY |
| TR-inventory-004 | inventory-system.md | §1.1 Capacity and Slots (10–40 discrete slots) | — | — | — | ❌ NO ADR |
| TR-inventory-005 | inventory-system.md | §1.3 Stacking rules for equipment and chemicals | — | — | — | ❌ NO ADR |
| TR-inventory-006 | inventory-system.md | §1.4 Equipment States (integrity, contamination, durability) | — | — | — | ❌ NO ADR |
| TR-inventory-007 | inventory-system.md | §1.5 Reaction-Engine Integration | — | — | — | ❌ NO ADR |
| TR-inventory-008 | inventory-system.md | §1.6 Transfer and Auto-Discard policies | — | — | — | ❌ NO ADR |
| TR-inventory-009 | inventory-system.md | §1.7 Persistence and cross-lab transfer | — | — | — | ❌ NO ADR |
| TR-world-001 | world-chemistry.md | §1.1 Pool Model for Spills | — | — | — | ❌ NO ADR |
| TR-world-002 | world-chemistry.md | §1.2 Evaporation Model | — | — | — | ❌ NO ADR |
| TR-world-003 | world-chemistry.md | §1.3 Runoff & Transport Model | — | — | — | ❌ NO ADR |
| TR-world-004 | world-chemistry.md | §1.4 Corrosion Model | — | — | — | ❌ NO ADR |
| TR-world-005 | world-chemistry.md | §1.5 Oxidation Class | — | — | — | ❌ NO ADR |
| TR-world-006 | world-chemistry.md | §1.6 Fire Model | — | — | — | ❌ NO ADR |
| TR-world-007 | world-chemistry.md | §1.7 Conductivity Model | — | — | — | ❌ NO ADR |
| TR-world-008 | world-chemistry.md | §1.8 Exposure Model | — | — | — | ❌ NO ADR |
| TR-world-009 | world-chemistry.md | §1.9 Injury Track | — | — | — | ❌ NO ADR |
| TR-world-010 | world-chemistry.md | §1.10 Damage Model | — | — | — | ❌ NO ADR |
| TR-labtype-001 | lab-types.md | §1.1 Unlock Discovery | — | — | — | ❌ NO ADR |
| TR-labtype-002 | lab-types.md | §1.2 Regional Availability | — | — | — | ❌ NO ADR |
| TR-labtype-003 | lab-types.md | §1.3 Prerequisite Analysis | — | — | — | ❌ NO ADR |
| TR-labtype-004 | lab-types.md | §1.4 Credential Persistence | — | — | — | ❌ NO ADR |
| TR-labtype-005 | lab-types.md | §1.5 Facility Commissioning Readiness Index (R_comm formula) | — | — | — | ❌ NO ADR |
| TR-labtype-006 | lab-types.md | §1.6 Daily Facility Operating Overhead (O_daily formula) | — | — | — | ❌ NO ADR |
| TR-labtype-007 | lab-types.md | §1.7 Cross-Lab Contamination Transfer Risk (P_contam formula) | — | — | — | ❌ NO ADR |
| TR-analytical-001 | analytical-instruments.md | §1.1 NMR 1H Basic Acquisition | — | — | — | ❌ NO ADR |
| TR-analytical-002 | analytical-instruments.md | §1.2 MassSpec GC-MS Fragmentation | — | — | — | ❌ NO ADR |
| TR-analytical-003 | analytical-instruments.md | §1.3 HRMS Accurate Mass | — | — | — | ❌ NO ADR |
| TR-analytical-004 | analytical-instruments.md | §1.4 UHPLC Retention Time | — | — | — | ❌ NO ADR |
| TR-analytical-005 | analytical-instruments.md | §1.5 XRD Phase ID | — | — | — | ❌ NO ADR |
| TR-analytical-006 | analytical-instruments.md | §1.6 SEM Morphology | — | — | — | ❌ NO ADR |
| TR-analytical-007 | analytical-instruments.md | §1.7 XPS Binding Energy | — | — | — | ❌ NO ADR |
| TR-analytical-008 | analytical-instruments.md | §1.8 DLS Size | — | — | — | ❌ NO ADR |
| TR-analytical-009 | analytical-instruments.md | §2.1 Instrument State Machine (idle → calibrating → running → error) | — | — | — | ❌ NO ADR |
| TR-analytical-010 | analytical-instruments.md | §2.2 Calibration drift detection | — | — | — | ❌ NO ADR |
| TR-analytical-011 | analytical-instruments.md | §2.3 Sample preparation validation | — | — | — | ❌ NO ADR |
| TR-analytical-012 | analytical-instruments.md | §2.4 Data output formats (JCAMP-DX, mzML, etc.) | — | — | — | ❌ NO ADR |
| TR-analytical-013 | analytical-instruments.md | §2.5 Cross-lab access controls | — | — | — | ❌ NO ADR |
| TR-analytical-014 | analytical-instruments.md | §2.6 Skill integration and maintenance | — | — | — | ❌ NO ADR |
| TR-skill-001 | skill-progression.md | §1.1 Novice Tier XP | — | — | — | ❌ NO ADR |
| TR-skill-002 | skill-progression.md | §1.2 Tier Advancement | — | — | — | ❌ NO ADR |
| TR-skill-003 | skill-progression.md | §1.3 Skill Effect Application | — | — | — | ❌ NO ADR |
| TR-skill-004 | skill-progression.md | §1.4 Cooldown Enforcement | — | — | — | ❌ NO ADR |
| TR-skill-005 | skill-progression.md | §1.5 Skill Trees (14 × 5 tiers) | — | — | — | ❌ NO ADR |
| TR-skill-006 | skill-progression.md | §1.6 XP Sources and Weights formula | — | — | — | ❌ NO ADR |
| TR-skill-007 | skill-progression.md | §1.7 Tier-based Unlocks | — | — | — | ❌ NO ADR |
| TR-skill-008 | skill-progression.md | §1.8 Skill Points and Reallocation | — | — | — | ❌ NO ADR |
| TR-creative-001 | creative-mode.md | §1.1 God Mode Sandbox | — | — | — | ❌ NO ADR |
| TR-creative-002 | creative-mode.md | §1.2 Infinite Resources | — | — | — | ❌ NO ADR |
| TR-creative-003 | creative-mode.md | §3.1 Initial State & Global Unlock (all 14 labs operational) | — | — | — | ❌ NO ADR |
| TR-creative-004 | creative-mode.md | §3.3 Physics & Simulation Integrity (unmodified reaction kinetics) | — | — | — | ❌ NO ADR |
| TR-character-001 | character-customization.md | §1.1 Attribute Scaling (6 core attributes 1–99) | — | — | — | ❌ NO ADR |
| TR-character-002 | character-customization.md | §1.2 Dexterity Scaling (finger-fitness tremor damping) | — | — | — | ❌ NO ADR |
| TR-character-003 | character-customization.md | §3.1 Clandestine Skills (Theft, Lockpicking, Safe-cracking) | — | — | — | ❌ NO ADR |
| TR-character-004 | character-customization.md | §3.2 RuneScape-style Equipment & Inventory Progression (5 tiers) | — | — | — | ❌ NO ADR |
| TR-character-005 | character-customization.md | §3.3 Honour & Reputation Network (Academic vs Underground) | — | — | — | ❌ NO ADR |
| TR-character-006 | character-customization.md | §3.4 Creature Summoning & Alchemical Awakening | — | — | — | ❌ NO ADR |
| TR-safety-001 | safety-accidents.md | §1.1 Contamination Three Categories (chemical, biological, radiological) | — | — | — | ❌ NO ADR |
| TR-safety-002 | safety-accidents.md | §1.2 Injury All Types (thermal, chemical, inhalation, eye, laceration, systemic) | — | — | — | ❌ NO ADR |
| TR-safety-003 | safety-accidents.md | §1.3 Facility All Types (equipment, hood, floor, fire, pressure vessel) | — | — | — | ❌ NO ADR |
| TR-safety-004 | safety-accidents.md | §1.4 Recovery No Game Over (treatment, hospitalisation, scar penalty) | — | — | — | ❌ NO ADR |
| TR-safety-005 | safety-accidents.md | §1.5 Formula Event Rate | — | — | — | ❌ NO ADR |
| TR-safety-006 | safety-accidents.md | §1.6 PPE Multiplicative Stack | — | — | — | ❌ NO ADR |
| TR-safety-007 | safety-accidents.md | §1.7 Formula Prior Severity | — | — | — | ❌ NO ADR |
| TR-safety-008 | safety-accidents.md | §1.8 Formula Event Duration | — | — | — | ❌ NO ADR |
| TR-safety-009 | safety-accidents.md | §3.1 Independent State Tracks (contamination, injury, facility) | — | — | — | ❌ NO ADR |
| TR-safety-010 | safety-accidents.md | §3.2 Safety Event Resolution Order | — | — | — | ❌ NO ADR |
| TR-safety-011 | safety-accidents.md | §3.3 Contamination tracking per carrier/zone/species | — | — | — | ❌ NO ADR |
| TR-safety-012 | safety-accidents.md | §3.4 Species-Specific Chemical Exposure | — | — | — | ❌ NO ADR |
| TR-safety-013 | safety-accidents.md | §3.5 Injury Conditions and Consequences | — | — | — | ❌ NO ADR |
| TR-safety-014 | safety-accidents.md | §3.6 Corrosive Contact Curve | — | — | — | ❌ NO ADR |
| TR-safety-015 | safety-accidents.md | §3.7 PPE and Engineering-Control Layers | — | — | — | ❌ NO ADR |
| TR-safety-016 | safety-accidents.md | §3.8 Facility Damage and Active Incidents | — | — | — | ❌ NO ADR |
| TR-safety-017 | safety-accidents.md | §3.9 Event Lifecycle and Recovery | — | — | — | ❌ NO ADR |
| TR-safety-018 | safety-accidents.md | §3.10 No-Game-Over Guarantee and Creative Mode | — | — | — | ❌ NO ADR |
| TR-open-001 | open-world.md | §1.1 Seamless Transition | — | — | — | ❌ NO ADR |
| TR-open-002 | open-world.md | §1.2 Facility Persistence | — | — | — | ❌ NO ADR |
| TR-open-003 | open-world.md | §1.3 Repeated Boundary | — | — | — | ❌ NO ADR |
| TR-open-004 | open-world.md | §2.1 World Partition spatial cells and Level Streaming | — | — | — | ❌ NO ADR |
| TR-open-005 | open-world.md | §2.2 Vehicle streaming source profiles | — | — | — | ❌ NO ADR |
| TR-open-006 | open-world.md | §2.3 Safe-house arrival/recovery transforms | — | — | — | ❌ NO ADR |
| TR-open-007 | open-world.md | §2.4 Predictive streaming distance (D_stream formula) | — | — | — | ❌ NO ADR |
| TR-open-008 | open-world.md | §2.5 Memory budget fraction per region | — | — | — | ❌ NO ADR |
| TR-open-009 | open-world.md | §2.6 Performance admission and degradation order | — | — | — | ❌ NO ADR |
| TR-story-001 | storyline-quests.md | §1.1 Lab Arc Progression (14 × 4 quests) | — | — | — | ❌ NO ADR |
| TR-story-002 | storyline-quests.md | §1.2 Mentor/Rival/Regulator Triads | — | — | — | ❌ NO ADR |
| TR-story-003 | storyline-quests.md | §1.3 Principal Investigator Convergence | — | — | — | ❌ NO ADR |
| TR-story-004 | storyline-quests.md | §2.1 Canonical Quest Record (stable IDs, prerequisites, objectives) | — | — | — | ❌ NO ADR |
| TR-story-005 | storyline-quests.md | §2.2 Deterministic Quest State Flow (Locked → Available → Active → Succeeded/Failed → Completed) | — | — | — | ❌ NO ADR |
| TR-story-006 | storyline-quests.md | §2.3 Availability, Activation, and Conflict Rules | — | — | — | ❌ NO ADR |
| TR-story-007 | storyline-quests.md | §2.4 Objectives, Evidence, Items, and Failure policies | — | — | — | ❌ NO ADR |
| TR-story-008 | storyline-quests.md | §2.5 Branching and Consequences | — | — | — | ❌ NO ADR |
| TR-pihtkal-001 | pihtkal-tihkal.md | §1.1 Phenethylamine Pathways (50 playable) | — | — | — | ❌ NO ADR |
| TR-pihtkal-002 | pihtkal-tihkal.md | §1.2 Tryptamine Pathways (30 playable) | — | — | — | ❌ NO ADR |
| TR-pihtkal-003 | pihtkal-tihkal.md | §1.3 Content Model (234 compounds, 80 playable, 154 reference) | — | — | — | ❌ NO ADR |
| TR-pihtkal-004 | pihtkal-tihkal.md | §2.1 Age Gate and Access (18+, disclaimer, parental controls) | — | — | — | ❌ NO ADR |
| TR-pihtkal-005 | pihtkal-tihkal.md | §2.2 Pathway Unlocks (prerequisite concepts, safety module, instrument cert) | — | — | — | ❌ NO ADR |
| TR-webcam-001 | webcam-hand-tracking.md | §3.1 Tracking Pipeline & Architecture (MediaPipe + UE fallback + 1€ filter) | — | — | — | ❌ NO ADR |
| TR-webcam-002 | webcam-hand-tracking.md | §3.2 Core Laboratory Gestures (pinch, power grip, plunger, stopcock, swirl) | — | — | — | ❌ NO ADR |
| TR-webcam-003 | webcam-hand-tracking.md | §3.3 Multimodal Input Arbitration & Fallbacks | — | — | — | ❌ NO ADR |
| TR-webcam-004 | webcam-hand-tracking.md | §3.4 Tracking Loss & Safety Recovery | — | — | — | ❌ NO ADR |
| TR-webcam-005 | webcam-hand-tracking.md | §4.1 One Euro (1€) Adaptive Filter formula | — | — | — | ❌ NO ADR |
| TR-webcam-006 | webcam-hand-tracking.md | §4.2 Pinch Grasp Distance Metric | — | — | — | ❌ NO ADR |
| TR-webcam-007 | webcam-hand-tracking.md | §4.3 Stopcock Angular Aperture | — | — | — | ❌ NO ADR |
| TR-tutorial-001 | tutorial-system.md | §1.1 Lesson Model (14 lab types, stable LessonID, mentor-driven) | — | — | — | ❌ NO ADR |
| TR-tutorial-002 | tutorial-system.md | §1.2 Tutorial States (Locked → Available → Active → Paused/Completed/Skipped) | — | — | — | ❌ NO ADR |
| TR-tutorial-003 | tutorial-system.md | §1.3 Standalone Mode | — | — | — | ❌ NO ADR |
| TR-tutorial-004 | tutorial-system.md | §1.4 Integrated Mode and Mentor Triggers | — | — | — | ❌ NO ADR |
| TR-tutorial-005 | tutorial-system.md | §1.5 Completion, Skip, and Replay | — | — | — | ❌ NO ADR |
| TR-tutorial-006 | tutorial-system.md | §1.6 Tutorial Completion XP | — | — | — | ❌ NO ADR |
| TR-tutorial-007 | tutorial-system.md | §1.7 Adaptive Pacing and Hint Frequency | — | — | — | ❌ NO ADR |
| TR-tutorial-008 | tutorial-system.md | §1.8 Lesson Difficulty Curve and Retention Check | — | — | — | ❌ NO ADR |
| TR-tutorial-009 | tutorial-system.md | §1.9 Accessibility Requirements | — | — | — | ❌ NO ADR |

## Known Gaps
Priority fix list (by layer):
- Foundation layer: TR-reaction-004 through TR-reaction-010 (Thermodynamics, 3-Node Thermal Model, AI Bridge, GPU Compute, 250k Catalog, Reactivity Engine)
- Core layer:
  - TR-inventory-004 through TR-inventory-009 (Slots, Stacking, Equipment States, Reaction Engine Integration, Persistence)
  - TR-world-001 through TR-world-010 (Spill pools, Evaporation, Runoff, Corrosion, Oxidation, Fire, Conductivity, Exposure)
  - TR-analytical-001 through TR-analytical-014 (Analytical Instruments & Spectrometry)
  - TR-safety-005 through TR-safety-018 (Accident rates, PPE multiplication, Corrosion curves, Facility damage, Recovery)
  - TR-labtype-001 through TR-labtype-007 (Lab Types & Facility progression)
  - TR-skill-001 through TR-skill-008 (Skill Progression & XP curves)
- Feature / Presentation layer:
  - TR-open-001 through TR-open-009 (Open World Streaming & Partitioning)
  - TR-story-001 through TR-story-007 (Storyline & Quests)
  - TR-pihtkal-001 through TR-pihtkal-005 (PiHKAL & TiHKAL Synthetic Pathways)
  - TR-webcam-001 through TR-webcam-007 (Webcam Hand Tracking)
  - TR-creative-001 through TR-creative-004 (Creative Mode)
  - TR-character-001 through TR-character-006 (Character Customization)
  - TR-tutorial-001 through TR-tutorial-009 (Tutorial System)

## Superseded Requirements
[None — all registry entries are active, no GDD changes have superseded prior entries]
