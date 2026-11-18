# Labcraft — Master Architecture

## Document Status
- **Version:** 1
- **Last Updated:** 2026-11-18
- **Engine:** Unreal Engine 5.4.4 (target) / 5.8 (reference)
- **Document Status:** Approved
- **TD-ARCHITECTURE:** 2026-11-18 — skipped — Solo mode
- **LP-FEASIBILITY:** 2026-11-18 — skipped — Solo mode
- **GDDs Covered:**
  - `design/gdd/reaction-engine.md`
  - `design/gdd/glassware-physics.md`
  - `design/gdd/inventory-system.md`
  - `design/gdd/world-chemistry.md`
  - `design/gdd/lab-types.md`
  - `design/gdd/analytical-instruments.md`
  - `design/gdd/skill-progression.md`
  - `design/gdd/safety-accidents.md`
  - `design/gdd/open-world.md`
  - `design/gdd/storyline-quests.md`
  - `design/gdd/character-customization.md`
  - `design/gdd/webcam-hand-tracking.md`
  - `design/gdd/creative-mode.md`
  - `design/gdd/tutorial-system.md`
  - `design/gdd/pihtkal-tihkal.md`
- **ADRs Referenced:**
  - `ADR-0001`: Pure C++ Non-UObject Numerical Kinetic Solver Architecture (Proposed)
  - `ADR-0002`: ASTM E676 Standard Taper Ground-Glass Joint DAG & Fluid Routing (Proposed)
  - `ADR-0003`: Dual-Resource Inventory & Continuous Molar Accounting (Proposed)
  - `ADR-0004`: Borosilicate Optical Shading & Young-Dupré Meniscus Shading Pipeline (Proposed)

---

## Engine Knowledge Gap Summary

- **Target Engine:** Unreal Engine 5.4.4 (Target platform for development)
- **Reference Engine:** Unreal Engine 5.8 (API forward compatibility)
- **LLM Training Cutoff:** ~May 2025 (Reliable training up to UE 5.3)

### High Risk Domains & Mitigations
1. **Rendering & Materials (Substrate Framework):**
   - *Engine Context:* Substrate is Beta in 5.5 and production-ready in 5.7+, enabled by default in new 5.7+ projects. In UE 5.4, legacy deferred material pipelines remain standard.
   - *Architectural Rule:* Labcraft implements custom HLSL shader routines (`Shaders/LabcraftGlassShading.usf`) compatible with standard UE 5.4 deferred passes (Cauchy chromatic dispersion, dielectric Fresnel, Young-Dupré contact angle capillary normal perturbation) with parameter encapsulation via `FGlassMaterialParameters` to allow direct upgrade to Substrate slabs without modifying C++ gameplay classes.
2. **Procedural Geometry & Physics (Chaos Physics vs PCG):**
   - *Engine Context:* Mover PhysicsMover was removed in 5.8 in favor of ChaosMover. PCG reached production status in 5.7.
   - *Architectural Rule:* Container tipping, center-of-mass shifts, and ground placement leverage native Unreal Chaos rigid-body components and raycast sweeps rather than experimental movement plugins.
3. **C++ Standard:**
   - *Engine Context:* UE 5.8 enforces C++20 (`CppStandardVersion.Default`). C++14/17 are obsolete.
   - *Architectural Rule:* All engine modules compile under C++20 (`TObjectPtr<T>`, structured bindings, concepts).

---

## System Layer Map

