# Athanor (Labcraft)

> First-principles chemistry simulation and laboratory mechanics engine built for Unreal Engine 5.4.

[![Engine](https://img.shields.io/badge/Unreal%20Engine-5.4-blue.svg)](https://www.unrealengine.com/)
[![Language](https://img.shields.io/badge/Language-C%2B%2B20-blue.svg)](https://isocpp.org/)
[![Physics](https://img.shields.io/badge/Physics-Chaos-orange.svg)](https://docs.unrealengine.com/5.4/en-US/chaos-physics-in-unreal-engine/)
[![License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

---

## Overview

**Athanor** (working title *Labcraft*) is a realistic chemistry simulation and laboratory RPG built in Unreal Engine 5.4 (C++). Rather than relying on simplified recipe lookups or scripted crafting nodes, Athanor calculates reactions from first-principles thermodynamics, differential rate equations, and analytical glassware mechanics.

The codebase is partitioned into decoupled engine modules:
- **`LabcraftReactionEngine`**: Pure numerical kinetics, Mayr-Patz electrophile/nucleophile reactivity, Clausius-Clapeyron phase transitions, Brønsted acid-base equilibria, a 3-node thermal boundary network, and a procedural catalog of over 250,000 compounds.
- **`Labcraft`**: Gameplay-layer physical glassware actors (`AGlasswareItemActor`), ASTM E676 standard taper ground-glass joint DAG assemblies (`AApparatusAssemblyActor`), Torricelli fluid outflow dynamics (`UTorricelliOutflowComponent`), dynamic composite center-of-mass shifts, and surface substrate reactivity.
- **`Shaders`**: USF shader implementations for Cauchy optical dispersion ($n(\lambda) = A + B/\lambda^2$), capillary meniscus normals, frosted ground-glass scattering, and thin-film solvent interference.

---

## Core Systems & Architecture

### 1. First-Principles Reaction Kinetics (`Source/LabcraftReactionEngine`)
- **Rate Law Integration**: 4th-order Runge-Kutta and adaptive Euler integration operating on dynamic reaction systems.
- **Mayr-Patz Reactivity**: Predicts rate constants without hardcoded lookups:
  $$\log_{10} k = s_N (N + E)$$
  where $N$ and $s_N$ characterize the nucleophile and $E$ is the electrophilicity parameter.
- **Phase Partitioning**: Continuous boiling point elevation and depression calculated via the Clausius-Clapeyron equation adjusted for ambient barometric pressure and altitude.
- **3-Node Thermal Network**: Solves heat transfer across mantle $\to$ vessel wall $\to$ bulk reaction liquid $\to$ ambient environment, modeling runaway exothermic boiling and thermal fracture.
- **Massive Compound Catalog**: Procedural generation and property estimation (molar mass, density, enthalpy of formation, $K_{sp}$) scaling to $> 250,000$ chemical species.

### 2. Physical Glassware & Apparatus DAG (`Source/Labcraft`)
- **ASTM E676 Standard Taper Joints**: Supports standard lab sizes (14/20, 19/22, 24/40, 29/42) and gender pairing.
- **Assembly DAG & Cycle Detection**: Complex multi-piece setups (distillation trains, reflux condensers, addition funnels) are represented as directed acyclic graphs validated via 3-color DFS cycle checks.
- **Dynamic Center-of-Mass & Placement**:
  $$\mathbf{R}_{\text{CoM}} = \frac{m_{\text{tare}}\mathbf{r}_{\text{tare}} + m_{\text{liq}}\mathbf{r}_{\text{liq}}}{m_{\text{tare}} + m_{\text{liq}}}$$
  Fluid mass dynamically pulls CoM downward and laterally during tilt. Chaos physics primitives are updated at a throttled 10 Hz rate to eliminate substepping hitching, with discrete force updates upon pour completion.
- **Slope & Friction Regimes**:
  - Stable upright placement on slopes $< 15^\circ$.
  - Tipping instability on slopes $\ge 15^\circ$.
  - Static-to-kinetic friction transition ($\mu_s \approx 0.325 \to \mu_k \approx 0.22$) on slopes $> 18^\circ$.
  - Unsupported round-bottom flasks roll and tip under gravity; cork ring support or retort stand clamping enforces stability.

### 3. Torricelli Fluid Dynamics & Two-Phase Transfers
- **Volumetric Outflow**:
  $$Q = C_d A_{\text{exit}} \sqrt{2 g h_{\text{eff}}}$$
- **Meniscus Pinning**: Capillary adhesion holds fluid until tilt exceeds dynamic spill threshold $+ 4^\circ$.
- **Two-Phase Atomicity**: Spilling and pouring utilize a reservation $\to$ commit pipeline preventing fluid mass loss or race conditions across frames.

### 4. Photorealistic Optical Shader Pipeline (`Shaders/`)
- Cauchy chromatic dispersion rendering physically accurate spectral transmission through borosilicate 3.3 glass.
- Young-Dupré contact angle modeling creating meniscus lip elevation and normal perturbation.
- Beckmann microfacet roughness ($\alpha \approx 0.28$) simulating frosted ground-glass taper surfaces.

---

## Directory Structure

```text
Athanor/
├── Source/
│   ├── Labcraft/                   # Gameplay actors, glassware DAG, Torricelli outflow
│   │   ├── Public/Glassware/
│   │   ├── Private/Glassware/
│   │   └── Private/Tests/          # Unreal Automation test suites
│   ├── LabcraftReactionEngine/     # Kinetic solvers, thermodynamics, chemical catalog
│   │   ├── Public/
│   │   ├── Private/
│   │   └── Private/Tests/
│   └── LabcraftEditor/             # Procedural asset generation commandlets
├── Shaders/                        # Optical glass USF shader modules
├── Content/                        # Unreal assets and materials
├── design/                         # Game design documents (GDDs), narrative arcs
│   ├── gdd/                        # Formal mechanical specifications
│   └── narrative/quests/           # 14 laboratory discipline quest arcs
├── production/                     # Production management
│   ├── epics/                      # Epic trackers and story breakdowns
│   └── session-state/              # active.md session checkpoint
├── tools/                          # Blender procedural asset generators
├── CLAUDE.md                       # Agent instructions and coding standards
└── project.yaml                    # Machine-readable project configuration
```

---

## Automation Testing

Automation tests are located under `Source/<Module>/Private/Tests/` using Unreal's `IMPLEMENT_SIMPLE_AUTOMATION_TEST` harness:

| Suite | Category | Focus |
|---|---|---|
| `ReactionEngineKineticsTest.cpp` | Kinetics | Runge-Kutta numerical integration, rate laws, temperature scaling |
| `ChemicalDatabaseTest.cpp` | Database | Procedural generation, functional group analysis, $K_{sp}$ estimation |
| `GlasswarePhysicsTest.cpp` | DAG / Assembly | ASTM taper joint connections, 3-color DFS cycle validation |
| `TorricelliOutflowTest.cpp` | Fluid Outflow | Dynamic spill threshold, capillary meniscus pinning, Torricelli discharge rate |
| `GlasswarePlacementTest.cpp` | Placement / CoM | Slope stability ($< 15^\circ$), static-to-kinetic friction ($> 18^\circ$), throttled CoM |

Run tests headlessly in Unreal Engine:
```bash
UnrealEditor-Cmd.exe "<ProjectPath>/Labcraft.uproject" -ExecCmds="Automation RunTests Labcraft." -nullrhi -unattended -nopause -testexit="Automation Test Results"
```

---

## Development Status & Roadmap

- [x] **Reaction Engine Foundation**: Kinetics, thermodynamics, 250k compound catalog.
- [x] **Glassware Physics — Story 001**: ASTM taper ground-glass joint DAG & cycle validation.
- [x] **Glassware Physics — Story 002**: Torricelli outflow, capillary pinning & two-phase transfers.
- [x] **Glassware Physics — Story 003**: Physical placement, slope stability & throttled center-of-mass.
- [ ] **Glassware Physics — Story 004**: Thermal shock, overpressure bursting & fracture spill integration.
- [ ] **Core Chemistry Apparatus**: Reflux condensers, distillation columns, vacuum adapters.
- [ ] **Analytical Equipment**: UV-Vis, 1H-NMR, GC-MS virtual instrument interfaces.

---

## License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.
