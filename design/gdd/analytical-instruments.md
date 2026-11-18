# Analytical Instruments

> **Status:** Draft
> **Last Updated:** 2026-11-17
> **Implements Pillars:** Scientific authenticity, Mastery, Discovery, Immersion

## Summary

Analytical Instruments defines 66 instrument archetypes (the source of truth from `project.yaml`) expanded into 200+ playable variants. Instruments are grouped into 10 families (NMR, Mass Spec, Chromatography, Spectroscopy, Thermal, Diffraction, Microscopy, Surface, Particle, Biological) with exact simulation capabilities, calibration requirements, sample preparation workflows, and cross-lab accessibility. The system is fully data-driven; adding an instrument or capability requires no hardcoded gameplay branch.

> **Quick reference** — Layer: `Foundation` · Priority: `MVP` · Key deps: `Reaction Engine`, `Lab Types`, `Inventory`, `Skill Progression`

## Overview

The instrument system covers NMR (11 archetypes), Mass Spec (8), Chromatography (8), Spectroscopy (8), Thermal (6), Diffraction (4), Microscopy (6), Surface (5), Particle (4), and Biological (6). Each archetype defines its measurement principle, valid sample types, resolution/sensitivity bounds, calibration protocols, and data output formats. Instruments are installed in specific lab facilities, require skill credentials to operate, and produce simulated spectra/chromatograms that feed into the reaction engine's analysis phase.

## Player Fantasy

- **Immersion:** Operate instruments whose controls, displays, and workflows mirror real lab practice — from shimming an NMR magnet to tuning a mass spec's ion optics to developing an HPLC method.
- **Understanding:** Learn why each technique answers specific chemical questions; match the right instrument to the problem rather than treating them as interchangeable "analyze" buttons.
- **Mastery:** Develop methods, optimize parameters, troubleshoot artifacts, and interpret complex data — the player's skill, not just their character's, determines result quality.
- **Bartle alignment — Explorer:** New instruments unlock in new regions; method development and rare sample analysis reward curiosity and systematic experimentation.

## Detailed Rules

### Instrument Archetypes (66 from `project.yaml`)

The following table is the authoritative list. New archetypes are added to `project.yaml` and propagate to all systems.

