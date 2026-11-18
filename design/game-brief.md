# Labcraft

**Working Title:** Labcraft
**Pitch:** Master real chemistry across 14 lab types — from clandestine synthesis to CRISPR gene editing, nuclear physics to forensic analysis. Every reaction from aspirin to PiHKAL/TiHKAL playable with real kinetics. 14 discipline skill trees, seamless GTA 5-style open world, photorealistic glassware, 50,000+ real chemicals, all analytical instruments. Learn real lab techniques by doing them.

**Genre:** Simulation RPG / Educational Chemistry Sim Sandbox
**Controls:** Mouse/keyboard (WASD + mouse precision), Gamepad (Gamesir Nova Lite, Switch Joy-Cons), Webcam hand tracking (MediaPipe + UE Built-in fallback) for glassware/equipment manipulation
**Look:** Photorealistic / scientific accuracy — accurate glassware rendering (dispersion, caustics, thin-film), realistic chemical reactions with visual feedback (color changes, precipitation, gas evolution, heat shimmer), Lumen + Nanite

**Question:** Can a chemistry simulator with real reactions and skill progression be fun, not just educational? Will players actually learn real lab techniques they can apply in reality? Can we simulate thousands of real reactions performantly at 60fps?

**Hooks:**
- Complete reaction simulation — every real chemical reaction playable from aspirin to PiHKAL/TiHKAL to nuclear synthesis, with accurate kinetics, thermodynamics, yield calculations
- 14 diverse lab ecosystems — seamless open world with distinct lab types (clandestine, genetics, radiochemistry, nuclear, analysis, NMR, pharmacology, forensics, environmental, materials, food & flavor, petrochemistry, cosmetic, chemical biology) each with unique equipment, storylines, and skill trees
- 14 discipline skill trees — one per lab type, 5 tiers each (Novice → Grandmaster), cross-discipline synergies, level up by doing real reactions
- Lab storylines — open-world RPG with character arcs per lab type (mentor, rival, regulator), 14 interconnected narratives
- PiHKAL/TiHKAL synthesis — ~80 curated pathways (50 phenethylamines + 30 tryptamines) with precursor management, bioassay NPCs, publication mechanics
- Educational tutorials — standalone Tutorial Mode + contextual Mentor-NPC guidance in storylines
- All analytical instruments — NMR (1D/2D), GC-MS/MS, LC-MS/MS, HRMS, ICP-MS, HPLC/UHPLC, FTIR, UV-Vis, Raman, XRD, DSC/TGA/DMA, SEM/TEM, XPS, PCR/qPCR/dPCR, CRISPR-Cas9 workstation, NGS library prep, Flow Chemistry reactors, Bioreactors, HTS screening
- Complete glassware & chemicals — 200+ photorealistic glassware assets (physics: breakage, thermal shock, vacuum implosion), 50,000+ real chemicals from PubChem/ChEMBL/DrugBank/NIST with true properties
- Creative Mode — available from start: all chemicals, equipment, labs, skills unlocked, no budget/safety/regulator limits (reaction physics remains realistic)

**Core Loop:** Choose lab → Set up equipment & gather materials (open world exploration) → Run reaction (real-time or accelerated, webcam hand tracking for manipulation) → Analyze results (all instruments, NMR structure elucidation) → Level discipline skills → Unlock advanced labs/equipment/quests → Publish papers / Complete storylines

**Goal:** Master all 14 chemistry disciplines, complete PiHKAL/TiHKAL syntheses, finish all 14 lab storylines, become Principal Investigator
**Fail State:** Lab accidents (contamination, injury, equipment damage — recoverable, no game over), critical safety violations, funding depletion, failed syntheses blocking progression — **always recoverable**

