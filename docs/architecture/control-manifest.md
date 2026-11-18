# Control Manifest

> **Engine**: Unreal Engine 5.4.4 (target) / 5.8 (reference)  
> **Last Updated**: 2026-11-18  
> **Manifest Version**: 2026-11-18  
> **ADRs Covered**: ADR-0001, ADR-0002, ADR-0003, ADR-0004  
> **Status**: Active — regenerate with `/create-control-manifest update` when ADRs change  

`Manifest Version` is the date this manifest was generated. Stories embed it when
they are written, and `/story-readiness` compares a story's version with this one
to find stories written against old rules. It always equals `Last Updated`: the
same date, for different readers.

This manifest is a programmer's quick reference taken from the Accepted ADRs, the
technical preferences and the engine reference docs. For the reason behind a rule,
read its ADR.

---

## Foundation Layer Rules

*Applies to: scene management, event architecture, save/load, engine start-up, core numerical solvers*

### Required Patterns
- **Decoupled Pure C++ Solvers**: All stiff and non-stiff numerical kinetics algorithms (`FKineticIntegrator`) must be implemented as decoupled, pure ISO C++20 routines operating on flat memory structures (`FKineticSpecies`, `FReactionStep`, `FChemicalMixture`). — source: [ADR-0001]
- **Fixed 100 Hz Substepping Loop**: Chemical kinetics must advance via a fixed 100 Hz substepping loop (`UReactionEngineSubsystem`) with fixed $\Delta t = 0.01\,\text{s}$. Subsystem delta time accumulation must clamp to `MaxAccumulatorTime = 0.05s` (maximum 5 substeps per frame) to prevent spiral-of-death hitches during low-framerate spikes. — source: [ADR-0001]
- **Preallocated Contiguous Scratch Buffers**: Numerical Jacobians for CVODE BDF and LSODA Newton-Raphson solvers must be computed into preallocated contiguous 1D buffers (`TArray<double>` of size $N \times N$) using index math `Index = Row * N + Col` rather than nested dynamic arrays. — source: [ADR-0001]
- **Zero-Allocation Telemetry Snapshots**: HUD and instrument telemetry must read state through const-reference snapshots (`FReactionTelemetrySnapshot`) with zero dynamic memory allocation on the game thread. — source: [ADR-0001]
- **Symbol Export Macro**: Classes in the reaction engine module must strictly use `LABCRAFTREACTIONENGINE_API`. — source: [ADR-0001]

### Forbidden Approaches
- **Never Introduce UObjects in Solvers**: Programmers must never introduce `UObject*`, `TObjectPtr<UObject>`, or `TSubclassOf` within `FKineticIntegrator`, `FKineticSpecies`, or `FReactionStep`. — source: [ADR-0001]
- **Never Allocate on Inner Integration Loop**: Programmers must never allocate dynamic heap memory (`new`, `FMemory::Malloc`, unbounded `TArray::Add`) within numerical integration loops. — source: [ADR-0001]
- **Never Use ActorComponent Ticking for Kinetics**: Do not use `UActorComponent::TickComponent` for chemical kinetics (violates 100 Hz fixed substep stability and induces garbage collection stutter). — source: [ADR-0001]
- **Never Dispatch Kinetic Branching to GPU**: Do not dispatch kinetic solvers to GPU compute shaders or Niagara particles (incompatible with stiff variable ODE convergence and dynamic species branching). — source: [ADR-0001]

### Performance Guardrails
- **Kinetic Solver CPU Budget**: Max $0.8\,\text{ms}$ per 100 Hz tick across up to 50 active reaction networks. — source: [ADR-0001]
- **Solver Memory Footprint**: Static allocation $< 4\,\text{MB}$ for scratch buffers and active reaction networks. — source: [ADR-0001]

---

## Core Layer Rules

*Applies to: core gameplay loop, main player systems, physics, collision, apparatus networks, inventory transactions*

