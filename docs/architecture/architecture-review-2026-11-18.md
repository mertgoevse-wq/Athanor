## Architecture Review Report
Date: 2026-11-18
Mode: full
Workflow: minimal (rigor:minimal)
Engine: Unreal Engine 5.4 (target) / 5.8 (reference)
GDDs Reviewed: 15
ADRs Reviewed: 4

Reviewed-Content-Hash: docs/architecture/adr-0001-pure-cpp-kinetic-solver.md 9e1b8467c3c9ea5cc0b86b03fcd6ccd836609d58
Reviewed-Content-Hash: docs/architecture/adr-0002-astm-glassware-joint-dag.md 933c0285fc2508a92f7566a78cea7cc3d8cedbce
Reviewed-Content-Hash: docs/architecture/adr-0003-dual-resource-inventory-molar-accounting.md 726b827beece9cc7c9948cbe4dfe55b429a7d468
Reviewed-Content-Hash: docs/architecture/adr-0004-borosilicate-optical-meniscus-shading.md 0129ea5ec0c0c6f49c6d2c3f1bf341940d76c0f9
Reviewed-Content-Hash: design/gdd/analytical-instruments.md c5bb9bf5e8c86d7f27469e6259de2e6ffc98fccf
Reviewed-Content-Hash: design/gdd/character-customization.md 08656d8de9578fd633bbd4e9e1daf5e312194800
Reviewed-Content-Hash: design/gdd/creative-mode.md 608c913893b729de0e18c78a05f46acb90f8ca6e
Reviewed-Content-Hash: design/gdd/glassware-physics.md 676edbc18ca4ecd5aa0fe85fe23a756df48cae76
Reviewed-Content-Hash: design/gdd/inventory-system.md aa21796786b11cc08fcddc71d4e56e9bdee914d0
Reviewed-Content-Hash: design/gdd/lab-types.md 72796c3e60206dbef132b66458ee72237617d827
Reviewed-Content-Hash: design/gdd/open-world.md 80376458153403fb1f5c39ba815d81caa525fbce
Reviewed-Content-Hash: design/gdd/pihtkal-tihkal.md bc5f7e7c5490b93d55776a3e52e92891cd66f07e
Reviewed-Content-Hash: design/gdd/reaction-engine.md b119d8f1156d7eb977703ed163d55394a41ee086
Reviewed-Content-Hash: design/gdd/safety-accidents.md 321ca3a8fbcd0e31490db21ec6dc7df1c47b656a
Reviewed-Content-Hash: design/gdd/skill-progression.md 836e8f9bcd833eade5abbf9ea0370d6c78e99c40
Reviewed-Content-Hash: design/gdd/storyline-quests.md 60b850ebd29ce06f4faed7234e0ea957716d1a2d
Reviewed-Content-Hash: design/gdd/systems-index.md 2911683d025f1fa50faa9ee7729d22a40c08fafd
Reviewed-Content-Hash: design/gdd/tutorial-system.md 2acd06c52721c0da25e8750f97f40145e716f6b8
Reviewed-Content-Hash: design/gdd/webcam-hand-tracking.md 369d5c274632edeb18208f5481ce45d5a57f4ba8
Reviewed-Content-Hash: design/gdd/world-chemistry.md cac0b3888e72b3f4dccd3422dfa3b339e628c626
Reviewed-Content-Hash: docs/architecture/tr-registry.yaml 77cb0297d1639eaa1139a5b74edfd0c3f7f81b30
Reviewed-Content-Hash: docs/architecture/architecture.md 6262b3f088e930393f5bdaf15d7e9c9af74eb842
Reviewed-Content-Hash: docs/engine-reference/unreal/PLUGINS.md 4a7765252f7cd3774bfb2af2b40715cfafac5eab
Reviewed-Content-Hash: docs/engine-reference/unreal/VERSION.md 71b2efad12e0f9282d39f43ddb3a059813e4136f
Reviewed-Content-Hash: docs/engine-reference/unreal/breaking-changes.md 7aad70a8c4b45e1269618b6ef02247eaa7585c39
Reviewed-Content-Hash: docs/engine-reference/unreal/current-best-practices.md 84434704bf5129944731298240b0854706b3ccba
Reviewed-Content-Hash: docs/engine-reference/unreal/deprecated-apis.md 9369070e611a0ae2de960c4c419bab1fcfc3085f
Reviewed-Content-Hash: docs/engine-reference/unreal/modules/animation.md 22b215d25348939d9f3b1791d4b083252b9966d2
Reviewed-Content-Hash: docs/engine-reference/unreal/modules/audio.md 26d7beb487b226cf9ba970ada91a566b6a33b17d
Reviewed-Content-Hash: docs/engine-reference/unreal/modules/input.md 5771e81964e6252ff5db2761c79be9402d4c18d8
Reviewed-Content-Hash: docs/engine-reference/unreal/modules/navigation.md 82fdfed513824a4832f3d0562fa7eabef25de921
Reviewed-Content-Hash: docs/engine-reference/unreal/modules/networking.md 05e96461186c3349240f8d3e41e21a02886f936d
Reviewed-Content-Hash: docs/engine-reference/unreal/modules/physics.md 0c80abde74bd5c12e78d0aa1f00ce378e5bb6625
Reviewed-Content-Hash: docs/engine-reference/unreal/modules/rendering.md f4c0a9bfc1f4fb4d3244c596e3d61c3d6f7b0b72
Reviewed-Content-Hash: docs/engine-reference/unreal/modules/ui.md 5dc9788a910030b8754bdc987716d5e94e9173da
Reviewed-Content-Hash: project.yaml 7451319658f428f949705571c464bd6024ddae12
Reviewed-Content-Hash: .claude/docs/technical-preferences.md f6f4860341c40b66ae0b7179425b563e3824fba7
Reviewed-Content-Hash: .claude/skills/architecture-review/SKILL.md 8c1dd9d6f27f396e3b769b939de27d780d7c486a
Reviewed-Content-Hash: .claude/skills/architecture-review/references/1-load.md 9a65759ebdbb2cb1f9744775bfed18cb25e76347
Reviewed-Content-Hash: .claude/skills/architecture-review/references/2-extract-requirements.md d08ea0b0e9ab9760b0d8bfe0cd9115f0bc40f8e2
Reviewed-Content-Hash: .claude/skills/architecture-review/references/3-traceability.md bb7b6b65c5e5e5b8869fa692413aa831615dede7
Reviewed-Content-Hash: .claude/skills/architecture-review/references/4-conflicts.md 0d30f8173b23248a32523a365b606dd1ce9642ab
Reviewed-Content-Hash: .claude/skills/architecture-review/references/5-engine.md 9a0de3ccca214e473e9433450462e0c6e57f9de2
Reviewed-Content-Hash: .claude/skills/architecture-review/references/6-document-coverage.md dcce78482ec2ce60048989b6f9d1f797dd0a9a0e
Reviewed-Content-Hash: .claude/skills/architecture-review/references/7-report.md a43e17378df952791974dab5f10d7a98c16156fe
Reviewed-Content-Hash: .claude/skills/architecture-review/references/8-write.md bf6d8946fc7b9e19eda7f65503a5c8f593a0d2b1
Reviewed-Content-Hash: .claude/skills/architecture-review/references/9-handoff.md ade419da14b200ae3bc8d00ed3f2c04707a6275b
Reviewed-Content-Hash: .claude/skills/architecture-review/references/lens-engine.md d7770f2737d185cf51a338aaf550fa01b773fb07

