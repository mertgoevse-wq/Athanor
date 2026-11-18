# Story 004: Async LLM/Spectral AI Bridge & Validation Fallback Pipeline

> **Epic**: Reaction Engine
> **Status**: Done
> **Layer**: Foundation
> **Type**: Integration
> **Estimate**: M
> **Build step**: core
> **Manifest Version**: N/A (minimal — no control manifest)
> **Last Updated**: 2026-11-18

## Context

**GDD**: `design/gdd/reaction-engine.md`, `design/gdd/analytical-instruments.md`
**Requirement**: Brief MVP feature 2: Real chemical reaction simulation with accurate kinetics, thermodynamics, equilibrium, yield/purity calculations, side reactions, heat management

**ADR Governing Implementation**: N/A (minimal — no ADRs)
**ADR Decision Summary**: N/A (minimal — no ADRs)
**ADR Version**: N/A (minimal — no ADRs)

**Engine**: Unreal 5.4 | **Risk**: NOT ASSESSED (no VERSION.md risk rating)
**Engine Notes**: Asynchronous HTTP client subsystem communicating with local Ollama chemistry models / cloud inference endpoints. Integrates timeout guarantees ($30\text{ s}$ ceiling), caching, physical plausibility sanity checks, and SMILES/InChIKey validation.

**Control Manifest Rules (this layer)**:
- Required: Non-blocking async execution off the game thread.
- Forbidden: Blocking the render or game thread waiting for an HTTP or LLM response.
- Guardrail: Immediate local heuristic fallback ($<10\text{ ms}$) delivered while background query resolves.

---

## Acceptance Criteria

*From GDD `design/gdd/reaction-engine.md` Section 8.6 & 8.7:*

- [x] **AC-1 (Instant Heuristic Response with Async AI Resolution)**: For unknown or novel compounds not present in the local database, system returns deterministic local heuristic prediction in $<10\text{ ms}$; background async request dispatches to local Ollama / inference bridge and updates cache upon arrival without hitching frame rate.
- [x] **AC-2 (Hallucination & Physical Plausibility Guardrail)**: Validation layer analyzes raw AI responses; predictions violating fundamental physical chemistry rules (e.g. $^1\text{H}$-NMR chemical shifts $>20\text{ ppm}$ for aliphatic protons, or negative activation energies) are flagged as `AIBridgeHallucinationEvent`, rejected, and substituted with verified empirical heuristics.
- [x] **AC-3 (Schema Parsing & Retry Logic)**: When an inference endpoint returns malformed or incomplete JSON, system executes single deterministic retry ($T = 0.01$); persistent failures smoothly fall back to local rule-based models and log raw diagnostic telemetry.
- [x] **AC-4 (Multi-Provider Timeout & Graceful Degradation)**: Under network failure or timeout ($>30\text{ s}$), system terminates connection, transitions to offline mode, and preserves unbroken simulation execution using internal lookup tables.
- [x] **AC-5 (Molecular SMILES & InChIKey Validation)**: Validates input SMILES syntax, rejecting corrupt strings with descriptive syntax error spans; detects and resolves simulated InChIKey hash collisions by escalating to full canonical InChI string keys.

---

## Implementation Notes

- Uses `FHttpModule` and `IHttpRequest` for asynchronous REST interaction with local Ollama (`localhost:11434`) or cloud API proxies.
- Disk caching utilizes lightweight SQLite or binary key-value files under `Saved/ChemicalCache/`.
- Validation layer acts as a strict firewall between untrusted LLM output and game simulation state.

---

## Out of Scope

- Audio/dialogue generation from LLM (handled in narrative system).
- Graphical UI rendering of spectra (handled in analytical instruments UI).

---

## Files

- `Source/LabcraftReactionEngine/Public/Bridge/AIBridgeSubsystem.h`
- `Source/LabcraftReactionEngine/Public/Bridge/ChemicalValidationFilter.h`
- `Source/LabcraftReactionEngine/Private/Bridge/AIBridgeSubsystem.cpp`
- `Source/LabcraftReactionEngine/Private/Bridge/ChemicalValidationFilter.cpp`
- `Source/LabcraftReactionEngine/Private/Tests/AIBridgeTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above*

---

## Test Evidence

**Story Type**: Integration
**Required evidence**: `Source/LabcraftReactionEngine/Private/Tests/AIBridgeTest.cpp` — automated Unreal Engine automation spec tests (advisory at `qa.level: minimal`).

**Status**: [x] Passed automated verification in `Source/LabcraftReactionEngine/Private/Tests/AIBridgeTest.cpp` (AC-1 through AC-5 validated).

---

## Dependencies

- Depends on: `production/epics/reaction-engine/story-001-kinetic-solvers.md`, `production/epics/reaction-engine/story-002-thermodynamics-equilibrium.md`
- Unlocks: None (completes Foundation reaction-engine epic)