### Required Patterns
- **Directed Acyclic Graph (DAG) for Apparatus**: Multi-piece glassware setups must be managed as explicit DAG networks under `AApparatusAssemblyActor` using logical `FApparatusJointSocket` definitions. — source: [ADR-0002]
- **Strict Joint Validation**: Connections are valid if and only if joint size matches and genders are opposite ($\text{Size}_A == \text{Size}_B$ and $\text{Gender}_A \ne \text{Gender}_B$). — source: [ADR-0002]
- **Topological 3-Color Cycle Detection**: Prior to completing joint attachment, `ValidateAssemblyCircuit()` must execute a 3-color DFS search. Cycles are rejected for open drainage, or convert the circuit to `ClosedPneumaticLoop` with overpressure bursting. — source: [ADR-0002]
- **Chaos Physics Simulation Clamping**: Disable individual physics simulation (`SetSimulatePhysics(false)`) on glassware once clamped to a lab stand or joined into an active assembly. Aggregate composite mass ($\mathbf{R}_{\text{CoM}} = \frac{\sum m_i \mathbf{r}_i}{\sum m_i}$) and throttle CoM updates to Chaos physics bodies to a fixed 10 Hz rate. — source: [ADR-0002]
- **Torricelli Outflow Calculation**: Open fluid drainage must follow Torricelli's law: $Q = C_d A_{\text{exit}} \sqrt{2 g h_{\text{eff}}}$ ($C_d \approx 0.62$). Draining without a receiving joint must invoke `ProcessSurfaceSpill()` for substrate reactions. — source: [ADR-0002]
- **Two-Tier Resource Separation**: Maintain a strict boundary between Tier 1 discrete integer equipment slots (`ULabcraftInventoryComponent`) and Tier 2 continuous thermodynamic molar mixtures (`FChemicalMixture`). — source: [ADR-0003]
- **Atomic Two-Phase Chemical Transactions**: Reagent transfers must use the reservation/commit pattern (`ReserveChemicalTransfer` -> `CommitChemicalTransfer` or `RollbackChemicalTransfer`). — source: [ADR-0003]
- **Double-Precision Stoichiometry**: All molar quantities and masses must be stored as 64-bit `double`. Downcasting to `float` is permitted only at presentation text boundaries. — source: [ADR-0003]
- **Dynamic Thermal Expansion Accounting**: Container volume checks must account for temperature: $V(T) = \frac{m}{\rho(T)}$. Overfilling closed vessels must trigger overpressure alerts. — source: [ADR-0003]
- **Decoupled GAS Integration**: Gameplay Ability System (`UAttributeSet`) handles player health, stamina, and status effects. GAS Gameplay Effects must trigger only on crossing discrete hazard thresholds (e.g., $C_{\text{vapor}} > \text{IDLH}$), never on every tick. — source: [ADR-0003]

### Forbidden Approaches
- **Never Call SetCenterOfMassOffset on Child Glassware**: Do not modify center of mass directly on simulated children attached to an assembly. — source: [ADR-0002]
- **Never Use Physics Constraints for Glassware Joints**: Do not connect glassware using physics constraints (Weld / Ball-and-Socket components) due to mass-discrepancy jitter. — source: [ADR-0002]
- **Never Use Monolithic Pre-Assembled Glassware**: Multi-piece apparatus must be modular to preserve player experimental agency. — source: [ADR-0002]
- **Never Deduct Chemical Moles Without Reservation**: Never deduct moles without a valid `FChemicalTransferReservation`. — source: [ADR-0003]
- **Never Broadcast High-Frequency GAS Events**: Never broadcast Gameplay Effects per frame during continuous chemical integration. — source: [ADR-0003]
- **Never Use Integer Item Stacking for Chemicals**: Do not represent chemicals as discrete integer stacks. — source: [ADR-0003]
- **Never Use Abstract Infinite Fluid Wallets**: Fluids must always reside in physically simulated containers. — source: [ADR-0003]

### Performance Guardrails
- **Assembly Graph Traversal**: Max $0.05\,\text{ms}$ per connection/disconnection event. — source: [ADR-0002]
- **Apparatus Fluid Routing**: Max $0.3\,\text{ms}$ per frame across 20 active assemblies. — source: [ADR-0002]
- **Transaction Validation CPU Budget**: Max $0.02\,\text{ms}$ per pouring event. — source: [ADR-0003]
- **Mixture Memory Footprint**: Max $256\,\text{bytes}$ per active vessel. — source: [ADR-0003]

---

## Feature Layer Rules

*Applies to: analytical instruments, secondary mechanics, companions, quest progression*