---

### Traceability Summary
- **Total requirements**: 130
- **✅ Covered**: 12 (9.2%) — requirements addressed by the 4 Accepted ADRs
- **⚠️ Partial**: 0
- **❌ Gaps**: 118 (90.8%) — requirements awaiting architectural decisions

### Covered Requirements (by Accepted ADRs)

| TR-ID | System | Requirement | ADR |
|-------|--------|-------------|-----|
| TR-reaction-001 | Reaction Engine | §3.1 Hybrid Kinetic Solvers (Stiff ODE CVODE, LSODA, Gillespie SSA) | ADR-0001 |
| TR-reaction-002 | Reaction Engine | §3.2 Fixed 100 Hz Substepping Rate | ADR-0001 |
| TR-reaction-003 | Reaction Engine | §8.1 Mass Conservation Tolerance (< 10⁻⁶) | ADR-0001 |
| TR-glassware-001 | Glassware Physics | §2.1 ASTM Ground-Glass Joint DAG | ADR-0002 |
| TR-glassware-002 | Glassware Physics | §2.2 Torricelli Outflow & Dynamic Spill | ADR-0002 |
| TR-glassware-003 | Glassware Physics | §2.3 Center-of-Mass Terrain Placement | ADR-0002 |
| TR-inventory-001 | Inventory & Equipment | §1.2 Equipment Slots vs Chemical Mass | ADR-0003 |
| TR-inventory-002 | Inventory & Equipment | §2.1 Two-Phase Reaction Reservation | ADR-0003 |
| TR-inventory-003 | Inventory & Equipment | §3.1 Thermal Expansion & Density Bounds | ADR-0003 |
| TR-glassware-004 | Glassware Physics | §3.1 Photorealistic Borosilicate 3.3 Optics | ADR-0004 |
| TR-glassware-005 | Glassware Physics | §3.2 Young-Dupré Meniscus Shading | ADR-0004 |
| TR-glassware-006 | Glassware Physics | §3.3 Frosted Joint Scattering | ADR-0004 |