```text
┌─────────────────────────────────────────────────────────────────────────────┐
│ PRESENTATION LAYER                                                          │
│ - ULabcraftHUDWidget (CommonUI/UMG Telemetry, Tilt Warnings, XP Toasts)     │
│ - Webcam Hand Tracking (MediaPipe IPC Bridge, 1€ Filter, Joy-Con Support)   │
│ - Optical Shaders (Cauchy Dispersion, Young-Dupré Meniscus, Solvent Slicks) │
│ - Creative Mode Controller (God Mode Sandbox, Infinite Resources)           │
├─────────────────────────────────────────────────────────────────────────────┤
│ FEATURE LAYER                                                               │
│ - Character Attributes & RPG (HP Scaling, Dexterity, Sleight of Hand, Honor)│
│ - Alchemical Companions (Harmonic Spring-Damper, Thermal/Catalytic Sync)    │
│ - Safety & Accidents (Thermal Runaway Overpressure, Vapor Inhalation)       │
│ - Storyline & Quests (14 Lab Arcs, Mentor/Rival/Regulator Triads)           │
│ - PiHKAL & TiHKAL Synthetic Pathways (80 Non-Actionable Educational Routes) │
│ - Open World Streaming (World Partition, 6 Urban/Industrial Districts)      │
├─────────────────────────────────────────────────────────────────────────────┤
│ CORE LAYER                                                                  │
│ - AGlasswareItemActor & AApparatusAssemblyActor (ASTM Joint DAG)            │
│ - Torricelli Fluid Dynamics & Dynamic Center-of-Mass Outflow                │
│ - Analytical Instruments (66 Spectrometry/Chromatography Archetypes)        │
│ - Inventory & Equipment (Dual-Resource: Discrete Grid + Continuous Molarity)│
│ - World Chemistry & Primitive Bed (Substrate Corrosion, Bio-Nitrate Lix.)   │
│ - Skill Progression Engine (14 Disciplines × 5 Tiers, Cubic XP Curve)       │
├─────────────────────────────────────────────────────────────────────────────┤
│ FOUNDATION LAYER                                                            │
│ - FChemicalDatabase (250,000+ Compounds, Mayr-Patz, SMILES, Ksp)            │
│ - UReactionEngineSubsystem (Non-UObject ODE RK4 100 Hz Substepping)         │
│ - 3-Node Thermal Boundary Network (Apparatus, Liquid, Vapor Phase)          │
│ - Save/Load Serialization & ChemLLM-7B Async Bridge (Ollama Fallback)       │
├─────────────────────────────────────────────────────────────────────────────┤
│ PLATFORM LAYER (Engine & OS Runtime)                                        │
│ - Unreal Engine 5.4.4 / Chaos Physics / Lumen & Nanite / DirectX 12         │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## Module Ownership

### 1. `LabcraftReactionEngine` (Runtime Module)
- **Primary Domain:** Mathematical chemistry, numerical integration, thermodynamics.
- **Solely Owns:**
  - `FChemicalDatabase`: Registry of 250,000+ compounds, SMILES functional group parser, $K_{sp}$ estimation, Mayr-Patz electrophilicity lookup.
  - `FKineticIntegrator`: Pure C++ numerical stiff ODE integrator (CVODE BDF, LSODA auto-switching, Gillespie SSA stochastic, and analytic Arrhenius) running at 100 Hz fixed substeps with zero steady-state heap allocations.
  - `UReactionEngineSubsystem`: Engine world subsystem bridging game tick to the pure solver.
  - `FThermalBoundaryNetwork`: 3-node thermal conduction/convection solver.
- **Exposes:**
  - `FChemicalMixture`, `FCompoundData`, `FThermodynamicState`.
  - Event delegates: `OnReactionRunaway`, `OnVaporEvolution`, `OnPrecipitationEvent`.
- **Consumes:**
  - Engine `Core`, `CoreUObject`. Zero dependencies on rendering, UI, or gameplay actors.

### 2. `Labcraft` (Primary Game Runtime Module)
- **Primary Domain:** Gameplay actors, physics integration, world interaction, RPG progression, and UI.
- **Solely Owns:**
  - `AGlasswareItemActor`: Physical vessel placement, slope resting, Torricelli outflow, fluid center of mass.
  - `AApparatusAssemblyActor`: ASTM E676 Standard Taper joint DAG hierarchy, vapor loop tracing, coolant routing.
  - `APrimitiveChemistryBedActor`: Lixiviation, ash extraction, and field distillation setups.
  - `ULabcraftCharacterAttributes`: Gameplay Ability System (GAS) attribute sets for Dexterity, Intuition, Pilfering, and Scientific Honor.
  - `AAlchemicalCompanionActor`: Spring-damper pet tracking and catalytic buff projection.
  - `ULabcraftHUDWidget`: CommonUI/UMG HUD widgets.
- **Exposes:**
  - Apparatus interaction interfaces, inventory management calls, player progression delegates.
- **Consumes:**
  - `LabcraftReactionEngine`, `EnhancedInput`, `GameplayAbilities`, `Chaos`, `UMG`, `CommonUI`.

### 3. `LabcraftEditor` (Editor & Tools Module)
- **Primary Domain:** Asset pipeline, commandlets, external DCC orchestration.
- **Solely Owns:**
  - `ULabcraftGenerateAssetsCommandlet`: Headless `-run=LabcraftGenerateAssets` execution pipeline.
  - External process pipe management (`tools/blender/generate_glassware_assets.py`).
- **Exposes:**
  - Automation commands and asset validation tests.
- **Consumes:**
  - `Labcraft`, `UnrealEd`, `DesktopPlatform`, `Engine`.

---

## Data Flow Architecture

### 1. Frame Update & Physics Substepping Path
```text
[Engine Tick (Variable DeltaTime)]
         │
         ├──► UReactionEngineSubsystem::Tick()
         │        │
         │        └──► Accumulates DeltaTime -> Executes 100 Hz Fixed-Step RK4 Solver
         │                 │
         │                 ├──► Evaluates Mayr-Patz Kinetics (log10 k = sN(N+E))
         │                 ├──► Solves Clausius-Clapeyron Vapor Pressure Partition
         │                 └──► Resolves Ksp Lattice Precipitation
         │
         ├──► AGlasswareItemActor::Tick()
         │        │
         │        ├──► Evaluates Gravity & Terrain Slope Normal (Chaos Physics)
         │        ├──► Computes Tilt Angle Theta vs Theta_Spill
         │        └──► If Tilting: Computes Torricelli Rate Q = A_exit * sqrt(2 * g * h)
         │                 │
         │                 ├──► If Child Joint Connected: Transfers Moles to Child Actor
         │                 └──► If Open Mouth: Spawns Surface Spill Actor (Substrate Corrosion)
         │
         └──► ULabcraftHUDWidget::NativeTick()
                  │
                  └──► Reads FReactionTelemetrySnapshot (Const Ref, Zero Heap Allocation)
                           ├──► Displays Vessel Temperature (K)
                           ├──► Displays Active Species Molar Fractions
                           └──► Triggers Visual/Auditory Critical Tilt Warnings
