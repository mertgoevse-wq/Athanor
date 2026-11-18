# Reaction Engine

> **Status:** Draft
> **Last Updated:** 2026-11-17
> **Implements Pillars:** Scientific authenticity, Mastery, Recoverable failure, Discovery

## Summary

The Reaction Engine is the deterministic chemical simulation core of Labcraft. It models molecular kinetics, thermodynamic equilibria, 3-node thermal transport, phase transitions, and spectral generation across 10,000+ concurrent reaction vessels. The engine leverages a hybrid compute pipeline: non-stiff reactions and diffusion pools are evaluated in parallel via GPU compute shaders, while stiff ODE networks are solved on the CPU using adaptive BDF/LSODA algorithms. Integrated with an AI Bridge (Ollama/NIM/Antigravity) and local empirical heuristics, it predicts novel reaction outcomes, NMR/MS/IR spectra, and realistic hazard states without sacrificing real-time 60 FPS gameplay.

> **Quick reference** — Layer: `Foundation` · Priority: `MVP` · Key deps: `Glassware Physics`, `Inventory System`, `Analytical Instruments`, `Safety & Accidents`

---

## 1. Overview

The Reaction Engine provides an authoritative, physically grounded simulation of chemical reactions ranging from microscale test tubes to industrial flow reactors. The system combines deterministic fixed-tick ODE integration (1 ms sub-stepping, 10 ms sync frame) with an extensible compound registry holding over 50,000 empirical and curated molecules (sourced from PubChem, NIST, Reaxys, and curated PiHKAL/TiHKAL pathways). A 3-node thermal model accounts for conduction across container walls, ambient convection, and reaction enthalpy ($\Delta H_{rxn}$), driving physical phenomena such as boiling, crystallization, peroxide accumulation, thermal runaway, and vacuum implosion.

---

## 2. Player Fantasy

- **Scientific Authenticity:** Players interact with genuine physical chemistry—stoichiometry, activation energies, equilibrium constants, and spectral data reflect peer-reviewed literature rather than arbitrary crafting timers.
- **Mastery:** Deep understanding of thermodynamics, solvent effects, catalyst turnover, and temperature ramping allows players to optimize yields, suppress side-products, and achieve 99%+ purities.
- **Recoverable Failure:** Accidents (explosions, runaway exothermic spikes, toxic gas releases) are simulated systematically with dynamic physical consequences, hospitalisation, and facility remediation rather than abrupt "Game Over" screens.
- **Discovery:** Players explore uncatalogued reaction spaces and novel synthetic pathways, validated dynamically through heuristic fallbacks and an LLM-assisted AI Bridge.

---

## 3. Detailed Rules

### 3.1 Hybrid Kinetic Solvers
The engine dynamically classifies reaction systems based on stiffness, molecule count, and physical mechanism, routing them to one of six specialized solver backends:
1. **ArrheniusAnalytic:** Closed-form exponential decay solver for isolated non-equilibrium first- and second-order irreversible reactions where analytical integrals exist.
2. **CVODE_BDF:** Implicit Backward Differentiation Formula solver for stiff, multi-step reversible equilibria ($A \rightleftharpoons B \rightleftharpoons C$) requiring Jacobian updates.
3. **LSODA_Auto:** Adaptive ODE solver that switches automatically between non-stiff Adams-Moulton predictor-corrector and stiff BDF methods based on stiffness detection.
4. **GillespieSSA:** Stochastic Simulation Algorithm for discrete low-copy-number molecular regimes ($N < 1000$ molecules in micro-droplets or cell-free systems) preserving Poisson noise.
5. **MarcusAnalytic:** Semi-classical electron transfer rate calculation accounting for reorganization energy ($\lambda$) and driving force ($\Delta G^\circ$), capturing normal and inverted region kinetics.
6. **MichaelisMenten:** Quasi-steady-state enzyme kinetics supporting competitive, uncompetitive, and non-competitive inhibitor binding profiles.

### 3.2 Thermodynamic & Activity Models
- **Standard Enthalpy & Free Energy:** Standard reaction parameters ($\Delta H^\circ_{rxn}$, $\Delta G^\circ_{rxn}$) are derived at 298.15 K from standard molar enthalpies of formation ($\Delta H^\circ_f$) and Gibbs free energies ($\Delta G^\circ_f$).
- **Temperature Dependence:** The equilibrium constant $K_{eq}(T)$ shifts according to the integrated Van 't Hoff equation across the valid operational temperature domain.
- **Non-Ideal Electrolytes:** Ion activity coefficients ($\gamma_\pm$) are determined via the Debye-Hückel limiting law for ionic strengths $I < 0.1\text{ M}$, transitioning to the extended Debye-Hückel and Pitzer models for concentrated electrolyte solutions ($I \ge 0.1\text{ M}$).
- **Vapor-Liquid Equilibrium (VLE):** Non-ideal multi-component solvent mixtures calculate bubble points and vapor compositions via Modified Raoult's Law paired with UNIFAC-Dortmund group-contribution activity coefficients, faithfully modeling azeotropes (e.g., 95.6% ethanol-water).