| Family | Archetype | Measurement Principle | Primary Use | Required Skill Tier |
|---|---|---|---|---|
| **NMR** | 1H | Proton Larmor frequency | Structure, quantification | Adept |
| | 13C | Carbon-13 Larmor | Skeleton, quaternary centers | Expert |
| | 19F | Fluorine-19 Larmor | Fluorinated compounds | Adept |
| | 31P | Phosphorus-31 Larmor | Phosphorus chemistry | Expert |
| | 2D_COSY | Correlation spectroscopy | Scalar couplings | Expert |
| | 2D_HSQC | Heteronuclear single quantum | Direct C-H bonds | Expert |
| | 2D_HMBC | Heteronuclear multiple bond | Long-range C-H | Master |
| | 2D_NOESY | Nuclear Overhauser effect | Spatial proximity | Master |
| | 2D_TOCSY | Total correlation | Spin systems | Master |
| | DOSY | Diffusion-ordered | Molecular size | Expert |
| | qNMR | Quantitative NMR | Absolute quantification | Adept |
| **Mass Spec** | GC-MS | Electron ionization + GC | Volatile organics | Adept |
| | GC-MS/MS | Tandem MS + GC | Targeted quantitation | Expert |
| | LC-MS | ESI/APCI + LC | Polar, non-volatile | Adept |
| | LC-MS/MS | Tandem MS + LC | Bioanalysis, quant | Expert |
| | HRMS_Orbitrap | Orbitrap FT-MS | Accurate mass, formula | Master |
| | HRMS_FTICR | FT-ICR | Ultra-high resolution | Grandmaster |
| | ICP-MS | Inductively coupled plasma | Trace elements | Expert |
| | MALDI-TOF | Matrix-assisted laser desorption | Biomolecules, polymers | Master |
| **Chromatography** | HPLC | High-pressure liquid | General separation | Novice |
| | UHPLC | Ultra-high pressure | Fast, high-res | Adept |
| | GC | Gas chromatography | Volatiles | Novice |
| | GCxGC | Comprehensive 2D GC | Complex mixtures | Expert |
| | SFC | Supercritical fluid | Chiral, lipids | Adept |
| | IC | Ion chromatography | Ions, anions | Adept |
| | GPC_SEC | Size exclusion | Polymers, proteins | Expert |
| | Affinity | Affinity chromatography | Protein purification | Master |
| **Spectroscopy** | FTIR | Fourier-transform IR | Functional groups | Novice |
| | UV-Vis | Electronic transitions | Conjugation, quant | Novice |
| | Fluorescence | Emission spectroscopy | Trace, bio | Adept |
| | Raman | Inelastic scattering | Symmetric modes | Adept |
| | CD_ORD | Circular dichroism | Chirality | Expert |
| | AAS | Atomic absorption | Metals | Adept |
| | ICP-OES | Plasma optical emission | Multi-element | Expert |
| | NIR | Near-IR | Rapid screening | Adept |
| **Thermal** | DSC | Differential scanning calorimetry | Phase transitions | Adept |
| | TGA | Thermogravimetric analysis | Decomposition, moisture | Adept |
| | DMA | Dynamic mechanical analysis | Viscoelasticity | Expert |
| | DTA | Differential thermal analysis | Phase transitions | Adept |
| | TMA | Thermomechanical analysis | Expansion, softening | Expert |
| | Microcalorimetry | Isothermal titration calorimetry | Binding thermodynamics | Master |
| **Diffraction** | XRD_powder | Powder X-ray diffraction | Phase ID | Adept |
| | XRD_single_crystal | Single-crystal XRD | Structure solution | Master |
| | SAXS_WAXS | Small/wide-angle X-ray scattering | Nanostructure | Expert |
| | Electron_Diffraction | TEM electron diffraction | Nanocrystals | Master |
| **Microscopy** | SEM | Scanning electron | Morphology, EDS | Adept |
| | TEM | Transmission electron | Atomic resolution | Master |
| | AFM | Atomic force | Topography, forces | Expert |
| | Confocal | Laser scanning confocal | 3D fluorescence | Expert |
| | STED | Stimulated emission depletion | Super-resolution | Grandmaster |
| | Light_Sheet | Light-sheet fluorescence | Live 3D imaging | Master |
| **Surface** | XPS | X-ray photoelectron spectroscopy | Surface composition | Master |
| | AES | Auger electron spectroscopy | Surface elements | Master |
| | SIMS | Secondary ion mass spec | Surface isotopes | Grandmaster |
| | Contact_Angle | Sessile drop | Wettability | Novice |
| | Ellipsometry | Polarization change | Thin film thickness | Adept |
| **Particle** | DLS | Dynamic light scattering | Hydrodynamic size | Adept |
| | NTA | Nanoparticle tracking | Size distribution | Adept |
| | Laser_Diffraction | Mie/Fraunhofer diffraction | Particle size | Expert |
| | Zeta_Potential | Electrophoretic mobility | Colloidal stability | Expert |
| **Biological** | PCR_qPCR | Quantitative PCR | Gene expression | Adept |
| | Digital_PCR | Partitioned PCR | Absolute quant | Expert |
| | ELISA | Enzyme-linked immunosorbent | Protein quant | Adept |
| | Western_Blot | Immunoblotting | Protein ID, size | Adept |
| | Flow_Cytometry | Laser-based cell analysis | Cell populations | Expert |
| | NGS_simulated | Next-gen sequencing | Genomics | Master |

### Instrument State Machine

Each instrument instance follows: `Uncalibrated → Calibrating → Ready → Measuring → Processing → Ready`. A `Fault` state exists for hardware failures; recovery requires repair skill or NPC service.

### Calibration

