# Systems Index: Labcraft

> **Status**: Approved
> **Created**: 2026-11-17
> **Last Updated**: 2026-11-17
> **Source Concept**: design/game-brief.md

---

## Overview

Labcraft is a photorealistic, first-principles chemistry laboratory simulation and RPG developed in Unreal Engine 5.4 (with UE 5.8 forward reference). The game mechanics balance rigorous scientific accuracy (Arrhenius/Eyring kinetics, 3-node thermal transport, Torricelli fluid outflow, and real-world analytical spectrometry) with deep RPG progression (RuneScape-style inventory/equipment tiering, health point scaling, clandestine lockpicking/theft, dexterity/finger-fitness, reputation/honour alignments, and endgame alchemical creature summoning). The architecture is partitioned into 15 interconnected, data-driven systems designed for deterministic fixed-tick execution, GPU compute acceleration, and multimodal input handling (webcam hand tracking, gamepad, and mouse/keyboard).

---

## Systems Enumeration

| # | System Name | Category | Priority | Status | Design Doc | Depends On |
|---|-------------|----------|----------|--------|------------|------------|
| 1 | Reaction Engine | Core | MVP | Approved | design/gdd/reaction-engine.md | Glassware Physics |
| 2 | Glassware Physics | Core | MVP | Approved | design/gdd/glassware-physics.md | — |
| 3 | Inventory & Equipment | Economy | MVP | Approved | design/gdd/inventory-system.md | Reaction Engine, Lab Types, Glassware Physics |
| 4 | World Chemistry | Gameplay | MVP | Approved | design/gdd/world-chemistry.md | Reaction Engine, Glassware Physics, Inventory & Equipment |
| 5 | Lab Types & Facilities | Core | MVP | Approved | design/gdd/lab-types.md | Analytical Instruments, Open World |
| 6 | Analytical Instruments | Core | MVP | Approved | design/gdd/analytical-instruments.md | Reaction Engine, Lab Types, Inventory & Equipment |
| 7 | Skill Progression | Progression | MVP | Approved | design/gdd/skill-progression.md | Reaction Engine, Lab Types |
| 8 | Safety & Accidents | Gameplay | MVP | Approved | design/gdd/safety-accidents.md | Reaction Engine, Glassware Physics, World Chemistry |
| 9 | Open World & Streaming | Core | Vertical Slice | Approved | design/gdd/open-world.md | Lab Types |
| 10 | Storyline & Quests | Narrative | Vertical Slice | Approved | design/gdd/storyline-quests.md | Lab Types, Skill Progression, Analytical Instruments |
| 11 | Character Customization & RPG | Progression | Vertical Slice | Approved | design/gdd/character-customization.md | Skill Progression, Inventory & Equipment, Reaction Engine |
| 12 | Webcam Hand Tracking & Input | Core | MVP | Approved | design/gdd/webcam-hand-tracking.md | Glassware Physics, Reaction Engine |
| 13 | Creative Mode | Core | MVP | Approved | design/gdd/creative-mode.md | Reaction Engine, Inventory & Equipment, Lab Types |
| 14 | Tutorial & Mentor System | Meta | Alpha | Approved | design/gdd/tutorial-system.md | Reaction Engine, Glassware Physics, Safety & Accidents |
| 15 | PiHKAL & TiHKAL Pathways | Gameplay | Alpha | Approved | design/gdd/pihtkal-tihkal.md | Reaction Engine, Analytical Instruments, Storyline & Quests |

---

## Categories

| Category | Description | Included Labcraft Systems |
|----------|-------------|---------------------------|
| **Core** | Physical simulation, infrastructure, facilities, and input | Reaction Engine, Glassware Physics, Lab Types & Facilities, Analytical Instruments, Open World & Streaming, Webcam Hand Tracking, Creative Mode |
| **Gameplay** | Interactive mechanics, environmental simulation, safety | World Chemistry, Safety & Accidents, PiHKAL & TiHKAL Pathways |
| **Progression**| Discipline skill advancement, attributes, RPG systems | Skill Progression, Character Customization & RPG Systems |
| **Economy** | Reagent inventory, equipment tiers, physical storage | Inventory & Equipment |
| **Narrative** | Lab storylines, mentor/rival triads, quest advancement | Storyline & Quests |
| **Meta** | Onboarding, tutorial scenarios, and accessibility | Tutorial & Mentor System |

---

## Priority Tiers

| Tier | Definition | Target Milestone | Labcraft Systems Included |
|------|------------|------------------|---------------------------|
| **MVP** | Core physical loop: reaction bench, glassware, inventory, tools, skills, safety, creative sandbox, and tracking | First Playable Prototype | Reaction Engine, Glassware Physics, Inventory & Equipment, World Chemistry, Lab Types, Analytical Instruments, Skill Progression, Safety & Accidents, Webcam Hand Tracking, Creative Mode |
| **Vertical Slice** | Expanded RPG world: open-world streaming, narrative questline, stealth/theft, creature awakening | Vertical Slice Demo | Open World & Streaming, Storyline & Quests, Character Customization & RPG Systems |
| **Alpha** | Complete content catalog: specialized synthesis pathways, guided onboarding | Feature Complete Alpha | Tutorial & Mentor System, PiHKAL & TiHKAL Synthetic Pathways |
| **Full Vision** | Polish, multiplayer co-op sync, advanced instrument simulations | Beta / Release | Advanced Spectrometry Expansion, Competitive Syntheses |

---

## Dependency Map