### 3.3 3-Node Thermal Model
Every reaction vessel features a 3-node thermal boundary network:
- **Node 1 ($T_{fluid}$):** Bulk liquid core, heated by reaction enthalpy ($\sum r_i (-\Delta H_i)$) and internal heat exchange.
- **Node 2 ($T_{glass,in}$ / $T_{glass,out}$):** Vessel wall boundary tracking radial temperature gradients and thermal stress.
- **Node 3 ($T_{env}$):** Surrounding environment (hotplate oil bath, heating mantle, cryo-bath, or ambient lab air).
Heat flux across nodes incorporates convective film coefficients ($h_{int}, h_{ext}$) and wall conduction ($k_{glass}/d_{wall}$). A thermal shock event is triggered whenever localized wall temperature rates $|dT_{glass}/dt|$ exceed $50\ ^\circ\text{C/s}$. Critical external buckling pressure under vacuum is evaluated continuously to simulate vessel implosion.

### 3.4 Reaction Quality & Skill Rewards
Upon completion or workup of an experiment, a composite Reaction Quality metric ($Q \in [0, 100]$) is computed:
$$Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$$
where $Y$ is isolated yield percentage, $P$ is chemical purity, $S$ is procedural safety stability, $N$ is pathway novelty, and $E$ is equipment handling quality. $Q$ directly weights character skill experience accumulation ($X_{raw}$).

### 3.5 AI Bridge & Prediction Fallback Hierarchy
For synthetic routes or novel molecules lacking literature kinetic constants in the local database:
1. **Tier 1 (Empirical Group Contribution):** Benson group increments and Joback method estimate thermodynamic and rate constants locally in $< 1\text{ ms}$.
2. **Tier 2 (Structural Analogue Transfer):** Tanimoto similarity search ($\ge 0.85$ fingerprint match) extracts nearest reaction parameters.
3. **Tier 3 (AI Bridge Inference):** Asynchronous query to local ChemLLM via Ollama (fallback to NVIDIA NIM or Antigravity), returning predicted rate constants and spectral shifts.
4. **Tier 4 (Conservative Default):** Safe baseline parameters ($A = 10^{13}\text{ s}^{-1}, E_a = 80\text{ kJ/mol}$) with uncertainty warning flags.
Hallucination filters automatically intercept and reject unphysical predictions (e.g., $^1\text{H}$ chemical shifts $> 20\text{ ppm}$ for aliphatic protons).

### 3.6 GPU Compute Acceleration & Determinism
Massive non-stiff systems (e.g., 10,000 ambient reaction vessels or open-world chemical spill pools) are simulated on the GPU using HLSL compute shaders. Execution maintains frame-exact determinism:
- Fixed-tick delta time ($\Delta t = 10\text{ ms}$).
- Seeded pseudo-random streams for stochastic Gillespie algorithms.
- 60-frame state checksum verification for client-host multiplayer synchronization and seamless rollback rewind (up to 300 seconds).

### 3.7 250,000+ Chemical Substance Database Architecture
The simulation indexes over 250,000 authentic chemical species derived from PubChem, NIST Chemistry WebBook, ChEMBL, and Reaxys. Each compound is represented by an immutable `FChemicalEntityRecord`:
1. **Structural Identifiers:** Canonical InChIKey (primary hash), canonical SMILES, Hill formula, IUPAC name, CAS registry number.
2. **Thermodynamic Constants:** Standard enthalpy of formation ($\Delta H^\circ_f$), Gibbs free energy of formation ($\Delta G^\circ_f$), standard molar entropy ($S^\circ$), 7-parameter Shomate heat capacity polynomial coefficients ($A, B, C, D, E, F, G$), normal boiling point ($T_b$), melting point ($T_m$), enthalpy of vaporization ($\Delta H_{vap}$), critical temperature ($T_c$) and pressure ($P_c$).
3. **Physical & Transport Properties:** Temperature-dependent density $\rho(T)$, dynamic viscosity $\mu(T)$, dielectric constant $\epsilon_r$, refractive index $n_D$, surface tension $\gamma$, water solubility $S_{H2O}(T)$, octanol-water partition coefficient ($\log P_{ow}$).
4. **Electronic & Reactivity Descriptors:** $pK_a$ series, standard reduction potentials $E^\circ$, Mayr electrophilicity ($E$) and nucleophilicity ($N, s_N$), frontier orbital energies ($E_{HOMO}, E_{LUMO}$), GHS hazard codes, and auto-ignition temperature.
5. **Coverage Spectrum:** Comprehensive representation of all 118 chemical elements, inorganic acids, bases, coordination complexes, mineral salts (nitrates, sulfates, halides, perchlorates, cyanides, fulminates), organometallics, and broad organic families (alkanes to complex polycyclic alkaloids and peptide biopolymers).

### 3.8 Unscripted Sandbox Reactivity Engine
Players are not confined to pre-authored static recipe trees. When any arbitrary combination of chemicals is brought into contact, the engine executes dynamic first-principles chemical reasoning:
1. **Proton Transfer Matrix ($pK_a$ Driven):**
   Proton exchange equilibria between all Brønsted acid and base pairs are resolved in $< 0.1\text{ ms}$. If $\Delta pK_a = pK_a(\text{base}\cdot\text{H}^+) - pK_a(\text{acid}) > 0$, forward neutralization is spontaneous, generating reaction enthalpy $\Delta H_{neut}$ and dynamic pH shifts.
2. **Bimolecular Electrophile-Nucleophile Coupling (Mayr-Patz Model):**
   Organic coupling rates for unprecedented mixtures are evaluated via Mayr's linear free energy relationship:
   $$\log k = s_N (N + E)$$
   Reaction products and activation energies are predicted dynamically based on recognized reactive functional groups (e.g. carbonyls, amines, enols, alkyl halides).