### Coverage Gaps (no ADR exists)
The review identified 118 technical requirements across 14 systems without architectural coverage:

- **Reaction Engine (Foundation)**: 7 gaps (`TR-reaction-004` through `TR-reaction-010`) — Thermodynamics, 3-Node Thermal Model, AI Bridge, GPU Compute, 250k Substance Catalog, Sandbox Reactivity.
  - *Suggested ADR:* `/architecture-decision "Thermodynamics & Phase Equilibrium Architecture"` (Domain: Foundation/Simulation, Risk: HIGH)
- **Inventory & Equipment (Core)**: 6 gaps (`TR-inventory-004` through `TR-inventory-009`) — Capacity/slots, Stacking, Equipment States, Reaction Engine Integration, Persistence.
  - *Suggested ADR:* Extension of ADR-0003 or specialized storage ADR (Domain: Core/Data, Risk: LOW)
- **World Chemistry (Core)**: 10 gaps (`TR-world-001` through `TR-world-010`) — Spills, Evaporation, Runoff, Corrosion, Oxidation, Fire, Conductivity, Exposure.
  - *Suggested ADR:* `/architecture-decision "World Chemistry & Environmental Interaction Architecture"` (Domain: Core/Physics, Risk: MEDIUM)
- **Lab Types & Facilities (Core)**: 7 gaps (`TR-labtype-001` through `TR-labtype-007`) — Unlock Discovery, Regional Availability, Prerequisites, Credential Persistence, Readiness Index, Overhead.
  - *Suggested ADR:* `/architecture-decision "Lab Types & Facility Progression Architecture"` (Domain: Core/Economy, Risk: LOW)
- **Analytical Instruments (Core)**: 14 gaps (`TR-analytical-001` through `TR-analytical-014`) — 66 instrument archetypes, NMR, MassSpec, UHPLC, XRD, SEM, XPS, DLS, State Machines, Calibration Drift.
  - *Suggested ADR:* `/architecture-decision "Analytical Instrument & Spectrometry System Architecture"` (Domain: Core/Instruments, Risk: HIGH)
- **Skill Progression (Core)**: 8 gaps (`TR-skill-001` through `TR-skill-008`) — Novice Tier XP, Tier Advancement, Cooldowns, 14x5 Trees, Cubic Formula, Respec.
  - *Suggested ADR:* `/architecture-decision "Skill Progression & RPG Curve Architecture"` (Domain: Core/Progression, Risk: LOW)
- **Safety & Accidents (Core)**: 14 gaps (`TR-safety-005` through `TR-safety-018`) — Event rates, PPE multiplication, Prior severity, Duration formulas, Corrosive contact curves, Facility damage, No-Game-Over recovery.
  - *Suggested ADR:* `/architecture-decision "Safety, Contamination & Recovery Architecture"` (Domain: Core/Gameplay, Risk: MEDIUM)
- **Open World & Streaming (Feature)**: 9 gaps (`TR-open-001` through `TR-open-009`) — World Partition, Level Streaming, Boundary repeat, Vehicle streaming, Safe-house arrival, Memory budgets.
  - *Suggested ADR:* `/architecture-decision "Open World Streaming & Lab Region Architecture"` (Domain: Feature/Engine, Risk: HIGH)
- **Storyline & Quests (Feature)**: 7 gaps (`TR-story-001` through `TR-story-007`) — 14 Lab Arcs, Mentor/Rival/Regulator Triads, Principal Investigator Convergence, Canonical Quest Records.
  - *Suggested ADR:* `/architecture-decision "Storyline & Quest State Architecture"` (Domain: Feature/Narrative, Risk: LOW)
