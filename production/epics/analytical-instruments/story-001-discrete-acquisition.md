# Story 001: NMR 1H Basic Acquisition & Core Instrument Access

> **Epic**: Analytical Instruments  
> **Status**: Ready  
> **Layer**: Core  
> **Type**: Logic  
> **Estimate**: M  
> **ADR**: ADR-0001 (Accepted)  
> **Covers**: TR-analytical-001 (NMR 1H Basic Acquisition), TR-analytical-003 (HRMS Accurate Mass)  
> **Files**:  
> - `Source/Labcraft/Public/Analytical/NMRItemActor.h`  
> - `Source/Labcraft/Private/Analytical/NMRItemActor.cpp`  
> - `Source/Labcraft/Public/Analytical/InstrumentState.h`  
> - `Source/Labcraft/Private/Analytical/InstrumentState.cpp`  
> - `Source/Labcraft/Private/Tests/NMRAcquisitionTest.cpp`  

## Context

This story implements the foundational NMR 1H acquisition capability and core instrument access system. It establishes the basic workflow from uncalibrated state through calibration to ready state, enabling basic spectral acquisition with correct chemical shift axis and peak positions.

## Acceptance Criteria

1. `Labcraft.AnalyticalInstruments.NMR.1H.BasicAcquisition` — **GIVEN** a calibrated 1H NMR, **WHEN** a valid sample is measured, **THEN** a spectrum with correct chemical shift axis and peak positions is produced.
2. Instrument state transitions: `Uncalibrated → Calibrating → Ready → Measuring → Processing → Ready` with proper state validation.
3. Instrument access validation: Only operational facilities with valid credentials allow full operation; Creative Mode bypasses credential checks.
4. Calibration consumes reference standards from inventory and time, with validity decay based on use and temperature drift.
5. Instrument state machine enforces proper transition rules (e.g., cannot transition from `Processing` to `Ready` without completing all steps).

## Implementation Notes

- Create `NMRItemActor` class inheriting from `LabcraftInstrument` with proper UCLASS registration
- Implement state machine with proper transition validation
- Create `InstrumentState` class managing calibration state, validity, and drift tracking
- Create test `NMRAcquisitionTest.cpp` with 6 test cases covering basic acquisition, calibration, invalid sample, invalid state, invalid facility, and operator tier limitations
- Integrate with `Labcraft.AnalyticalInstruments` namespace and follow Unreal naming conventions
- Instrument must respect skill tier limitations (Adept tier for 1H NMR)

## Out of Scope

- Mass spectrometry, chromatography, spectroscopy, thermal analysis, diffraction, microscopy, surface analysis, particle analysis, biological analysis
- Advanced calibration techniques (e.g., variable temperature NMR, NMR shimming)
- Advanced data processing (PCA, chemometrics, chemometrics)
- Cross-lab facility switching without proper credential validation
- Creative Mode bypass for access control (will be handled in separate story)
- Instrument repair and maintenance (handled in later stories)

## Test Evidence

- `FInstrumentAcquisitionTest` verifying correct spectrum output, state transitions, access control, calibration validity, and operator tier limitations
- Test cases: `FInstrumentAcquisitionTest`, `FInstrumentCalibrationTest`, `FInstrumentInvalidSampleTest`, `FInstrumentInvalidStateTest`, `FInstrumentInvalidFacilityTest`, `FInstrumentOperatorTierTest`