3. **Precipitation & Solubility Product ($K_{sp}$):**
   Ionic mixtures evaluate instantaneous ion activity products $Q_{sp}$. When $Q_{sp} > K_{sp}(T)$, crystalline precipitate nucleation is computed, stripping ions from solution and driving equilibria via Le Chatelier's principle.
4. **Headspace Gas Phase Disengagement:**
   Products with vapor pressure exceeding headspace partial pressure disengage from liquid phase according to Henry's law:
   $$c_i = H_i(T) \cdot P_i$$
   Supersaturation ($c_i > H_i P_i$) generates visual effervescence (Niagara bubbling) and increases closed vessel pressure $P_{internal} = P_{initial} + \frac{n_{gas} R T}{V_{headspace}}$.

---

## 4. Formulas

### 4.1 Kinetic Rate Constants
**Arrhenius Equation:**
$$k(T) = A \cdot \exp\left(-\frac{E_a}{R T}\right)$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $k(T)$ | float64 | $> 0\text{ s}^{-1}\text{ or M}^{-1}\text{s}^{-1}$ | Output | Temperature-dependent rate constant |
| $A$ | float64 | $10^8 - 10^{16}$ | Database | Pre-exponential frequency factor |
| $E_a$ | float64 | $20 - 300\text{ kJ/mol}$ | Database | Activation energy |
| $R$ | float64 | $8.314462618\text{ J/(mol}\cdot\text{K)}$ | Constant | Universal gas constant |
| $T$ | float64 | $77 - 1500\text{ K}$ | Thermal Model | Absolute fluid temperature |

**Marcus Electron Transfer:**
$$k_{ET} = \frac{2\pi}{\hbar} |H_{AB}|^2 \frac{1}{\sqrt{4\pi \lambda k_B T}} \exp\left(-\frac{(\Delta G^\circ + \lambda)^2}{4\lambda k_B T}\right)$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $k_{ET}$ | float64 | $> 0\text{ s}^{-1}$ | Output | Electron transfer rate constant |
| $H_{AB}$ | float64 | $0.001 - 0.1\text{ eV}$ | Molecule Spec | Electronic coupling matrix element |
| $\lambda$ | float64 | $0.2 - 2.0\text{ eV}$ | Solvent/Molecule | Nuclear reorganization energy |
| $\Delta G^\circ$ | float64 | $-3.0 - +1.0\text{ eV}$ | Thermo Calc | Standard reaction Gibbs free energy |
| $k_B$ | float64 | $8.617333262\times 10^{-5}\text{ eV/K}$ | Constant | Boltzmann constant |

**Michaelis-Menten Enzyme Kinetics with Competitive Inhibition:**
$$v = \frac{V_{max} [S]}{K_m \left(1 + \frac{[I]}{K_i}\right) + [S]}$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $v$ | float64 | $\ge 0\text{ M/s}$ | Output | Initial reaction velocity |
| $V_{max}$ | float64 | $10^{-6} - 1.0\text{ M/s}$ | Enzyme Data | Maximum enzymatic velocity |
| $[S]$ | float64 | $\ge 0\text{ M}$ | Inventory/Reactor | Substrate concentration |
| $K_m$ | float64 | $10^{-6} - 10^{-1}\text{ M}$ | Enzyme Data | Michaelis constant |
| $[I]$ | float64 | $\ge 0\text{ M}$ | Inventory/Reactor | Inhibitor concentration |
| $K_i$ | float64 | $10^{-8} - 10^{-2}\text{ M}$ | Enzyme Data | Inhibitor dissociation constant |

### 4.2 3-Node Thermal Energy Balance
$$\rho V C_p \frac{dT_{fluid}}{dt} = \sum_{i} r_i (-\Delta H_i) - U A (T_{fluid} - T_{glass})$$
$$m_{glass} C_{p,glass} \frac{dT_{glass}}{dt} = U A (T_{fluid} - T_{glass}) - h_{ext} A_{ext} (T_{glass} - T_{env})$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $\rho$ | float64 | $0.5 - 2.5\text{ g/cm}^3$ | Mixture Calc | Bulk fluid density |
| $V$ | float64 | $0.001 - 100\text{ L}$ | Vessel State | Liquid volume |
| $C_p$ | float64 | $1.0 - 4.5\text{ J/(g}\cdot\text{K)}$ | Mixture Calc | Specific heat capacity of liquid |
| $r_i$ | float64 | $\ge 0\text{ mol/(L}\cdot\text{s)}$ | Kinetic Solver | Rate of reaction $i$ |
| $-\Delta H_i$ | float64 | $-500 - +500\text{ kJ/mol}$ | Thermo Data | Enthalpy of reaction $i$ |
| $U$ | float64 | $50 - 500\text{ W/(m}^2\cdot\text{K)}$ | Physical Model | Overall heat transfer coefficient |
| $A$ | float64 | $0.001 - 5.0\text{ m}^2$ | Geometry | Contact wetted surface area |

### 4.3 Critical Buckling Pressure (Vacuum Implosion)
$$P_{critical} = \frac{2 E}{1 - \nu^2} \left(\frac{d_{wall}}{2 R_{vessel}}\right)^3$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $P_{critical}$ | float64 | $0.01 - 5.0\text{ bar}$ | Output | Critical external collapse pressure |
| $E$ | float64 | $60 - 75\text{ GPa}$ | Material Spec | Young's modulus (Borosilicate 3.3 = 64 GPa) |
| $\nu$ | float64 | $0.18 - 0.22$ | Material Spec | Poisson's ratio (Borosilicate = 0.20) |
| $d_{wall}$ | float64 | $1.0 - 8.0\text{ mm}$ | Vessel Spec | Glassware wall thickness |
| $R_{vessel}$ | float64 | $10 - 250\text{ mm}$ | Vessel Spec | External vessel radius |