### Foundation Layer (no dependencies)
1. **Glassware Physics** (`glassware-physics.md`) — Establishes physical containers, fluid volumes, tare weights, thermal stress limits, and Chaos fracture geometries.
2. **Reaction Engine** (`reaction-engine.md`) — Core mathematical solver for chemical kinetics, thermodynamics, 3-node thermal balance, and molecular identity.
3. **Lab Types & Facilities** (`lab-types.md`) — Establishes the 14 global disciplines, facility footprints across 6 regions, and credential milestones.

### Core Layer (depends on foundation)
1. **Inventory & Equipment** (`inventory-system.md`) — Manages mass/volume inventory lots, discrete equipment, container capacities, and storage compatibility. Depends on: Glassware Physics, Reaction Engine, Lab Types.
2. **World Chemistry** (`world-chemistry.md`) — Simulates open-world chemical spills, substrate corrosion, ambient weather runoff, and living tissue exposure. Depends on: Reaction Engine, Glassware Physics, Inventory & Equipment.
3. **Skill Progression** (`skill-progression.md`) — Governs 14 discipline skill trees × 5 tiers, evaluating Reaction Quality ($Q$) to award experience. Depends on: Reaction Engine, Lab Types.
4. **Analytical Instruments** (`analytical-instruments.md`) — Simulates 66 instrument archetypes (NMR, MS, Chromatography, etc.) generating authentic spectra from reaction states. Depends on: Reaction Engine, Lab Types, Inventory & Equipment.

### Feature Layer (depends on core)
1. **Safety & Accidents** (`safety-accidents.md`) — Evaluates thermal runaway, explosion overpressure, toxic vapor inhalation, and hospitalisation remediation. Depends on: Reaction Engine, Glassware Physics, World Chemistry.
2. **Character Customization & RPG Systems** (`character-customization.md`) — Governs attribute scaling ($HP_{max}$), dexterity/finger-fitness, clandestine theft/lockpicking, reputation, and alchemical creature summoning. Depends on: Skill Progression, Inventory & Equipment, Reaction Engine.
3. **Open World & Streaming** (`open-world.md`) — Seamless World Partition streaming across 6 urban/industrial regions, safe-house fast travel, and vehicle physics. Depends on: Lab Types, World Chemistry.
4. **Storyline & Quests** (`storyline-quests.md`) — Narrative progression across 14 lab arcs with mentor/rival/regulator triads and Principal Investigator convergence. Depends on: Lab Types, Skill Progression, Analytical Instruments.
5. **PiHKAL & TiHKAL Synthetic Pathways** (`pihtkal-tihkal.md`) — 80 curated non-actionable educational pathways for phenethylamines and tryptamines. Depends on: Reaction Engine, Analytical Instruments, Storyline & Quests.

### Presentation & Input Layer (depends on features)
1. **Webcam Hand Tracking & Multimodal Input** (`webcam-hand-tracking.md`) — Translates bare-hand RGB webcam video into sub-millimeter pipette and stopcock control with 1€ filtering and gamepad/mouse fallbacks. Depends on: Glassware Physics, Reaction Engine.
2. **Creative Mode** (`creative-mode.md`) — Unbounded sandbox providing infinite resources, pre-commissioned labs, and God Mode toggles while preserving 100% physical simulation. Depends on: Reaction Engine, Inventory & Equipment, Lab Types.

### Polish Layer (depends on everything)
1. **Tutorial & Mentor System** (`tutorial-system.md`) — Contextual mentor guidance and standalone onboarding scenarios teaching basic lab hygiene, pipetting, and reaction control. Depends on: Reaction Engine, Glassware Physics, Safety & Accidents.

---

## Recommended Implementation Order

| Order | System | Priority | Layer | Agent(s) | Est. Effort |
|-------|--------|----------|-------|----------|-------------|
| 1 | Reaction Engine Core | MVP | Foundation | gameplay-programmer, systems-designer | L (4+ sessions) |
| 2 | Glassware Physics & Torricelli | MVP | Foundation | engine-programmer, technical-artist | M (2-3 sessions) |
| 3 | Inventory & Dual-Resource System | MVP | Core | gameplay-programmer, economy-designer | M (2-3 sessions) |
| 4 | World Chemistry & Chemical Actors | MVP | Core | engine-programmer, gameplay-programmer | L (4+ sessions) |
| 5 | Lab Types & Facilities Commissioning| MVP | Core | systems-designer, level-designer | M (2-3 sessions) |
| 6 | Analytical Instruments & Spectrometry| MVP | Core | gameplay-programmer, systems-designer | L (4+ sessions) |
| 7 | Skill Progression & GAS Attributes | MVP | Core | ue-gas-specialist, systems-designer | M (2-3 sessions) |
| 8 | Safety, Accidents & Contamination | MVP | Feature | gameplay-programmer, technical-artist | M (2-3 sessions) |
| 9 | Webcam Hand Tracking & Enhanced Input| MVP | Presentation | gameplay-programmer, technical-artist | M (2-3 sessions) |
| 10 | Creative Mode Sandbox & God Mode | MVP | Presentation | gameplay-programmer, systems-designer | S (1 session) |
| 11 | Character Customization & RPG Subsystems| Vertical Slice | Feature | ue-gas-specialist, systems-designer | L (4+ sessions) |
| 12 | Open World Streaming & Safe Houses | Vertical Slice | Feature | level-designer, engine-programmer | L (4+ sessions) |
| 13 | Storyline Arcs & Quest State | Vertical Slice | Feature | narrative-director, gameplay-programmer| M (2-3 sessions) |
| 14 | Tutorial System & Onboarding Scenarios| Alpha | Polish | game-designer, narrative-director | S (1 session) |
| 15 | PiHKAL/TiHKAL Curriculum Database | Alpha | Polish | game-designer, systems-designer | M (2-3 sessions) |