1. Calibration consumes reference standards (stored in inventory) and time.
2. Calibration validity decays with use, temperature drift, and time; re-calibration is required before high-precision measurements.
3. A calibration record includes date, standards used, drift values, and operator skill tier.

### Sample Preparation

Every measurement requires a valid sample preparation protocol defined by the instrument archetype. Invalid or insufficient prep yields `SamplePrepError` and consumes the sample without result.

### Data Output

Results are `FInstrumentResult` structs containing: raw data arrays, processed peaks/features, metadata (instrument ID, calibration ID, operator, timestamp, parameters), and quality flags (`Valid`, `BelowLOD`, `Saturated`, `Artifact`, `OutOfCalibration`).

### Cross-Lab Access

An instrument installed in a facility is accessible only when that facility is `Operational` and the player holds the required credential. Creative Mode bypasses access and credential checks.

### Skill Integration

Operating an instrument at its full capability requires the matching skill tree at the required tier. Lower-tier operation is permitted but produces `OperatorLimited` quality flags and reduced resolution/sensitivity.

### Maintenance and Repair

Instruments degrade with use. Maintenance (cleaning, consumable replacement) is a player skill action. Repair (component replacement, alignment) requires NPC service or high-tier repair skills.

## Formulas

### Beer-Lambert Optical Absorbance
$$A = \epsilon \cdot c \cdot l = -\log_{10}\left(\frac{I}{I_0}\right)$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $A$ | float64 | $0.0 - 3.5$ | Calculated | Optical absorbance (linear range typically $0.1 - 2.0$) |
| $\epsilon$ | float64 | $10.0 - 100,000.0\text{ M}^{-1}\text{cm}^{-1}$ | Species Data | Molar absorptivity (extinction coefficient) |
| $c$ | float64 | $10^{-6} - 1.0\text{ M}$ | Reaction State | Analyte concentration |
| $l$ | float64 | $1.0\text{ cm}$ | Instrument Hardware | Path length of optical flow cell or quartz cuvette |
| $I / I_0$ | float64 | $0.0 - 1.0$ | Detector | Ratio of transmitted to incident light intensity |

### Chromatographic Peak Resolution ($R_s$)
$$R_s = \frac{2(t_{R2} - t_{R1})}{W_1 + W_2}$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $R_s$ | float64 | $\ge 0.0$ | Calculated | Resolution between adjacent chromatographic peaks ($R_s \ge 1.5$ baseline resolved) |
| $t_{R1}, t_{R2}$ | float64 | $0.0 - 3600.0\text{ s}$ | Detector | Retention times of consecutive chemical peaks |
| $W_1, W_2$ | float64 | $> 0.0\text{ s}$ | Detector | Baseline peak widths obtained from tangent intercepts |

### Signal-to-Noise Ratio (SNR) Scan Accumulation
$$\text{SNR}_N = \text{SNR}_1 \cdot \sqrt{N}$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $\text{SNR}_N$ | float64 | $\ge 1.0$ | Calculated | Effective signal-to-noise ratio after $N$ scans |
| $\text{SNR}_1$ | float64 | $\ge 0.1$ | Instrument State | Baseline single-scan signal-to-noise ratio |
| $N$ | int32 | $1 - 65536$ | Method Config | Total number of accumulated spectral transients |

### NMR Chemical Shift Calculation
$$\delta = \frac{\nu_{sample} - \nu_{ref}}{\nu_{spectrometer}} \times 10^6$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $\delta$ | float64 | $-5.0 - 250.0\text{ ppm}$ | Output Spectrum | Dimensionless chemical shift in parts per million (ppm) |
| $\nu_{sample}$ | float64 | $\text{Hz}$ | Receiver | Resonance frequency of nucleus |
| $\nu_{ref}$ | float64 | $\text{Hz}$ | Calibration | Resonance frequency of standard (TMS for 1H/13C = 0.0 ppm) |
| $\nu_{spectrometer}$| float64 | $300 - 800\text{ MHz}$ | Instrument Hardware | Nominal operating frequency of superconducting magnet |

## Edge Cases