### 4.4 Reaction Quality & Skill Experience
$$Q = 0.40 Y + 0.30 P + 0.15 S + 0.10 N + 0.05 E$$
$$X_{raw} = \lfloor A \cdot (Q / 100) \cdot D \cdot F_n \cdot V \rfloor$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $Q$ | float64 | $0 - 100$ | Calculated | Composite reaction quality score |
| $Y$ | float64 | $0 - 100\%$ | Reaction Calc | Isolated chemical yield |
| $P$ | float64 | $0 - 100\%$ | Analytical Calc | Chemical purity of desired target |
| $S$ | float64 | $0 - 100$ | Safety Model | Procedural safety score (penalized by hazards) |
| $N$ | float64 | $0 - 100$ | Quest/Database | Novelty factor (first-time completion bonus) |
| $E$ | float64 | $0 - 100$ | Player Input | Experiment precision / handling metric |
| $X_{raw}$ | int64 | $0 - 50,000$ | Output | Raw skill experience awarded |
| $A$ | float64 | $10 - 500$ | Skill Tier | Baseline XP scaling constant |
| $D$ | float64 | $1.0 - 5.0$ | Recipe Data | Reaction difficulty factor |
| $F_n$ | float64 | $1.0 - 20.0$ | Discipline Data | Discipline frequency factor |
| $V$ | float64 | $1.0 - 10.0$ | Economy Data | Value factor of target compound |

### 4.5 Unscripted Electrophile-Nucleophile Coupling (Mayr-Patz)
$$\log_{10} k(20^\circ\text{C}) = s_N (N + E)$$
$$k(T) = 10^{s_N(N + E)} \cdot \exp\left(-\frac{E_a}{R}\left(\frac{1}{T} - \frac{1}{293.15}\right)\right)$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $k(T)$ | float64 | $\ge 0\text{ M}^{-1}\text{s}^{-1}$ | Output | Bimolecular coupling rate constant |
| $s_N$ | float64 | $0.5 - 1.5$ | Nucleophile Data | Nucleophile-specific slope parameter |
| $N$ | float64 | $-10.0 - +30.0$ | Nucleophile Data | Mayr nucleophilicity parameter |
| $E$ | float64 | $-25.0 - +10.0$ | Electrophile Data | Mayr electrophilicity parameter |
| $E_a$ | float64 | $10 - 120\text{ kJ/mol}$ | Calculated | Intrinsic activation barrier derived from Marcus theory |
| $T$ | float64 | $250 - 500\text{ K}$ | Thermal Model | Reaction temperature |

### 4.6 Headspace Pressurization & Gas Evolution (Henry's Law)
$$P_{headspace} = P_{initial} + \frac{n_{gas,evolved} \cdot R \cdot T}{V_{headspace}}$$
$$\frac{dn_{gas}}{dt} = k_{mass\_transfer} \cdot A_{surface} \cdot \left(c_{liquid} - H_i(T) \cdot P_i\right)$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $P_{headspace}$ | float64 | $0.0 - 100.0\text{ bar}$ | Output | Total gas pressure in sealed vessel headspace |
| $n_{gas,evolved}$ | float64 | $\ge 0\text{ mol}$ | Reaction Calc | Total accumulated moles of evolved gaseous products |
| $V_{headspace}$ | float64 | $0.001 - 50.0\text{ L}$ | Vessel Geometry | Free gas headspace volume ($V_{vessel} - V_{liquid}$) |
| $c_{liquid}$ | float64 | $\ge 0\text{ M}$ | Liquid Phase | Dissolved gas concentration |
| $H_i(T)$ | float64 | positive | Gas Property | Temperature-adjusted Henry's law solubility constant |
| $P_i$ | float64 | $\ge 0\text{ Pa}$ | Headspace | Partial pressure of species $i$ in headspace |


---

## 5. Edge Cases

- **Stiff System Divergence:** If an explicit solver detects integration error $> 10^{-4}$ or negative species concentrations, integration immediately halts, rolls back $\Delta t$, and re-dispatches to `CVODE_BDF`.
- **Missing Reaction Parameters:** When a player attempts an uncatalogued reaction, the engine resolves parameters using the 4-tier fallback hierarchy (Group Contribution $\rightarrow$ Analogue $\rightarrow$ AI Bridge $\rightarrow$ Default).
- **AI Hallucinations:** Any predicted physical parameters exceeding empirical physical bounds (e.g., $E_a < 0$, NMR shifts $> 20\text{ ppm}$ aliphatic, yields $> 100\%$) trigger `AIBridgeHallucinationEvent` and fall back to local heuristics.
- **GPU Out-Of-Memory (OOM):** If GPU batch allocation fails, the engine halves the dispatch batch size (e.g., $2048 \rightarrow 1024$) and retries; persistent failure invokes `GPUFallbackEvent`, transferring workloads to CPU multithreaded SIMD.
- **Thermal Runaway in Novice Mode:** In Novice mode, thermal runaway prompts an automatic coolant interlock activation, while Expert mode grants a 5-second manual quenching window before explosive rupture occurs.
- **Save File Version Migration:** When loading saves across engine versions, deprecated or remapped chemical compound IDs trigger `DeprecatedCompoundEvent`, substituting the closest structural analogue (Tanimoto $\ge 0.90$) and notifying the player.