### Required Patterns
- **Instrument Analysis Decoupling**: Analytical instruments (NMR, GC-MS, HPLC) must separate sample preparation and retention time simulation from the interactive 2D data plotting canvas (`IP-05`).
- **Alchemical Companion Dynamics**: `AAlchemicalCompanionActor` spatial tracking must utilize damped harmonic spring systems; thermal and catalytic multipliers must scale reaction constants without altering numerical ODE algorithms.
- **Fail-Safe Accident Recovery**: Lab accidents (spills, runaways, explosions) must trigger physical cleanups, decontamination showers, or medical intervention without catastrophic Game Over state resets. — source: `design/accessibility-requirements.md`

### Forbidden Approaches
- **Never Block Game Thread on External AI / LLM Calls**: Spectral AI (ChemLLM-7B) calls must execute asynchronously in worker threads or via external HTTP bridges, never stalling the main render thread.
- **Never Hardcode Balance Tuning Parameters**: All chemical reaction rates, apparatus tolerances, and progression curves must be data-driven.

---

## Presentation Layer Rules

*Applies to: rendering, audio, UI, VFX, shaders, animations*

### Required Patterns
- **Virtual Shader Directory Registration**: Register `/Project` shader directory at module startup (`AddShaderSourceDirectoryMapping`) to allow `#include "/Project/LabcraftGlassShading.usf"` in Custom Material Expressions. — source: [ADR-0004]
- **Physical Optical Glass Shading**: Glass materials must calculate Cauchy chromatic dispersion ($n(\lambda) = A + B/\lambda^2$), dielectric Fresnel reflection ($R_0 \approx 0.0366$), and Young-Dupré capillary meniscus surface normal perturbation ($\lambda_c \approx 2.7\,\text{mm}$). — source: [ADR-0004]
- **Frosted Joint Scattering**: Ground-glass joint scattering must use Beckmann microfacet roughness ($\alpha = 0.28$) modulated by vertex color masks. — source: [ADR-0004]
- **Translucency Sort Priority Ordering**: Liquid mesh components must be assigned `TranslucencySortPriority = 10`, strictly higher than outer container glassware `TranslucencySortPriority = 5` to ensure correct back-to-front alpha depth sorting in UE 5.4. — source: [ADR-0004]
- **Substrate Forward Migration Mapping**: When compiling for UE 5.8 Substrate (`r.Substrate 1`), `FGlassMaterialParameters` must map directly to `Substrate Slab (Dielectric)` and `Substrate Slab (Rough Refraction)`. — source: [ADR-0004]
- **Non-Color Indicator Auditing**: Every gameplay-critical visual indicator (titration endpoints, hazard diamonds, tilt warnings) must be accompanied by text labels, numeric readouts, or icon badges. — source: `design/accessibility-requirements.md`

### Forbidden Approaches
- **Never Enable Nanite on Translucent Glassware in UE 5.4**: Nanite must be disabled on translucent borosilicate glassware in UE 5.4.4; use traditional LODs (`LOD0` 2500, `LOD1` 800, `LOD2` 250 tris). — source: [ADR-0004]
- **Never Use Single-IOR Default Translucent PBR**: Do not use standard single-IOR engine glass materials for chemical apparatus. — source: [ADR-0004]
- **Never Force Substrate Beta in UE 5.4 Builds**: Do not force Substrate in UE 5.4 project settings due to DX12 crash bugs. — source: [ADR-0004]
- **Never Produce Flashes Exceeding 2 Hz**: Pyrotechnic and electrical combustion effects must clamp strobe frequencies below 2 Hz for photosensitivity compliance. — source: `design/accessibility-requirements.md`

### Performance Guardrails
- **Glass Shading GPU Cost**: Max $1.2\,\text{ms}$ on NVIDIA RTX 3070 for 30 on-screen glassware vessels. — source: [ADR-0004]
- **Shader Permutation Memory**: Permutation overhead $< 15\,\text{MB}$. — source: [ADR-0004]

---

## Global Rules (All Layers)

### Naming Conventions