**Features:**
- [ ] 14 Lab types: clandestine, genetics, radiochemistry, nuclear physics, analysis, NMR spectroscopy, pharmacology, forensics, environmental, materials science, food & flavor, petrochemistry, cosmetic chemistry, chemical biology
- [ ] Real chemical reaction simulation with accurate kinetics (Arrhenius/Eyring/Marcus), thermodynamics, equilibrium, yield/purity calculations, side reactions, heat management
- [ ] Inventory system: slot-based for equipment, weight/volume for chemicals (real densities), vehicle/storage limits
- [ ] 14 Skill trees (5 tiers each): Novice → Adept → Expert → Master → Grandmaster, cross-discipline synergies
- [ ] Lab storylines: 14 character arcs with mentor/rival/regulator, branching choices, publication vs. secrecy
- [ ] PiHKAL/TiHKAL synthesis: ~80 curated pathways, precursor networks, bioassay NPCs, structure verification via NMR
- [ ] Educational mode: Tutorial Mode (standalone scenarios) + Mentor-NPC contextual guidance
- [ ] All analytical instruments: NMR, MS (6 types), Chromatography (8 types), Spectroscopy (8 types), Thermal (6 types), Diffraction, Microscopy, Surface, Particle, Biological (PCR/CRISPR/NGS)
- [ ] Specialized apparatus: PCR thermocyclers (gradient, real-time, digital), CRISPR-Cas9 workstation (guide design, off-target, base/prime editing), NGS library prep, Flow Chemistry reactors, Bioreactors, HTS screening, Process Analytical Technology
- [ ] 200+ glassware assets with physics simulation (breakage, thermal shock, vacuum implosion)
- [ ] 50,000+ chemicals from PubChem/ChEMBL/DrugBank/NIST with real properties (BP, density, solubility, toxicity, reactivity, spectra)
- [ ] Seamless open world (GTA 5 style): 6 regions, vehicles, fast travel between safe houses, webcam hand tracking in labs
- [ ] Creative Mode from start: unlimited everything, no restrictions, realistic reaction physics preserved
- [ ] Age Gate (18+) for PiHKAL/TiHKAL content with educational framing and legal disclaimers

**Out of Scope:**
- Combat mechanics
- Waiting timers (real-time reactions can be accelerated)
- Pay-to-win / microtransactions
- Grinding without purpose (every action teaches)
- RuneScape or other game names (mechanics only)
- Procedural generation (hand-crafted lab layouts)
- Multiplayer (single-player, architecture replication-ready)

**Build Order:**
1. Real reaction engine (riskiest — core C++ simulation: kinetics, thermodynamics, equilibrium)
2. Lab types (14 lab modules, equipment, glassware, chemical database integration)
3. Analytical instruments (all instruments, spectral simulation, data interpretation)
4. Skill progression (GAS-based 14 trees, XP sources, cross-synergies)
5. Inventory & Equipment (slot/weight system, vehicle storage, glassware physics)
6. Open world (World Partition, 6 regions, vehicles, seamless streaming)
7. Storylines & Quests (14 narratives, NPCs, dialogue, branching)
8. PiHKAL/TiHKAL questlines (precursor networks, bioassays, publications)
9. Educational tutorials (Tutorial Mode + Mentor NPC integration)
10. Webcam hand tracking (MediaPipe bridge + UE Built-in fallback)
11. Creative Mode implementation
12. Polish & Optimization (Lumen/Nanite, 60fps, 4GB budget)

**Intent:** No game over — can always recover from accidents (contamination cleanup, injury recovery, equipment repair, funding loans); Learning-first — every mechanic teaches real chemistry; Photorealistic authenticity — glassware, reactions, instruments look and behave like reality

**Kill Condition:** Scope creep (new lab types beyond 14, new instruments beyond list, multiplayer)

**Who It's For / What They Feel:** Chemistry students, hobbyist chemists, RPG players who want depth, simulation enthusiasts — feeling of mastery, discovery, real competence, scientific authenticity

**Games You Love / Don't:**
- Kerbal Space Program — physics simulation depth
- Factorio — complex systems, optimization
- Zachtronics games — puzzle synthesis, elegance
- GTA 5 — open world freedom, seamless travel, character switching
- RuneScape — skill progression mechanics (not name/brand)
- World of Warcraft — RPG progression systems, quest design
- Real simulation games — authenticity, no hand-holding
- Opus Magnum / SpaceChem — visual programming of chemical processes