---

## 6. Dependencies

- **Upstream (Depends on):**
  - `Glassware Physics` (`design/gdd/glassware-physics.md`) — supplies vessel geometries, tare mass, volume limits, heat transfer coefficients, and breakage/implosion thresholds.
  - `Inventory System` (`design/gdd/inventory-system.md`) — provides reagent availability, purity levels, consumption transactions, and product storage.
- **Downstream (Depended on by):**
  - `World Chemistry` (`design/gdd/world-chemistry.md`) — receives spilled chemical mixtures, concentrations, and exothermic states to simulate open-world surface interactions.
  - `Analytical Instruments` (`design/gdd/analytical-instruments.md`) — queries reaction mixture snapshots (mole fractions, species IDs) to synthesize realistic NMR, MS, IR, and UV spectra.
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — ingests runaway events, overpressures, toxic releases, and exothermic fires to apply player contamination and facility damage.
  - `Skill Progression` (`design/gdd/skill-progression.md`) — consumes Reaction Quality $Q$ to award skill XP across the 14 discipline trees.
  - `Storyline & Quests` (`design/gdd/storyline-quests.md`) — verifies objective completion based on target molecule identity, yield, and purity thresholds.

---

## 7. Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `FixedTickDeltaTime` | float64 | $0.010\text{ s}$ | $0.001 - 0.033\text{ s}$ | Simulation precision vs. CPU/GPU compute budget |
| `ThermalShockThreshold` | float64 | $50.0\ ^\circ\text{C/s}$ | $20.0 - 150.0\ ^\circ\text{C/s}$ | Sensitivity of glassware fracture to rapid heating/cooling |
| `RunawayExothermRatio` | float64 | $1.50$ | $1.10 - 3.00$ | Ratio of $Q_{gen}/Q_{rem}$ required to trigger runaway warnings |
| `PeroxideExplosionMolarity` | float64 | $0.10\text{ M}$ | $0.05 - 0.50\text{ M}$ | Ether peroxide concentration threshold causing detonation upon mechanical shock |
| `MaxTimeAcceleration` | float64 | $1000.0\times$ | $1.0 - 10000.0\times$ | Upper speed-up limit for long synthetic refluxes or fermentations |
| `AIBridgeTimeoutSeconds` | float64 | $30.0\text{ s}$ | $5.0 - 120.0\text{ s}$ | Maximum wait before falling back to local empirical heuristics |
| `GPUBatchSizeLimit` | int32 | $2048$ | $256 - 8192$ | Number of concurrent vessel reactions grouped per GPU dispatch |

---

## Acceptance Criteria

### 8.1 Kinetic Solver Correctness

**GIVEN** a first-order reaction with known Arrhenius parameters (A = 1e13 s⁻¹, Ea = 75 kJ/mol) at 350 K  
**WHEN** the ArrheniusAnalytic solver runs for 1000 simulated seconds  
**THEN** the computed rate constant k = 0.0247 s⁻¹ (±1e-6 relative error) and species concentration matches analytical solution C(t) = C₀×exp(-kt) within 1e-6 relative error at all output times

**GIVEN** a reversible reaction A ⇌ B with kf = 0.1 s⁻¹, kr = 0.05 s⁻¹, initial [A] = 1.0 M, [B] = 0  
**WHEN** CVODE_BDF integrates to equilibrium (t = 100 s)  
**THEN** [A]_eq = 0.333 M, [B]_eq = 0.667 M (Keq = 2.0) within 1e-5 absolute error; mass conserved Σ[A]+[B] = 1.0 M ±1e-12

**GIVEN** a stiff system: A → B (k=1e6 s⁻¹), B → C (k=1e-2 s⁻¹), initial [A]=1M  
**WHEN** LSODA_Auto integrates 0–10 s with reltol=1e-6, abstol=1e-12  
**THEN** solver automatically selects BDF method; [B] peak at t≈1μs captured; final [C] = 0.99999 M ±1e-5; no negative concentrations; step count < 5000

**GIVEN** a low-molecule-count reaction (N_A = 500, N_B = 500, volume = 1e-18 L) with k = 1e9 M⁻¹s⁻¹  
**WHEN** GillespieSSA runs 1000 trajectories to t = 1 ms  
**THEN** mean product count matches deterministic solution within 95% CI; distribution is Poisson-like; zero negative populations; per-trajectory seed deterministic

**GIVEN** Marcus electron transfer: λ = 1.2 eV, ΔG° = -0.8 eV, H_AB = 0.01 eV, T = 298 K  
**WHEN** MarcusAnalytic computes k_ET  
**THEN** k_ET = 1.23e10 s⁻¹ (±2% vs. reference implementation); inverted region behavior verified at ΔG° = -2.5 eV

**GIVEN** enzymatic reaction: Vmax = 1e-3 M/s, Km = 1e-4 M, [S]₀ = 1e-3 M, competitive inhibitor [I] = 1e-4 M, Ki = 5e-5 M  
**WHEN** MichaelisMenten solver runs with inhibition  
**THEN** initial rate v₀ = 3.33e-4 M/s (±1e-6); progress curve matches integrated form; product at t=100s = 0.033 M (±1e-4)

### 8.2 Thermodynamic Consistency

**GIVEN** reaction: 2 H₂ + O₂ → 2 H₂O(l) at 298 K, 1 bar with standard formation data  
**WHEN** ΔG°_rxn computed from species ΔG°_f  
**THEN** ΔG°_rxn = -474.4 kJ/mol (±0.1 kJ/mol vs. NIST); K_eq = 1.3e83; reaction goes to completion