| Element | Convention | Example | Source |
|---|---|---|---|
| Classes | Prefixed PascalCase (`A` Actor, `U` Object, `F` Struct, `I` Interface) | `FKineticIntegrator`, `AGlasswareItemActor` | `project.yaml` & `technical-preferences.md` |
| Variables | PascalCase | `CurrentTemperature`, `ReservedMassKg` | `project.yaml` & `technical-preferences.md` |
| Booleans | Prefixed `b` PascalCase | `bIsClampedToStand`, `bIsValid` | `technical-preferences.md` |
| Signals / Events | PascalCase with `On` prefix | `OnThermalRunaway`, `OnOverpressureBurst` | `project.yaml` & `technical-preferences.md` |
| Files | Match class name without prefix | `KineticIntegrator.h`, `ApparatusAssemblyActor.cpp` | `project.yaml` & `technical-preferences.md` |
| Levels / Maps | PascalCase with prefix | `Lab_OrganicChemistry.umap` | `technical-preferences.md` |
| Constants | PascalCase or `SCREAMING_SNAKE` | `MAX_ACCUMULATOR_TIME`, `MaxSteps` | `project.yaml` & `technical-preferences.md` |

### Performance Budgets

| Target | Value | Source |
|---|---|---|
| Target Framerate | 60 FPS | `project.yaml` (`performance_targets.target_fps`) |
| Frame Budget | 16.6 ms | `project.yaml` (`performance_targets.frame_budget_ms`) |
| Maximum Draw Calls | 2,000 draw calls | `project.yaml` (`performance_targets.max_draw_calls`) |
| Memory Ceiling | 4 GB | `project.yaml` (`performance_targets.memory_ceiling_gb`) |

### Approved Libraries / Addons
- **Enhanced Input Plugin**: Approved for all desktop keyboard/mouse, gamepad, and custom action mappings.
- **Unreal CommonUI**: Approved for cross-platform UI navigation, focus routing, and accessibility scaling.
- **Niagara VFX**: Approved for all chemical vapors, liquid droplets, splashes, and combustion particles.
- **MediaPipe / Unreal OpenCV Plugin**: Approved for contactless webcam hand tracking.

### Forbidden APIs (Unreal Engine 5.4 / 5.8)
These APIs are deprecated or unverified for the project's target toolchain:
- **`RawInput` Plugin**: Deprecated. Use Enhanced Input or `GameInputWindows`. — source: `docs/engine-reference/unreal/deprecated-apis.md`
- **Legacy Input Bindings (`InputComponent->BindAction` / `BindAxis`)**: Deprecated. Use Enhanced Input `FEnhancedInputActionEventBinding`. — source: `docs/engine-reference/unreal/deprecated-apis.md`
- **Direct Mutable `UGameplayAbility::AbilityTags`**: Deprecated in UE 5.5+. Use `GetAssetTags()` to read and `SetAssetTags()` in constructor. — source: `docs/engine-reference/unreal/deprecated-apis.md`
- **Cascade Particle System**: Deprecated. Use Niagara exclusively. — source: `docs/engine-reference/unreal/deprecated-apis.md`
- **Raw Pointers for GC-Tracked UObjects**: Dangerous dangling pointer risk. Use `TObjectPtr<T>`. — source: `docs/engine-reference/unreal/current-best-practices.md`
- **Legacy World Composition / Level Streaming Volumes**: Deprecated. Use World Partition and Data Layers. — source: `docs/engine-reference/unreal/deprecated-apis.md`
- **Legacy Substrate Beta in UE 5.4**: Experimental and unstable in 5.4. Retain deferred translucent model until full 5.8 migration. — source: [ADR-0004]

### Cross-Cutting Constraints
- **C++20 Language Standard**: All C++ code must strictly conform to ISO C++20 standard; `CppStandardVersion.Cpp14` and `Cpp17` are obsolete. — source: `docs/engine-reference/unreal/current-best-practices.md`
- **Deterministic Float Conservation**: Numerical kinetics and chemical transfers must operate in double precision (`double`), with strict mass and molar conservation validated across every transaction. — source: [ADR-0001, ADR-0003]
- **Multimodal Accessibility Resiliency**: Physical manipulation interactions must support digital/numeric alternatives (direct molar dialogs, snap assist multipliers, auto-pour rate limiters), and optical tracking loss must trigger fail-safe velocity dampening. — source: `design/accessibility-requirements.md`, `design/ux/interaction-patterns.md`
