# Epic: Reaction Engine

> **Layer**: Foundation
> **GDD**: design/gdd/reaction-engine.md
> **Architecture Module**: LabcraftReactionEngine
> **Stories**: 4 stories
> **Status**: Done

## Overview

Core mathematical solver for chemical kinetics, thermodynamics, 3-node thermal boundary network, and molecular identity tracking. Implements Arrhenius, Eyring, Marcus, and Michaelis-Menten kinetic models with CVODE/BDF and Gillespie stochastic solvers, Torricelli fluid outflow, vacuum vessel implosion buckling, and reaction quality ($Q$) evaluation.

## Scope

- Hybrid kinetic integration backends (analytical Arrhenius/Marcus, CVODE_BDF, Gillespie stochastic)
- 3-node thermal transport model ($T_{fluid} \leftrightarrow T_{glass,in} \leftrightarrow T_{glass,out} \leftrightarrow T_{env}$)
- Modified Raoult VLE with UNIFAC activity coefficients
- Reaction quality ($Q$) and experience ($X_{raw}$) score calculation
- Torricelli fluid outflow and vacuum implosion mechanics ($P_{critical}$)
- Automation Specs covering kinetics, thermal shock, and state persistence under `Labcraft.ReactionEngine.*`

## Definition of Done

- Every story implemented, reviewed and closed with `/story-done`
- Every acceptance criterion of design/gdd/reaction-engine.md verified
- Logic and Integration stories have passing tests in the test root (`Source/LabcraftReactionEngine/Private/Tests/`)
- Visual/Feel and UI stories have retained screenshots in `production/qa/evidence/`

## Stories

| # | Story | Type | Status | ADR |
|---|-------|------|--------|-----|
| 001 | Kinetic Solvers & Numerical Integrator Framework | Logic | Done | N/A (minimal) |
| 002 | Chemical Thermodynamics, Equilibrium & Phase Partitioning | Logic | Done | N/A (minimal) |
| 003 | 3-Node Thermal Boundary Network, Safety Runaways & Physical Destruction | Logic | Done | N/A (minimal) |
| 004 | Async LLM/Spectral AI Bridge & Validation Fallback Pipeline | Integration | Done | N/A (minimal) |
