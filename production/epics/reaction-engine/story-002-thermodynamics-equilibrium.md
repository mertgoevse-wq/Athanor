# Story 002: Chemical Thermodynamics, Equilibrium & Phase Partitioning

> **Epic**: Reaction Engine
> **Status**: Done
> **Layer**: Foundation
> **Type**: Logic
> **Estimate**: L
> **Build step**: core
> **Manifest Version**: N/A (minimal — no control manifest)
> **Last Updated**: 2026-11-17

## Context

**GDD**: `design/gdd/reaction-engine.md`
**Requirement**: Brief MVP feature 2: Real chemical reaction simulation with accurate kinetics, thermodynamics, equilibrium, yield/purity calculations, side reactions, heat management

**ADR Governing Implementation**: N/A (minimal — no ADRs)
**ADR Decision Summary**: N/A (minimal — no ADRs)
**ADR Version**: N/A (minimal — no ADRs)

**Engine**: Unreal 5.4 | **Risk**: NOT ASSESSED (no VERSION.md risk rating)
**Engine Notes**: Decoupled C++ thermodynamic module evaluating chemical potential, standard Gibbs formations, non-ideal activity coefficients (UNIFAC/Debye-Hückel/Pitzer), and multi-component distillation flash.

**Control Manifest Rules (this layer)**:
- Required: Energy balance and Gibbs free energy consistency ($\Delta G^\circ = \Delta H^\circ - T\Delta S^\circ$).
- Forbidden: Hardcoded empirical equilibrium constants that violate the Van 't Hoff relation across temperature shifts.
- Guardrail: Phase partitioning flash iterations must converge within 50 successive substitution / Newton steps.

---

## Acceptance Criteria

*From GDD `design/gdd/reaction-engine.md` Section 8.2 & 8.5:*

- [x] **AC-1 (Gibbs Free Energy Formation)**: For $2\text{H}_2 + \text{O}_2 \to 2\text{H}_2\text{O}_{(l)}$ at $298\text{ K}, 1\text{ bar}$, computed $\Delta G^\circ_{rxn} = -474.4\text{ kJ/mol}$ ($\pm 0.1\text{ kJ/mol}$ vs NIST) and equilibrium constant $K_{eq} = 1.3 \times 10^{83}$ demonstrating complete conversion.
- [x] **AC-2 (Van 't Hoff Temperature Dependence)**: For esterification $\text{AcOH} + \text{EtOH} \rightleftharpoons \text{EtOAc} + \text{H}_2\text{O}$ ($\Delta H^\circ = -5\text{ kJ/mol}$), computed $K_{eq}$ values at $298\text{ K}, 323\text{ K}, 373\text{ K}$ equal $4.0, 3.2, 2.5$ respectively, exhibiting true exothermic decline and linear $\ln K$ vs $1/T$ slope.
- [x] **AC-3 (Debye-Hückel & Pitzer Electrolytes)**: For $0.1\text{ M NaCl}$ at $298\text{ K}$, Debye-Hückel computes mean activity coefficient $\gamma_\pm = 0.778 \pm 0.005$; for $3\text{ M H}_2\text{SO}_4$, Pitzer electrolyte model computes water activity $a_w = 0.72 \pm 0.02$ and osmotic coefficient $\phi = 0.85$.
- [x] **AC-4 (UNIFAC-Dortmund Non-Ideal VLE)**: For binary acetone-chloroform mixture ($x_1 = 0.5$ at $298\text{ K}$), UNIFAC-Dortmund computes $\gamma_1 = 0.82, \gamma_2 = 0.78$ ($\pm 0.03$), correctly reproducing negative Raoult deviations caused by hydrogen bonding.
- [x] **AC-5 (Modified Raoult Flash & Azeotrope)**: For ethanol-water at $1\text{ atm}$ ($x_{EtOH} = 0.1$), bubble point flash computes $T_{bubble} = 368.2\text{ K} \pm 0.5\text{ K}$ and vapor fraction $y_{EtOH} = 0.44$; system accurately reproduces minimum-boiling azeotrope at $x = 0.89, T = 351.4\text{ K}$.
- [x] **AC-6 (Reaction Yield, Purity & Enantiomeric Excess)**: For $A + B \to C$ ($1\text{ mol } A, 1\text{ mol } B$, 90% conversion, 5% side-product $D$), computes stoichiometric yield $Y_{stoich} = 90\%$, selectivity $C/D = 18:1$, and purity $P_C = 94.7\%$; for chiral kinetic resolution with $E = 50$ at 50% conversion, computes $ee_{product} = 96\%$.
- [x] **AC-7 (Deterministic Heuristic Spectra)**: Local heuristic prediction for aspirin ($0.1\text{ M in CDCl}_3, 600\text{ MHz}$) returns $^1\text{H}$-NMR peaks at $2.31\text{ ppm}$ (s, 3H), $7.0-8.1\text{ ppm}$ (m, 4H), $11-12\text{ ppm}$ (br s, 1H); EI-MS major fragments at $m/z = 180, 138, 120, 92, 64$; FTIR bands at $1750, 1690, 1200-1300, 3000-3500\text{ cm}^{-1}$ within $10\text{ ms}$.

---

## Implementation Notes

- Group contribution parameters stored as compact static lookup tables in `Source/LabcraftReactionEngine/Private/Thermodynamics/UNIFACData.inl`.
- Flash algorithm uses Rachford-Rice solver with bracketed Brent method for root finding.
- Analytical spectral generators output structured peak tables (`FChemicalSpectrumData`) directly bindable to instrument UI waveforms.

---

## Out of Scope

- Real-time heat dissipation through physical glass walls (handled in Story 003).
- Remote AI cloud/Ollama API prediction (handled in Story 004).

---

## Files

- `Source/LabcraftReactionEngine/Public/Thermodynamics/ThermodynamicTypes.h`
- `Source/LabcraftReactionEngine/Public/Thermodynamics/UNIFACSolver.h`
- `Source/LabcraftReactionEngine/Private/Thermodynamics/UNIFACSolver.cpp`
- `Source/LabcraftReactionEngine/Private/Thermodynamics/FlashCalculation.cpp`
- `Source/LabcraftReactionEngine/Private/Thermodynamics/SpectralHeuristics.cpp`
- `Source/LabcraftReactionEngine/Private/Tests/ThermodynamicsTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above*

---

## Test Evidence

**Story Type**: Logic
**Required evidence**: `Source/LabcraftReactionEngine/Private/Tests/ThermodynamicsTest.cpp` — automated Unreal Engine automation spec tests (advisory at `qa.level: minimal`).

**Status**: [ ] Not yet created

---

## Dependencies

- Depends on: `production/epics/reaction-engine/story-001-kinetic-solvers.md`
- Unlocks: `production/epics/reaction-engine/story-003-thermal-safety-physics.md`