```

### 2. Save / Load Serialization Path
- **Owner:** `Labcraft` module (`ULabcraftSaveGame` extending `USaveGame`).
- **Data Payload:**
  - World Apparatus Positions and Orientation transforms.
  - Joint DAG adjacency list (Parent-Child UID pairs).
  - Vessel Chemical Payload: Array of `FChemicalMolarRecord` (CompoundID, MoleCount, TemperatureK).
  - Character RPG State: Level, XP per discipline, Skill Tiers, Honor, Suspicion.
- **Thread Boundary:** Non-blocking async disk serialization via `UGameplayStatics::AsyncSaveGameToSlot`.

---

## API Boundaries & Contracts

### 1. Reaction Solver Contract (`LabcraftReactionEngine`)
```cpp
class LABCRAFTREACTIONENGINE_API FKineticIntegrator
{
public:
    // INVARIANT: InMixture must have valid total volume > 0 and Temperature > 0 Kelvin.
    // GUARANTEE: Total mass is conserved to within 1e-6 relative tolerance per step; zero steady-state heap allocations.
    FKineticStepResult IntegrateLSODA_Auto(
        const TMap<FString, FKineticSpecies>& InitialSpecies,
        const TArray<FReactionStep>& ReactionNetwork,
        double TemperatureK,
        double DeltaTime,
        double RelTol = 1e-5,
        double AbsTol = 1e-12,
        int32 MaxSteps = 5000
    );
};
```

### 2. Ground-Glass Joint DAG Contract (`Labcraft`)
```cpp
class LABCRAFT_API IApparatusJointInterface
{
public:
    // INVARIANT: Male and Female joint dimensions must match (e.g., 14/20 to 14/20).
    // GUARANTEE: Cyclic loops are rejected; fluid routing preserves mass flow.
    virtual bool CanAttachJoint(const FApparatusJointSocket& TargetSocket) const = 0;
    virtual bool AttachJoint(AActor* ChildApparatus, const FName& SocketName) = 0;
    virtual void DetachJoint(const FName& SocketName) = 0;
    virtual double RouteFluidTransfer(double RequestedMolesPerSecond, double DeltaTime) = 0;
};
```

---

## ADR Audit

| ADR ID | Title | Status | Engine Compatibility | GDD Linkage | Validation |
|---|---|---|---|---|---|
| `ADR-0001` | Pure C++ Non-UObject Numerical Kinetic Solver Architecture | Accepted | UE 5.4 / 5.8 Pure C++ | `reaction-engine.md` | Valid |
| `ADR-0002` | ASTM E676 Standard Taper Ground-Glass Joint DAG & Fluid Routing | Accepted | UE 5.4 / Chaos Physics | `glassware-physics.md` | Valid |
| `ADR-0003` | Dual-Resource Inventory & Continuous Molar Accounting | Accepted | UE 5.4 / Core Architecture | `inventory-system.md` | Valid |
| `ADR-0004` | Borosilicate Optical Shading & Young-Dupré Meniscus Shading Pipeline | Accepted | UE 5.4 Deferred / 5.8 Substrate | `glassware-physics.md` | Valid |

---

## Required ADRs (Prioritized for Execution)

### Foundation Layer (Must Create Before Sprint Production):
1. **`/architecture-decision "Pure C++ Non-UObject Numerical Kinetic Solver Architecture"` → `ADR-0001`**
   - *Covers:* `TR-reaction-001`, `TR-reaction-002`, `TR-reaction-003`
   - *Defines:* Memory layout of 250,000+ compound catalog, fixed 100 Hz substepping loop, and zero-allocation ODE numerical solvers.
2. **`/architecture-decision "ASTM E676 Standard Taper Ground-Glass Joint DAG & Fluid Routing"` → `ADR-0002`**
   - *Covers:* `TR-glassware-001`, `TR-glassware-002`
   - *Defines:* Directed Acyclic Graph (DAG) rules for laboratory apparatus assembly, vapor condensation paths, and Torricelli outflow.

### Core & Presentation Layers:
3. **`/architecture-decision "Dual-Resource Inventory & Continuous Molar Accounting"` → `ADR-0003`**
   - *Covers:* `TR-inventory-001`
   - *Defines:* Reconciliation between discrete slot equipment inventory and continuous floating-point molar reaction volumes.
4. **`/architecture-decision "Borosilicate Optical Shading & Young-Dupré Meniscus Shading Pipeline"` → `ADR-0004`**
   - *Covers:* `TR-glassware-003`
   - *Defines:* HLSL ray dispersion, Cauchy refraction, and Young-Dupré capillary normal perturbation shader interface.

---

## Architecture Principles

1. **First-Principles Determinism Before Game-Art Abstraction:** Every reaction rate, vapor pressure curve, and precipitation threshold derives from physical chemistry (Arrhenius, Eyring, Mayr-Patz, Clausius-Clapeyron). Gameplay simplifications must not violate mass or energy conservation.
2. **Decoupled Simulation Core:** The reaction engine has zero runtime dependencies on Unreal Engine graphics, actors, or UI classes. It can be compiled and headlessly verified in pure CLI environments.
3. **Fail-Safe & Recoverable Sandbox:** No catastrophic irreversible "Game Over". Laboratory accidents (toxic vapor releases, glassware implosions, fires) trigger in-world containment, emergency eyewash stations, hospitalisation, or regulatory fines, preserving player momentum.
4. **Data-Driven & Replication-Ready:** All chemical properties, skill trees, and apparatus configurations are externalized into data assets and data tables. Public state is structured for future authoritative server replication.
5. **Multi-Modal Accessibility:** Input routing supports standard mouse/keyboard, gamepads, and contactless bare-hand webcam tracking seamlessly via Enhanced Input subsystems.

---

## Open Questions

| ID | Summary | Priority | Resolution Path |
|---|---|---|---|
| `QQ-01` | Ground-glass joint grease degradation under aggressive halogen solvents | Medium | Handled in `glassware-physics.md` tuning pass |
| `QQ-02` | ChemLLM-7B latency impact during real-time complex organic pathway exploration | Low | Async background task with local deterministic fallback table |