- **PiHKAL & TiHKAL Pathways (Feature)**: 5 gaps (`TR-pihtkal-001` through `TR-pihtkal-005`) — Phenethylamine Pathways, Tryptamine Pathways, 234 Compounds Catalog, Age Gate, Pathway Unlocks.
  - *Suggested ADR:* Integrated into Storyline & Quest State Architecture or Chemical Catalog (Domain: Feature/Content, Risk: LOW)
- **Webcam Hand Tracking (Presentation)**: 7 gaps (`TR-webcam-001` through `TR-webcam-007`) — MediaPipe IPC Bridge, Laboratory Gestures, Multimodal Arbitration, One Euro Filter, Pinch Distance, Stopcock Aperture.
  - *Suggested ADR:* `/architecture-decision "Webcam Hand Tracking & Multimodal Input Architecture"` (Domain: Presentation/Input, Risk: MEDIUM)
- **Creative Mode (Presentation)**: 4 gaps (`TR-creative-001` through `TR-creative-004`) — God Mode Sandbox, Infinite Resources, Global Unlock, Simulation Integrity.
  - *Suggested ADR:* `/architecture-decision "Creative Mode Sandbox & God Mode Architecture"` (Domain: Presentation/GameMode, Risk: LOW)
- **Character Customization (Feature)**: 6 gaps (`TR-character-001` through `TR-character-006`) — 1-99 Attributes, Dexterity Scaling, Clandestine Skills, Equipment Progression, Honor Network, Summoning.
  - *Suggested ADR:* Governed by GAS player attribute set extension (Domain: Feature/RPG, Risk: LOW)
- **Tutorial System (Feature)**: 9 gaps (`TR-tutorial-001` through `TR-tutorial-009`) — Lesson Models, State Machine, Standalone Mode, Mentor Triggers, Adaptive Pacing, Accessibility.
  - *Suggested ADR:* `/architecture-decision "Tutorial System & Guided Onboarding Architecture"` (Domain: Feature/UX, Risk: LOW)

### Cross-ADR Conflicts
No conflicts detected across the 4 Accepted ADRs. The dependency ordering is clean and acyclic:

```
ORDER: adr-0001, adr-0002, adr-0003, adr-0004
EDGES:
  adr-0002 -> adr-0001
  adr-0003 -> adr-0001
  adr-0003 -> adr-0002
  adr-0004 -> adr-0002
```

Topologically sorted implementation order:
1. **Foundation**: ADR-0001 (Pure C++ Numerical Solver) — zero dependencies
2. **Physics**: ADR-0002 (ASTM Joint DAG) — depends on ADR-0001
3. **Core**: ADR-0003 (Dual-Resource Inventory) — depends on ADR-0001 and ADR-0002
4. **Presentation**: ADR-0004 (Optical Shading) — depends on ADR-0002

### GDD Revision Flags
None — all GDD assumptions are consistent with current ADRs and verified engine behavior. Under `workflow: minimal`, only core sections (Overview, Detailed Rules, Edge Cases, Dependencies, Acceptance Criteria) are mandatory.

### Engine Compatibility Issues

#### Version Consistency
All 4 ADRs target Unreal Engine 5.4.4 (target) with explicit reference to UE 5.8 forward compatibility. No stale version references detected.

#### Post-Cutoff API Consistency
- **ADR-0001**: Pure ISO C++20 standard math algorithms; `TObjectPtr<T>` used across UObject subsystem boundaries. No post-cutoff API issues. ✅
- **ADR-0002**: Standard Chaos Rigid Body sweeps and Actor Component attachment hierarchies. No post-cutoff API issues. ✅
- **ADR-0003**: `UAttributeSet` for standard GAS player stats; continuous chemical kinetics isolated to pure C++. No post-cutoff API issues. ✅
- **ADR-0004**: Custom HLSL include routines with custom material expression nodes; forward-compatible with UE 5.8 Substrate Slabs. No post-cutoff API issues. ✅

#### Deprecated API Check
All 4 ADRs pass the deprecated API check:
- No `UE_LOG` without format violation
- No `PhysicsMover` usage (ADR-0002 correctly utilizes Chaos physics)
- No legacy material nodes without Substrate upgrade path
- No `UGameplayAbility::AbilityTags` direct access
- No `TSharedPtr<T>` for UObjects
- No `RawInput` plugin usage