**GIVEN** esterification equilibrium: AcOH + EtOH ⇌ EtOAc + H₂O, ΔH° = -5 kJ/mol, initial 1M each  
**WHEN** Van't Hoff computes K at 298K, 323K, 373K  
**THEN** K(298)=4.0, K(323)=3.2, K(373)=2.5 (exothermic → K decreases with T); lnK vs 1/T linear with slope -ΔH°/R

**GIVEN** 0.1 M NaCl solution at 298 K  
**WHEN** Debye-Hückel computes γ_Na, γ_Cl  
**THEN** γ± = 0.778 (±0.005 vs. literature); I = 0.1 M; extended DH gives γ± = 0.765

**GIVEN** 3 M H₂SO₄ at 298 K  
**WHEN** Pitzer model computes water activity  
**THEN** a_w = 0.72 (±0.02 vs. experimental); osmotic coefficient φ = 0.85

**GIVEN** binary mixture: acetone (1) + chloroform (2), x₁ = 0.5, 298 K  
**WHEN** UNIFAC-Dortmund computes γ₁, γ₂  
**THEN** γ₁ = 0.82, γ₂ = 0.78 (±0.03 vs. literature); negative deviation from Raoult (H-bonding)

**GIVEN** ethanol-water at 1 atm, x_EtOH = 0.1  
**WHEN** Modified Raoult VLE computes bubble point  
**THEN** T_bubble = 368.2 K (±0.5 K); y_EtOH = 0.44; azeotrope at x=0.89, T=351.4 K reproduced

### 8.3 Thermal Model Accuracy

**GIVEN** 500 mL water in 250 mL round-bottom flask, oil bath at 373 K, stirrer 500 RPM  
**WHEN** 3-node thermal model runs 600 s simulated time  
**THEN** T_fluid reaches 353 K (±2 K) at steady state; T_glass_inner = 360 K, T_glass_outer = 358 K; heat flux Q = 120 W (±10 W)

**GIVEN** same setup, oil bath stepped from 293 K to 373 K at t=0  
**WHEN** thermal model runs with dT/dt tracking  
**THEN** dT_glass/dt max = 12 °C/s (below 50 °C/s shock threshold); no breakage event; T_fluid lag ≈ 30 s behind bath

**GIVEN** 100 mL ether in flask, vacuum applied (P_ext = 0.01 bar), T_glass = 350 K  
**WHEN** vacuum implosion criterion checked  
**THEN** P_critical = 0.15 bar (for R=30mm, d=2mm); P_ext - P_int = 0.99 bar > P_critical → ImplosionEvent triggered; glassware destroyed

**GIVEN** exothermic reaction: ΔH = -200 kJ/mol, 1 mol reactant, 0.5 L solvent, Cp = 2.5 kJ/kgK, no cooling  
**WHEN** energy balance runs adiabatic  
**THEN** ΔT = 160 K; T_final = 453 K; thermal runaway detected (dT/dt > 10 °C/s, Q_gen/Q_rem > 1.5)

### 8.4 Side Reaction & Safety Events

**GIVEN** ether stored 48h in-game at 298 K, air headspace, clear glass  
**WHEN** peroxide formation kinetics run  
**THEN** [peroxide] = 0.05 M; below explosion threshold (0.1 M); test strip shows faint positive

**GIVEN** same ether, disturbed (mechanical shock) at [peroxide] = 0.15 M  
**WHEN** explosion risk evaluated  
**THEN** ExplosionRiskEvent → DetonationEvent; vessel destroyed; shrapnel radius 3m; overpressure 2 bar at 1m

**GIVEN** reaction with Q_gen = 500 W, cooling capacity = 200 W, T rising at 15 °C/s  
**WHEN** thermal runaway detection runs  
**THEN** ThermalRunawayEvent triggered; Novice mode: auto-quench activates (95% heat removal), T stabilizes; Expert mode: 5s player window, then runaway continues if no action

**GIVEN** styrene (1M) + AIBN (0.01M) at 353 K  
**WHEN** polymerization side reaction runs  
**THEN** conversion vs time matches literature; viscosity at 30% conversion = 500× initial; gelation at 35% → GelationEvent; vessel unusable

**GIVEN** NaN₃ + CuSO₄ mixed accidentally in aqueous solution  
**WHEN** incompatibility check runs  
**THEN** IncompatibilityEvent → Cu₃N₂ precipitate + N₂ gas evolution; toxicity alert (azide); gas dispersion modeled

### 8.5 Yield, Purity & Spectral Output

**GIVEN** reaction A + B → C, 1 mol A, 1 mol B, 90% conversion, 5% side product D  
**WHEN** yield/purity computed  
**THEN** Y_stoich = 90%; Y_kin(∞) = 90%; Selectivity_C/D = 18:1; Purity_C = 94.7%; Impurity_D = 5.3%

**GIVEN** chiral synthesis: 1 mol racemic substrate, kinetic resolution with E = 50, 50% conversion  
**WHEN** ee computed  
**THEN** ee_product = 96%; ee_recovered_substrate = 96%; matches (E-1)/(E+1) formula

**GIVEN** aspirin (acetylsalicylic acid) 0.1 M in CDCl₃, 600 MHz  
**WHEN** ¹H-NMR prediction requested (local heuristic)  
**THEN** peaks at: 2.31 ppm (s, 3H, COCH₃), 7.0-8.1 ppm (m, 4H, aromatic), 11-12 ppm (br s, 1H, COOH); shifts ±0.05 ppm vs. experimental