- **Calibration drift mid-measurement:** If drift exceeds threshold during a long run, the run is flagged `CalibrationDrift` and partial data is saved.
- **Sample degradation during autosampler queue:** Time-sensitive samples have a `max_queue_time`; exceeding it yields `SampleDegraded`.
- **Instrument contention:** Multiple players/requests queue; priority by skill tier and urgency tag.
- **Power/network interruption:** UE's save system checkpoints the run; resume recovers state or flags `Interrupted`.
- **Incompatible sample matrix:** Matrix effects are simulated; results carry `MatrixEffect` flag with estimated bias.

## Dependencies

- **Upstream (Depends on):**
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — supplies species concentrations, mole fractions, and reaction snapshots to spectral simulators.
  - `Lab Types` (`design/gdd/lab-types.md`) — defines facility-specific instrument installations, commissioning prerequisites, and capability equivalence tags.
  - `Inventory System` (`design/gdd/inventory-system.md`) — sample tubes, calibration standards, solvent lots, and consumables.
  - `Skill Progression` (`design/gdd/skill-progression.md`) — skill tiers control operator limits, resolution bounds, and method optimization abilities.
- **Downstream (Depended on by):**
  - `Storyline & Quests` (`design/gdd/storyline-quests.md`) — quest objectives requiring analytical verification (e.g., purity thresholds, structure elucidation).
  - `PiHKAL/TiHKAL` (`design/gdd/pihtkal-tihkal.md`) — structure confirmation and purity verification of synthesis targets.
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — instrument faults, cryogen quench events, radiation interlocks.

## Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `BaseInstrumentNoiseLevel` | float64 | $0.02$ | $0.005 - 0.08$ | Baseline instrument electronic/thermal detector noise |
| `CalibrationDriftRatePerHour` | float64 | $0.005\text{ h}^{-1}$| $0.001 - 0.030\text{ h}^{-1}$ | Rate at which optical and mass baselines drift from calibration |
| `AutosamplerMaxQueueTimeH` | float64 | $24.0\text{ h}$ | $2.0 - 72.0\text{ h}$ | Time before unsealed biological/reactive samples degrade on autosampler trays |
| `MinimumSignalToNoiseThreshold` | float64 | $3.0$ | $2.0 - 10.0$ | Limit of Detection (LOD) threshold for analytical peak integration |
| `NMRScanTimePerAccumulationSec`| float64 | $1.2\text{ s}$ | $0.5 - 5.0\text{ s}$ | Physical duration per transient acquisition in FT-NMR |

## Acceptance Criteria

Implement as deterministic Unreal Automation Specs under `Labcraft.AnalyticalInstruments.*`.