#### Engine Specialist Findings
1. **ADR-0001** ✅ — Pure C++ kinetic solver correctly avoids UObject overhead and `UActorComponent::TickComponent`. Fixed 100 Hz substepping loop is appropriate for stiff ODE systems.
2. **ADR-0002** ✅ — ASTM joint DAG properly handles Chaos Physics stabilization (`SetSimulatePhysics(false)` on child components, CoM updates throttled to 10 Hz).
3. **ADR-0003** ✅ — Clean boundary between discrete Gameplay Ability System (GAS) player attributes and 100 Hz continuous chemical kinetics.
4. **ADR-0004** ⚠️ — Virtual shader directory mapping pattern (`AddShaderSourceDirectoryMapping`) is verified. For UE 5.8 Substrate migration, explicit mapping of `FGlassMaterialParameters` to `Substrate Slab (Dielectric)` and `Substrate Slab (Rough Refraction)` should be recorded, and `r.Substrate` verified for existing project migration.

### Architecture Document Coverage
The master architecture document (`docs/architecture/architecture.md`) exists and is comprehensive. It covers all 15 GDD systems across its layer map, module ownership, data flow architecture, and API boundaries. No orphaned architecture entries detected.

### Phase 3b: Story and Test Linkage Note
Stories exist in `production/epics/reaction-engine/`, but currently omit explicit `TR-ID` fields (reflecting `ADR Governing Implementation: N/A (minimal — no ADRs)` from initial prototyping). In accordance with Phase 3b of `full` review mode, all 130 requirements currently evaluate to `NO STORY` in the full traceability chain until story files are updated to cite their respective `TR-IDs`.

### Verdict: CONCERNS

**Rationale**: The review established that the 4 Accepted ADRs provide an exceptionally sound, conflict-free, and engine-compatible foundation for the core gameplay loop (Reaction Engine, Glassware Physics, Inventory, and Optical Shading). However, 118 technical requirements across 14 systems currently lack dedicated Architecture Decision Records.

- `NOT ASSESSED` is not applicable because all 15 GDDs, 4 ADRs, engine references, and architecture docs were comprehensively audited.
- `PASS` is not achievable due to uncovered requirements in Foundation and Core layers beyond the initial 4 ADRs.
- `FAIL` is unwarranted because no blocking cross-ADR conflicts or engine incompatibilities exist; the architecture is sound where documented.

**CONCERNS** reflects that the foundational architecture is verified, but significant architectural coverage must be completed across the remaining game systems before Pre-Production gate sign-off.

### Blocking Issues (must resolve before PASS)
None — no blocking cross-ADR conflicts detected. The path to PASS requires creating ADRs for the remaining systems.

### Required ADRs (Prioritized for Execution)
Foundation layer before Feature layer, following topological order:

1. **`/architecture-decision "Thermodynamics & Phase Equilibrium Architecture"`**
   - *Covers:* `TR-reaction-004` through `TR-reaction-010`
   - *Defines:* Thermal boundary networks, phase partitioning, Clausius-Clapeyron, UNIFAC activity models, and chemical catalog scaling.
2. **`/architecture-decision "Analytical Instrument & Spectrometry System Architecture"`**
   - *Covers:* `TR-analytical-001` through `TR-analytical-014`
   - *Defines:* 66 instrument archetypes, calibration drift, sample prep validation, and spectrometer state machines.
3. **`/architecture-decision "World Chemistry & Environmental Interaction Architecture"`**
   - *Covers:* `TR-world-001` through `TR-world-010`
   - *Defines:* Spill pool models, surface evaporation, corrosion mechanics, fire ignition, and chemical exposure.
4. **`/architecture-decision "Safety, Contamination & Recovery Architecture"`**
   - *Covers:* `TR-safety-005` through `TR-safety-018`
   - *Defines:* Contamination categories, PPE multiplicative stacking, corrosive contact curves, and the No-Game-Over recovery framework.
5. **`/architecture-decision "Open World Streaming & Lab Region Architecture"`**
   - *Covers:* `TR-open-001` through `TR-open-009`
   - *Defines:* World Partition data layers, apparatus persistence across streaming, and streaming memory budgets.
6. **`/architecture-decision "Storyline & Quest State Architecture"`**
   - *Covers:* `TR-story-001` through `TR-story-007`, `TR-pihtkal-001` through `TR-pihtkal-005`
   - *Defines:* 14 lab arc progression, mentor/rival/regulator triads, and quest state persistence across streaming cells.
7. **`/architecture-decision "Creative Mode Sandbox & God Mode Architecture"`**
   - *Covers:* `TR-creative-001` through `TR-creative-004`
   - *Defines:* God Mode protection scope, infinite reagent supplies, and 100% physics simulation preservation.
