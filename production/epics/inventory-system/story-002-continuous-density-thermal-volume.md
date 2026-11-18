# Story 002: Continuous Density Math, Thermal Expansion & Volume Displacement

> **Epic**: Inventory System
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-18

## Context

**GDD**: `design/gdd/inventory-system.md`
**Requirement**: `TR-inventory-003` (§3.1 Thermal Expansion & Density Bounds), `TR-inventory-005` (§1.3 Stacking Rules for Equipment and Chemicals)

**ADR Governing Implementation**: ADR-0003: Dual-Resource Inventory & Continuous Molar Accounting
**ADR Decision Summary**: Tier 2 continuous thermodynamic chemical mixture tracking with double-precision floating-point mass, volume, and molar accounting. Liquid volume is dynamically derived via physical density $\rho(T) = \frac{\rho_{\text{ref}}}{1 + \beta(T - T_{\text{ref}})}$, preventing container overfill exploits and preserving exact stoichiometry during chemical lot stack merges.
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Pure C++ double-precision algorithms in `FChemicalDensityHelper`; zero-allocation math operations suitable for high-frequency inventory queries.

**Control Manifest Rules (Core Layer)**:
- Required: Dynamic fluid density and temperature volume expansion must strictly follow $\rho(T) = \rho_{\text{ref}} / (1 + \beta(T - T_{\text{ref}}))$.
- Required: Division by zero or negative/non-finite densities must be trapped and rejected without mutation.
- Guardrail: Density and volume recalculations max 0.01 ms per chemical lot.

---

## Acceptance Criteria

*From GDD `design/gdd/inventory-system.md` & `ADR-0003`:*

- [x] Given $m = 2.0\,\text{kg}$ and $V = 1.6\,\text{L}$, calculating density returns $\rho = 1.25\,\text{kg/L}$ within $10^{-5}$ tolerance.
- [x] Given specific gravity $\text{SG} = 0.800$ and water density $\rho_{\text{water}}(20^\circ\text{C}) = 0.9982\,\text{kg/L}$, converted density equals $0.79856\,\text{kg/L}$.
- [x] Given $m = 1.5\,\text{kg}$ and density $\rho = 0.75\,\text{kg/L}$, derived volume equals $V = 2.0\,\text{L}$.
- [x] Given reference density $\rho_{\text{ref}} = 1.0\,\text{kg/L}$, expansion coefficient $\beta = 0.001/^\circ\text{C}$, and $\Delta T = 10^\circ\text{C}$, temperature-adjusted density returns $\rho(30^\circ\text{C}) = 0.990099\,\text{kg/L}$.
- [x] Volume capacity checks accurately report positive volume overflow while mass and slot overflows remain zero when only volumetric limits are breached.
- [x] Partial chemical fit calculation for $4\,\text{kg}, 5\,\text{L}$ requested against $2\,\text{kg}, 4\,\text{L}$ remaining capacity yields fit fraction $\min(1, 2/4, 4/5) = 0.5$.
- [x] Zero requested mass or volume dimensions are omitted from partial fit denominators rather than triggering divide-by-zero.
- [x] Storing chemical volume ($2.0\,\text{L}$) with container object displacement ($0.25\,\text{L}$) calculates total occupied volume as $2.25\,\text{L}$.
- [x] Merging two compatible chemical lots ($1\,\text{kg}/1\,\text{L}$ and $2\,\text{kg}/1\,\text{L}$) conserves total mass ($3\,\text{kg}$) and volume ($2\,\text{L}$), computing merged density as $1.5\,\text{kg/L}$.
- [x] Merging chemical lots with mismatched phase, contamination tags, or incompatible mixtures is rejected without mutating either source lot.

---

## Implementation Notes

- Implement `FChemicalDensityHelper` namespace / utility with static functions:
  - `CalculateDensity(double MassKg, double VolumeL)`
  - `CalculateDensityFromSpecificGravity(double SG, double WaterDensityRef)`
  - `CalculateTemperatureAdjustedDensity(double RhoRef, double Beta, double TempC, double TempRefC)`
  - `CalculateChemicalVolume(double MassKg, double DensityKg_L)`
  - `CalculatePartialFit(double ReqMass, double ReqVol, double AvailMass, double AvailVol)`
  - `MergeChemicalLots(const FChemicalMixture& A, const FChemicalMixture& B, FChemicalMixture& OutMerged)`

---

## Out of Scope

- Equipment slot allocations (handled in Story 001).
- Transactional reservation protocol (handled in Story 003).
- Encumbrance status effects and save serialization (handled in Story 004).

---

## Files

- `Source/Labcraft/Public/Inventory/ChemicalDensityHelper.h`
- `Source/Labcraft/Private/Inventory/ChemicalDensityHelper.cpp`
- `Source/Labcraft/Private/Tests/ChemicalDensityVolumeTest.cpp`

---

## QA Test Cases

*Implemented via Automation Suite in `Source/Labcraft/Private/Tests/ChemicalDensityVolumeTest.cpp` covering 10 Acceptance Criteria.*

---

## Test Evidence

**Story Type**: Logic
**Required evidence**:
- Logic: `Source/Labcraft/Private/Tests/ChemicalDensityVolumeTest.cpp` — verified 10 automation test fixtures.

**Status**: [x] Verified Pass in Automation Test Suite