**GIVEN** same sample, MS EI requested  
**WHEN** MS fragmentation runs  
**THEN** M⁺• at m/z 180; major fragments: 138 (loss of CH₃CO), 120 (loss of CO₂), 92, 64; relative intensities within 20% of NIST

**GIVEN** same sample, IR requested  
**WHEN** IR prediction runs  
**THEN** peaks at: 1750 cm⁻¹ (ester C=O), 1690 cm⁻¹ (acid C=O), 1200-1300 (C-O), 3000-3500 broad (OH); ±15 cm⁻¹ vs. experimental

**GIVEN** AI Bridge spectral prediction for novel compound (not in cache)  
**WHEN** async request completes  
**THEN** local heuristic returned immediately (<10ms); AI result arrives <30s; cached; discrepancy >10% → PredictionDiscrepancyEvent logged

### 8.6 Data Integrity & Edge Handling

**GIVEN** reaction with missing kinetic parameters in database  
**WHEN** solver selection runs  
**THEN** fallback hierarchy applied: 1) group contribution estimate → EstimatedKinetics flag, 2) analog reaction → AnalogKinetics flag, 3) AI Bridge → AIKinetics flag, 4) default A=1e13/Ea=80 → DefaultKinetics flag; result marked HighlyUncertain

**GIVEN** compound with invalid SMILES imported  
**WHEN** validation runs  
**THEN** InvalidSMILESEvent; import rejected; error logged with line number; structure editor shows error highlight

**GIVEN** two distinct structures with same InChIKey (simulated collision)  
**WHEN** registry loads  
**THEN** InChIKeyCollisionEvent; full InChI used as true key; both entries accessible; audit log written

**GIVEN** save file from v1.2 loaded in v1.5  
**WHEN** migration pipeline runs  
**THEN** v1.2→v1.3→v1.4→v1.5 transformations applied; new compounds added; deprecated remapped; player sees "Database updated: 1,247 new compounds, 23 parameters revised"

**GIVEN** checkpoint file truncated (disk full during write)  
**WHEN** load attempted  
**THEN** CheckpointCorruptedEvent; fallback to previous checkpoint (t-60s); reaction progress lost, inventory/skills preserved; notification shown

### 8.7 AI Bridge Reliability

**GIVEN** Ollama returns malformed JSON (missing required field)  
**WHEN** response parsed  
**THEN** AIBridgeSchemaError; retry once with temperature 0.01; second failure → local heuristic; raw response logged

**GIVEN** AI predicts ¹H shift at 25 ppm for aliphatic proton  
**WHEN** validation layer runs  
**THEN** AIBridgeHallucinationEvent; shift > 20 ppm rejected; fallback to local heuristic; logged for model improvement

**GIVEN** Ollama timeout (30s), NIM rate limited (40 RPM), Antigravity auth expired  
**WHEN** all providers fail  
**THEN** AIBridgeAllProvidersDown; full local mode; banner "AI inference offline — using local models"; all predictions from heuristic tables

**GIVEN** cache hit for spectral prediction (TTL 7 days)  
**WHEN** same molecule/conditions requested  
**THEN** cached result returned instantly (<1ms); no network call; stale check passes

### 8.8 GPU Acceleration Correctness

**GIVEN** 1000 independent first-order reactions, random k ∈ [0.001, 1000] s⁻¹, random [A]₀ ∈ [0.001, 10] M  
**WHEN** GPU compute shader runs 100 steps (dt=0.01s)  
**THEN** results match CPU reference (CVODE) within 1e-4 relative error for all species; batch completes < 5ms on Iris Xe; no OOM

**GIVEN** GPU VRAM exhausted (batch size 2048 on 1GB VRAM)  
**WHEN** dispatch fails  
**THEN** GPUOOMEvent; batch halved to 1024, retry; success → GPUFallbackEvent not triggered; if still fails → GPUFallbackEvent → CPU SIMD

**GIVEN** GPU driver crash (simulated TDR)  
**WHEN** device removed  
**THEN** GPUTDREvent; immediate CPU fallback; compute pipeline reinitialized next frame; brief stutter < 200ms; notification shown

**GIVEN** Intel Iris Xe detected (integrated GPU)  
**WHEN** backend selection runs  
**THEN** batch cap 512; shared memory monitored; if system RAM < 8GB → GPU disabled, CPU only

### 8.9 Performance Targets

**GIVEN** 10,000 concurrent reactions (mixed stiff/non-stiff, 5 species avg) at 1000× time acceleration  
**WHEN** engine runs 1 frame (16.6ms budget)  
**THEN** frame time < 16.6ms (60fps maintained); GPU batch processes 8000 reactions in 8ms; CPU handles 2000 stiff in 6ms; total < 14ms

**GIVEN** single reaction (typical organic synthesis, 10 species, stiff)  
**WHEN** solver step called  
**THEN** latency < 1ms (including solver, thermal, side reaction checks); 99th percentile < 2ms

**GIVEN** maximum load: 15,000 reactions, full spectral prediction queue (100 pending)  
**WHEN** memory profiler runs  
**THEN** total reaction engine memory < 500MB (registry 120MB, states 80MB, GPU buffers 200MB, cache 50MB, overhead 50MB)

**GIVEN** time acceleration changed 1× → 1000× → 1× rapidly  
**WHEN** engine adapts  
**THEN** no frame drops > 33ms; deterministic results identical at same simulation time regardless of acceleration path

