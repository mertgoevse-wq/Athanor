# Story 001: Kinetic Solvers & Numerical Integrator Framework

> **Epic**: Reaction Engine
> **Status**: Ready
> **Layer**: Foundation
> **Type**: Logic
> **Estimate**: L
> **Build step**: core
> **Manifest Version**: N/A (minimal — no control manifest)
> **Last Updated**: 2026-11-17

## Context

**GDD**: `design/gdd/reaction-engine.md`
**Requirement**: Brief MVP feature 2: Real chemical reaction simulation with accurate kinetics (Arrhenius/Eyring/Marcus), thermodynamics, equilibrium, yield/purity calculations, side reactions, heat management

**ADR Governing Implementation**: N/A (minimal — no ADRs)
**ADR Decision Summary**: N/A (minimal — no ADRs)
**ADR Version**: N/A (minimal — no ADRs)

**Engine**: Unreal 5.4 | **Risk**: NOT ASSESSED (no VERSION.md risk rating)
**Engine Notes**: Pure C++ computational module (`LabcraftReactionEngine`) decoupled from UObject overhead where possible for 60fps tick performance.

**Control Manifest Rules (this layer)**:
- Required: Deterministic multi-tier ODE integrators with sub-stepping ($\Delta t = 10\text{ ms}$ main tick, $1\text{ ms}$ sub-step).
- Forbidden: Allocating memory or UObjects on the reaction simulation hot path.
- Guardrail: Mass conservation must hold to $\sum C_i \pm 10^{-12}\text{ M}$ across all solver steps.

---

## Acceptance Criteria

*From GDD `design/gdd/reaction-engine.md` Section 8.1 & 8.6:*

- [ ] **AC-1 (Arrhenius Analytic)**: Given a first-order reaction with Arrhenius parameters ($A = 10^{13}\text{ s}^{-1}, E_a = 75\text{ kJ/mol}$) at $350\text{ K}$, solver computes $k = 0.0247\text{ s}^{-1}$ ($\pm 10^{-6}$ reltol) and species concentration matches analytical solution $C(t) = C_0 \exp(-kt)$ within $10^{-6}$ relative error.
- [ ] **AC-2 (Equilibrium CVODE_BDF)**: Given reversible reaction $A \rightleftharpoons B$ ($k_f = 0.1\text{ s}^{-1}, k_r = 0.05\text{ s}^{-1}, [A]_0 = 1.0\text{ M}, [B]_0 = 0$), CVODE_BDF integrates to equilibrium ($t = 100\text{ s}$) yielding $[A]_{eq} = 0.333\text{ M}, [B]_{eq} = 0.667\text{ M}$ ($K_{eq} = 2.0$) within $10^{-5}$ absolute error; total mass conserved $\sum [A]+[B] = 1.0\text{ M} \pm 10^{-12}$.
- [ ] **AC-3 (Stiff ODE Auto-Selection)**: Given stiff system $A \to B$ ($k = 10^6\text{ s}^{-1}$) and $B \to C$ ($k = 10^{-2}\text{ s}^{-1}$) with initial $[A] = 1.0\text{ M}$, LSODA_Auto dynamically selects BDF method, captures $[B]$ peak at $t \approx 1\ \mu\text{s}$, converges to final $[C] = 0.99999\text{ M} \pm 10^{-5}$, prevents negative concentrations, and stays under 5000 integration steps.
- [ ] **AC-4 (Stochastic Gillespie SSA)**: Given discrete low-molecule-count reaction ($N_A = 500, N_B = 500, V = 10^{-18}\text{ L}$) with $k = 10^9\text{ M}^{-1}\text{s}^{-1}$, GillespieSSA computes 1000 trajectories to $t = 1\text{ ms}$; mean product count matches deterministic solution within 95% confidence interval with Poisson statistics and deterministic random seed seeding.
- [ ] **AC-5 (Marcus Electron Transfer)**: Given Marcus parameters ($\lambda = 1.2\text{ eV}, \Delta G^\circ = -0.8\text{ eV}, H_{AB} = 0.01\text{ eV}, T = 298\text{ K}$), MarcusAnalytic computes $k_{ET} = 1.23 \times 10^{10}\text{ s}^{-1}$ ($\pm 2\%$) and correctly exhibits inverted region decay when $-\Delta G^\circ > \lambda$.
- [ ] **AC-6 (Enzyme Michaelis-Menten with Inhibition)**: Given $V_{max} = 10^{-3}\text{ M/s}, K_m = 10^{-4}\text{ M}, [S]_0 = 10^{-3}\text{ M}$, competitive inhibitor $[I] = 10^{-4}\text{ M}, K_i = 5 \times 10^{-5}\text{ M}$, initial rate $v_0 = 3.33 \times 10^{-4}\text{ M/s}$ ($\pm 10^{-6}$) and integrated progress curve matches analytical form.
- [ ] **AC-7 (Kinetic Fallback Hierarchy)**: When reaction parameters are missing from the chemical database, solver hierarchically falls back through Group Contribution $\to$ Structural Analog $\to$ AI Bridge $\to$ Default ($A = 10^{13}, E_a = 80\text{ kJ/mol}$), flagging outputs with appropriate uncertainty telemetry.

---

## Implementation Notes

- Implement solver core as header-only or static C++ computational units under `Source/LabcraftReactionEngine/Private/Kinetics/`.
- Maintain single-precision GPU vectorization structures alongside double-precision CPU validation code.
- Ensure strict compliance with UE 5.4 build rules, no external GPL dependencies.

---

## Out of Scope

- Thermodynamic free energies and phase vapor-liquid equilibria (handled in Story 002).
- Thermal boundary dissipation and vessel implosion/shock (handled in Story 003).
- Remote API communication with Ollama/NIM (handled in Story 004).

---

## Files

- `Source/LabcraftReactionEngine/Public/Kinetics/KineticSolverTypes.h`
- `Source/LabcraftReactionEngine/Public/Kinetics/KineticIntegrator.h`
- `Source/LabcraftReactionEngine/Private/Kinetics/KineticIntegrator.cpp`
- `Source/LabcraftReactionEngine/Private/Kinetics/GillespieSolver.cpp`
- `Source/LabcraftReactionEngine/Private/Tests/KineticSolverTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above*

---

## Test Evidence

**Story Type**: Logic
**Required evidence**: `Source/LabcraftReactionEngine/Private/Tests/KineticSolverTest.cpp` — automated Unreal Engine automation spec tests (advisory at `qa.level: minimal`).

**Status**: [ ] Not yet created

---

## Dependencies

- Depends on: None (Foundation story)
- Unlocks: `production/epics/reaction-engine/story-002-thermodynamics-equilibrium.md`, `production/epics/reaction-engine/story-003-thermal-safety-physics.md`