1. `Labcraft.AnalyticalInstruments.NMR.1H.BasicAcquisition` — **GIVEN** a calibrated 1H NMR, **WHEN** a valid sample is measured, **THEN** a spectrum with correct chemical shift axis and peak positions is produced.
2. `Labcraft.AnalyticalInstruments.NMR.2D_HSQC.Correlation` — **GIVEN** a 2D HSQC experiment, **WHEN** a sample with known C-H correlations is measured, **THEN** cross-peaks appear at correct (1H, 13C) coordinates.
3. `Labcraft.AnalyticalInstruments.MassSpec.GC-MS.Fragmentation` — **GIVEN** a GC-MS run of a known compound, **WHEN** the spectrum is generated, **THEN** the molecular ion and major fragments match the NIST library within tolerance.
4. `Labcraft.AnalyticalInstruments.MassSpec.HRMS.AccurateMass` — **GIVEN** an Orbitrap HRMS run, **WHEN** a compound of known formula is measured, **THEN** the measured m/z is within 2 ppm of theoretical.
5. `Labcraft.AnalyticalInstruments.Chromatography.UHPLC.RetentionTime` — **GIVEN** a UHPLC method, **WHEN** a standard mixture is injected, **THEN** retention times match the method's reference values within 1%.
6. `Labcraft.AnalyticalInstruments.Chromatography.GCxGC.2DSeparation` — **GIVEN** a GC×GC run, **WHEN** a complex mixture is analyzed, **THEN** the 2D chromatogram shows resolved peaks in both dimensions.
7. `Labcraft.AnalyticalInstruments.Spectroscopy.FTIR.FunctionalGroups` — **GIVEN** an FTIR spectrum, **WHEN** a compound with known functional groups is measured, **THEN** characteristic absorption bands appear at correct wavenumbers.
8. `Labcraft.AnalyticalInstruments.Spectroscopy.Raman.Polarization` — **GIVEN** a Raman measurement with polarized laser, **WHEN** a symmetric mode is excited, **THEN** the depolarization ratio matches literature.
9. `Labcraft.AnalyticalInstruments.Thermal.DSC.GlassTransition` — **GIVEN** a DSC run on a polymer, **WHEN** the glass transition is traversed, **THEN** the step change in heat flow is detected and Tg reported.
10. `Labcraft.AnalyticalInstruments.Thermal.TGA.Decomposition` — **GIVEN** a TGA run, **WHEN** a hydrate loses water, **THEN** the mass loss step corresponds to the theoretical water content.
11. `Labcraft.AnalyticalInstruments.Diffraction.XRD.PhaseID` — **GIVEN** a powder XRD pattern, **WHEN** a known crystalline phase is measured, **THEN** peak positions match the reference pattern and phase is identified.
12. `Labcraft.AnalyticalInstruments.Microscopy.SEM.Morphology` — **GIVEN** an SEM image of a known particle, **WHEN** the image is generated, **THEN** particle morphology and size distribution match the ground truth.
13. `Labcraft.AnalyticalInstruments.Surface.XPS.BindingEnergy` — **GIVEN** an XPS survey scan, **WHEN** a clean metal surface is measured, **THEN** core-level binding energies match NIST values within 0.2 eV.
14. `Labcraft.AnalyticalInstruments.Particle.DLS.Size` — **GIVEN** a DLS measurement of a monodisperse standard, **WHEN** the autocorrelation is analyzed, **THEN** the reported Z-average size is within 5% of the certified value.
15. `Labcraft.AnalyticalInstruments.Biological.PCR.CtValue` — **GIVEN** a qPCR run with a standard curve, **WHEN** an unknown sample is quantified, **THEN** the Ct value falls on the standard curve and concentration is calculated correctly.
16. `Labcraft.AnalyticalInstruments.Biological.DigitalPCR.AbsoluteQuant` — **GIVEN** a digital PCR run, **WHEN** a target at known concentration is partitioned, **THEN** the Poisson-corrected concentration matches the input within confidence bounds.
17. `Labcraft.AnalyticalInstruments.Calibration.Drift` — **GIVEN** an instrument with expired calibration, **WHEN** a measurement is attempted, **THEN** the system blocks the run and requires re-calibration.
18. `Labcraft.AnalyticalInstruments.Calibration.Validity` — **GIVEN** a fresh calibration, **WHEN** measurements are performed, **THEN** results carry `Valid` quality flags.
19. `Labcraft.AnalyticalInstruments.SkillTier.LimitedOperation` — **GIVEN** a player operating an instrument below required tier, **WHEN** a measurement is completed, **THEN** the result carries `OperatorLimited` flag and reduced resolution.
20. `Labcraft.AnalyticalInstruments.SamplePrep.Invalid` — **GIVEN** an invalid sample prep, **WHEN** a measurement is attempted, **THEN** the run is rejected with `SamplePrepError` and the sample is consumed.
21. `Labcraft.AnalyticalInstruments.Maintenance.Degradation` — **GIVEN** an instrument used beyond its maintenance interval, **WHEN** a measurement is performed, **THEN** results show increased noise and drift flags.
22. `Labcraft.AnalyticalInstruments.Repair.Restoration` — **GIVEN** a repaired instrument, **WHEN** a verification standard is measured, **THEN** performance returns to pre-fault specifications.
23. `Labcraft.AnalyticalInstruments.DataOutput.Metadata` — **GIVEN** any completed measurement, **WHEN** the result is inspected, **THEN** it contains instrument ID, calibration ID, operator, timestamp, parameters, and quality flags.
24. `Labcraft.AnalyticalInstruments.CrossLab.Access` — **GIVEN** an operational facility with an instrument, **WHEN** the player enters without the credential, **THEN** the instrument is visible but not operable.
25. `Labcraft.AnalyticalInstruments.CreativeMode.Bypass` — **GIVEN** Creative Mode, **WHEN** any instrument is accessed, **THEN** all access and credential checks are bypassed while simulation fidelity remains.
26. `Labcraft.AnalyticalInstruments.Queue.Contention` — **GIVEN** multiple queued measurements, **WHEN** the queue is processed, **THEN** priority is by skill tier then urgency tag.
27. `Labcraft.AnalyticalInstruments.Interruption.Resume` — **GIVEN** a power interruption during a run, **WHEN** the system restores, **THEN** the run resumes from checkpoint or is flagged `Interrupted`.
28. `Labcraft.AnalyticalInstruments.MatrixEffect.Detection` — **GIVEN** a sample with known matrix interference, **WHEN** measured, **THEN** the result carries `MatrixEffect` flag with bias estimate.
29. `Labcraft.AnalyticalInstruments.NMR.Shimming` — **GIVEN** an NMR with poor shim, **WHEN** a shimming routine is run, **THEN** linewidth improves to specification.
30. `Labcraft.AnalyticalInstruments.NMR.VariableTemperature` — **GIVEN** a variable-temperature NMR, **WHEN** a temperature-dependent experiment is run, **THEN** temperature stability is maintained within ±0.1°C.
31. `Labcraft.AnalyticalInstruments.MassSpec.Tuning` — **GIVEN** a mass spec, **WHEN** ion optics are tuned, **THEN** sensitivity and mass accuracy meet specifications.
32. `Labcraft.AnalyticalInstruments.Chromatography.MethodDev` — **GIVEN** a method development workflow, **WHEN** the player optimizes gradient and column, **THEN** resolution and runtime improve per the optimization.
33. `Labcraft.AnalyticalInstruments.Spectroscopy.Chemometrics` — **GIVEN** a spectral dataset, **WHEN** PCA/PLS is applied, **THEN** the model correctly classifies or predicts the test set.
34. `Labcraft.AnalyticalInstruments.Thermal.ModulatedDSC` — **GIVEN** a modulated DSC run, **WHEN** reversing/non-reversing heat flow is separated, **THEN** the glass transition appears in the reversing signal.
35. `Labcraft.AnalyticalInstruments.Diffraction.SAXS.Guiniier` — **GIVEN** a SAXS pattern, **WHEN** Guinier analysis is applied, **THEN** the radius of gyration matches the known value.
36. `Labcraft.AnalyticalInstruments.Microscopy.Confocal.ZStack` — **GIVEN** a confocal z-stack, **WHEN** 3D reconstruction is performed, **THEN** the volume rendering matches the ground truth geometry.
37. `Labcraft.AnalyticalInstruments.Surface.ContactAngle.Hysteresis` — **GIVEN** a contact angle measurement, **WHEN** advancing/receding angles are measured, **THEN** hysteresis is correctly reported.
38. `Labcraft.AnalyticalInstruments.Particle.ZetaPotential.pH` — **GIVEN** a zeta potential vs pH titration, **WHEN** the isoelectric point is determined, **THEN** it matches the literature value.
39. `Labcraft.AnalyticalInstruments.Biological.FlowCytometry.Gating` — **GIVEN** a flow cytometry sample, **WHEN** manual/auto gating is applied, **THEN** population percentages match the expected composition.
40. `Labcraft.AnalyticalInstruments.Biological.NGS.VariantCalling` — **GIVEN** simulated NGS data with known variants, **WHEN** the variant calling pipeline runs, **THEN** sensitivity and specificity meet the defined thresholds.