**GIVEN** rewind 300s (5 min) from checkpoint  
**WHEN** rewind executed  
**THEN** state reconstructed in < 500ms; simulation bit-identical to forward run; checkpoints every 60 frames (1s)

### 8.10 Cross-System Integration

**GIVEN** reaction running in 500mL flask, oil bath at 373K, stirrer 800 RPM  
**WHEN** glassware physics queried  
**THEN** Glassware receives T_fluid, T_glass_inner, T_glass_outer each frame; returns stress, breakage probability, visual params; breakage → Reaction Engine receives volume=0, contents spill, SafetyEvent

**GIVEN** reaction consumes 50g benzaldehyde (density 1.04 g/mL) from 100mL bottle  
**WHEN** Inventory.ConsumeReagent called  
**THEN** mass deducted (50g), volume deducted (48mL), bottle now 52mL; if insufficient → ReactionEngine pauses, MissingReagentEvent

**GIVEN** reaction produces 45g product (90% yield), 5g impurity  
**WHEN** Inventory.ProduceProduct called  
**THEN** product container created with mass, volume, purity=90%, impurity profile; waste container created with byproducts

**GIVEN** thermal runaway detected, auto-quench requested  
**WHEN** Safety.RequestQuench(vessel) called  
**THEN** emergency coolant valve opens (simulated); Q_rem jumps 10×; T_fluid drops 20K in 2s; glassware stress checked; event logged

**GIVEN** reaction completes with 95% yield, 99% purity, no safety events, novel pathway  
**WHEN** SkillXP.AwardXP called  
**THEN** XP = 95×0.4 + 99×0.3 + 100×0.15 + 100×0.1 + 80×0.05 = 96.7; skill level checked for unlock

**GIVEN** storyline quest: "Synthesize MDMA via Shulgin route, >85% yield, >98% purity"  
**WHEN** reaction completes matching criteria  
**THEN** QuestObjective.OnSynthesisTarget(target="MDMA_Shulgin", yield=92, purity=99) → objective complete; narrative advances; mentor dialogue unlocked

**GIVEN** analytical instrument (600MHz NMR) fed reaction snapshot  
**WHEN** Instrument.RequestSpectrum("1H_NMR", {field:600, solvent:"CDCl3"}) called  
**THEN** spectrum generated from snapshot species/concentrations; peaks match predicted shifts; integration matches mole fractions; noise floor realistic

**GIVEN** AI Bridge requested retrosynthesis for target molecule  
**WHEN** AI.InferenceClient.RequestAsync("retrosynthesis", {target_smiles, max_steps:5}) called  
**THEN** returns ranked routes with reagents, conditions, predicted yields; each step has confidence; cached; player can select route → auto-populates reaction setup

**GIVEN** Creative Mode enabled, reaction with impossible conditions (10000K, 1000bar)  
**WHEN** CreativeModeModifier.GetParameterOverride called  
**THEN** limits bypassed; physics fidelity preserved (realistic extrapolation); no clamps; God Mode toggle disables all safety events

**GIVEN** Tutorial Mode: "Grignard reagent formation" step 3 — add Mg turnings  
**WHEN** Tutorial.GetCurrentConstraint() called  
**THEN** allowed_reactions = ["Mg + R-Br → RMgBr"]; fixed_params = {T: 293K, addition_rate: slow}; hints = ["Activate condenser first", "Add Mg before bromide"]; deviation → Mentor hint

### 8.11 Deterministic Replay & Save/Load

**GIVEN** identical SessionSeed, same reaction sequence, same player inputs  
**WHEN** simulation runs on two different machines (CPU/GPU)  
**THEN** frame-exact bit-identical species concentrations, temperatures, event timestamps at every frame

**GIVEN** save at t=1234.5s, Creative Mode, 5 concurrent reactions  
**WHEN** loaded in Story Mode  
**THEN** ModeMismatchEvent; confirmation dialog; Creative→Story: unlimited resources locked, progression gates applied, Creative-only items converted; reactions paused at save state

**GIVEN** save contains compound "XYZ-123" deprecated in v1.4 (removed from database)  
**WHEN** loaded in v1.5  
**THEN** DeprecatedCompoundEvent; nearest analogue (Tanimoto 0.94) substituted; player notified "XYZ-123 replaced with ABC-456 (closest match)"; substituted items flagged

**GIVEN** multiplayer sync: host and client run same reaction seed  
**WHEN** checksum compared every 60 frames  
**THEN** checksums match; if divergence → rollback to last confirmed frame (max 120 frames); re-simulate with host inputs; if re-sim matches → continue; else → Resync requested

### 8.12 Accessibility & Usability

**GIVEN** colorblind mode enabled (deuteranopia)  
**WHEN** spectral peaks displayed  
**THEN** peak colors use colorblind-safe palette; pattern/shape encoding redundant; peak labels always visible

**GIVEN** screen reader active  
**WHEN** reaction HUD focused  
**THEN** ARIA labels: "Reaction: Aspirin synthesis, 45% complete, Temperature 82°C, Yield 67%, No safety warnings"; live region updates on events

**GIVEN** reduced motion enabled  
**WHEN** reaction visual effects play (boiling, precipitation)  
**THEN** particle count reduced 80%; animation duration unchanged; no flashing > 3Hz; static indicators for state changes

---

**All acceptance criteria traceable to:** Section C (Core Rules), Section D (Formulas), Section E (Edge Cases), Section F (Dependencies), project.yaml performance targets.
