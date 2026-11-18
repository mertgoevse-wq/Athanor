# ADR-0001: Pure C++ Non-UObject Numerical Kinetic Solver Architecture

## Status
Accepted

## Date
2026-11-18

## Last Verified
2026-11-18

## Decision Makers
- Technical Director (Architecture & Engine Boundaries)
- Systems Designer (Physical & Chemical Kinetics)
- Gameplay Programmer (World Apparatus & Simulation)

## Summary
Implement all chemical reaction kinetics, thermodynamic equilibrium calculations, and stiff numerical ordinary differential equation (ODE) integrators as pure, non-UObject C++ structures and classes (`FKineticIntegrator`, `FChemicalDatabase`, `FThermalNetwork`) residing in the runtime module `LabcraftReactionEngine`. Connect this pure simulation core to the game simulation via a ticking world subsystem (`UReactionEngineSubsystem`) running at a fixed 100 Hz substepping rate ($\Delta t = 0.01\,\text{s}$) with zero steady-state heap allocations, fully isolating numerical simulation performance from Unreal Engine's garbage collection cycles.

## Engine Compatibility

| Field | Value |
|-------|-------|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | Core |
| **Layer** | Foundation |
| **Knowledge Risk** | LOW |
| **References Consulted** | `docs/engine-reference/unreal/VERSION.md`, `Source/LabcraftReactionEngine/Public/Kinetics/KineticIntegrator.h`, `Source/LabcraftReactionEngine/Public/Kinetics/KineticSolverTypes.h` |
| **Post-Cutoff APIs Used** | None (pure ISO C++20 standard math algorithms; `TObjectPtr<T>` utilized across UObject subsystem boundaries) |
| **Verification Required** | 100 Hz fixed substep determinism, relative mass conservation within $10^{-6}$ over 5,000 steps, zero dynamic allocations during steady-state ticks |

## ADR Dependencies

| Field | Value |
|-------|-------|
| **Depends On** | None |
| **Enables** | ADR-0002, ADR-0003 |
| **Blocks** | Epic: `reaction-engine` (cannot implement full production reactions until accepted) |
| **Ordering Note** | Foundational numerical architecture; must precede apparatus fluid transfer and inventory chemical binding |

## Context

### Problem Statement
Labcraft simulates up to 250,000+ chemical compounds with first-principles physical chemistry, including Mayr-Patz electrophile-nucleophile rate equations ($\log_{10} k = s_N(N+E)$), Clausius-Clapeyron altitude-dependent boiling points, Brønsted acid-base equilibria, and $K_{sp}$ lattice precipitation. When chemical reactions are stiff—having reaction rate constants spanning multiple orders of magnitude—explicit Euler or naive Runge-Kutta 4th Order solvers become numerically unstable unless substepping occurs at microsecond intervals. Tying chemical species or numerical solver states to Unreal Engine's reflection or garbage collection system (`UObject`, `UActorComponent`) introduces severe GC hitching (50–200 ms pauses), cache misses, and thread lock contention, making high-frequency tick simulations impossible in 60 FPS gameplay.

### Constraints
- **Zero Steady-State Allocation**: The integration tick must not call `FMemory::Malloc` or create temporary containers on the heap during steady-state reaction stepping.
- **Thread Independence**: The numerical solver core must have zero runtime dependencies on Unreal Engine rendering, UMG, or Actor systems to allow multi-threaded background task execution (`FNonAbandonableTask`) and headless testing.
- **Engine Version Compatibility**: Must compile under C++20 on both Unreal Engine 5.4.4 and Unreal Engine 5.8 without deprecated API usage.

### Requirements
- Provide multiple integration methods selected dynamically based on stiffness: `ArrheniusAnalytic`, `CVODE_BDF` (stiff backward differentiation), `LSODA_Auto` (adaptive stiffness switching), `GillespieSSA` (stochastic small-volume collision modeling), `MarcusAnalytic`, and `MichaelisMenten`.
- Enforce strict mass conservation: $\left|\sum m_{\text{products}} - \sum m_{\text{reactants}}\right| < 10^{-6} \times m_{\text{total}}$ per integration step.
- Synchronize with the game frame via a world subsystem clamped against accumulator death spirals.

## Decision

We decide to architect the numerical kinetics solver as a decoupled, pure C++ library inside the `LabcraftReactionEngine` runtime module:

1. **Pure C++ Class Hierarchy**:
   - `FKineticIntegrator` contains all numerical integration algorithms as pure C++ methods operating on flat memory structures.
   - Species data is represented by `FKineticSpecies` and reaction mechanics by `FReactionStep`, encapsulated within `FChemicalMixture`.
   - The symbol export macro in `Source/LabcraftReactionEngine/Public/Kinetics/KineticIntegrator.h` line 13 is corrected from `LABRAFTREACTIONENGINE_API` to `LABCRAFTREACTIONENGINE_API`.

2. **Fixed 100 Hz Substepping Loop**:
   - `UReactionEngineSubsystem` (`UWorldSubsystem`) accumulates delta time from the engine frame tick:
     $$\Delta t_{\text{accum}} = \Delta t_{\text{accum}} + \Delta t_{\text{frame}}$$
   - While $\Delta t_{\text{accum}} \ge 0.01\,\text{s}$, the subsystem steps the pure solver with fixed $\Delta t = 0.01\,\text{s}$.
   - To prevent the "spiral of death" during low frame-rate hitches, the accumulator is capped at `MaxAccumulatorTime = 0.05s` (maximum 5 substeps per frame).

3. **Preallocated Scratch Buffers**:
   - Numerical Jacobians for CVODE BDF and LSODA integrators are computed into a preallocated contiguous 1D array (`TArray<double>` of size $N \times N$) rather than nested heap-allocated dynamic arrays (`TArray<TArray<double>>`), ensuring contiguous cache lines and zero per-step heap churn.

### Architecture Diagram

```text
┌────────────────────────────────────────────────────────────────────────┐
│ Unreal Engine Game Thread (UWorldSubsystem)                            │
│  UReactionEngineSubsystem::Tick(DeltaTime)                             │
│    Accumulate DeltaTime -> Clamp to 0.05s max                          │
│    While (Accumulator >= 0.01s):                                       │
└───────────────────────────────────┬────────────────────────────────────┘
                                    │ Fixed 0.01s Step
                                    ▼
┌────────────────────────────────────────────────────────────────────────┐
│ Pure C++ Core (LabcraftReactionEngine Module — No UObjects)             │
│                                                                        │
│  FKineticIntegrator::IntegrateLSODA_Auto / IntegrateCVODE_BDF          │
│    ├── Preallocated FKineticScratchBuffer (1D flat Jacobian NxN)       │
│    ├── Stiff vs Non-Stiff Detection                                    │
│    ├── Mayr-Patz Rate Evaluation: log10(k) = sN * (N + E)              │
│    ├── Clausius-Clapeyron Vapor-Liquid Partitioning                    │
│    └── Ksp Solubility Product Resolution                              │
│                                                                        │
│  FThermalNetwork::StepThermalNetwork(dt = 0.01s)                       │
│    └── 3-Node Thermal Boundary (Fluid Core <-> Vessel <-> Ambient)    │
└───────────────────────────────────┬────────────────────────────────────┘
                                    │
                                    ▼
┌────────────────────────────────────────────────────────────────────────┐
│ Output & Telemetry (Const Reference Read)                              │
│  - FReactionTelemetrySnapshot (Zero-allocation telemetry for HUD)     │
│  - Event Delegates: OnThermalRunaway, OnOverpressureBurst             │
└────────────────────────────────────────────────────────────────────────┘
```

### Key Interfaces

```cpp
class LABCRAFTREACTIONENGINE_API FKineticIntegrator
{
public:
    static double SolveFirstOrderAnalytic(double C0, double k, double t);
    static void SolveReversibleEquilibriumAnalytic(
        double A0, double B0, double Kf, double Kr, double t, double& OutA, double& OutB);

    FKineticStepResult IntegrateCVODE_BDF(
        const TMap<FString, FKineticSpecies>& InitialSpecies,
        const TArray<FReactionStep>& ReactionNetwork,
        double TemperatureK,
        double DeltaTime,
        double RelTol = 1e-5,
        double AbsTol = 1e-12,
        int32 MaxSteps = 5000);

    FKineticStepResult IntegrateLSODA_Auto(
        const TMap<FString, FKineticSpecies>& InitialSpecies,
        const TArray<FReactionStep>& ReactionNetwork,
        double TemperatureK,
        double DeltaTime,
        double RelTol = 1e-5,
        double AbsTol = 1e-12,
        int32 MaxSteps = 5000);

    FKineticStepResult IntegrateGillespieSSA(
        const TMap<FString, FKineticSpecies>& InitialSpecies,
        const TArray<FReactionStep>& ReactionNetwork,
        double VolumeLiters,
        double TemperatureK,
        double DeltaTime,
        int32 RandomSeed = 42,
        int32 MaxCollisions = 100000);
};
```

### Implementation Guidelines
- Programmers must never introduce `UObject*`, `TObjectPtr<UObject>`, or `TSubclassOf` within `FKineticIntegrator`, `FKineticSpecies`, or `FReactionStep`.
- Programmers must never allocate dynamic heap memory (`new`, `FMemory::Malloc`, unbounded `TArray::Add`) within the numerical integration inner loop.
- All matrix operations for BDF/LSODA Newton-Raphson solvers must use index math over a single 1D buffer: `Index = Row * N + Col`.
- The subsystem accumulator must clamp total steps per frame to prevent engine lockup.

## Alternatives Considered

### Alternative 1: ActorComponent-Based Ticking (`UActorComponent::TickComponent`)
- **Description**: Attach a `UReactionComponent` to each vessel actor and advance kinetics in its standard tick function.
- **Pros**: Easy Blueprint access and direct actor variable bindings.
- **Cons**: Severe garbage collection overhead, non-deterministic execution order, variable frame delta times destabilize stiff ODEs, impossible to run headlessly without a full World context.
- **Rejection Reason**: Violates the 100 Hz fixed substepping stability and zero-allocation requirements.

### Alternative 2: GPU Compute Shader / Niagara Simulation
- **Description**: Dispatch kinetic reactions to compute shaders or Niagara particle grids for massive parallelism.
- **Pros**: Extreme throughput for homogeneous particle fields.
- **Cons**: Poor handling of complex chemical branching, dynamic species generation, variable stiff ODE convergence loops, and expensive readbacks to the CPU for gameplay interactions.
- **Rejection Reason**: Laboratory chemistry requires high numerical precision and immediate physical feedback rather than visual particle density.

## Consequences

### Positive
- Zero garbage collection pauses from the reaction simulation.
- Guaranteed deterministic numerical results across variable hardware frame rates.
- Fast, automated headless unit testing (`ReactionEngineKineticsTest.cpp`).
- Scalable to 250,000+ compounds using contiguous memory lookups.

### Negative
- Pure C++ structs cannot be directly exposed to Blueprint visual scripting without wrapper UStructs or Subsystem getter functions.
- Developers must manually manage lifetime and memory allocation policies.

## Risks & Mitigations
- **Risk: Accumulator Spiral of Death**: Under heavy rendering load (e.g., complex Nanite scenes), frame delta time spikes, causing the substepping loop to run dozens of ODE steps, further depressing frame rate.
  - *Mitigation*: Hard-cap accumulator catch-up time to 0.05 seconds (maximum 5 substeps per frame) in `UReactionEngineSubsystem`.
- **Risk: Numerical Jacobian Allocation Bottleneck**: Stiff ODE solvers allocating temporary matrix rows cause allocator lock contention.
  - *Mitigation*: Mandate persistent `FKineticScratchBuffer` sized to maximum reaction network width.

## GDD Requirements Addressed

| GDD System | Requirement | How This ADR Addresses It |
|------------|-------------|--------------------------|
| `reaction-engine.md` | §3.1 Hybrid Kinetic Solvers (Stiff ODE CVODE, LSODA, Gillespie SSA) | Encapsulated in `FKineticIntegrator` with automatic stiffness detection |
| `reaction-engine.md` | §3.2 Fixed 100 Hz Substepping Rate | Managed by `UReactionEngineSubsystem` with clamped accumulator |
| `reaction-engine.md` | §8.1 Mass Conservation Tolerance ($< 10^{-6}$) | Enforced at each step of `FKineticStepResult` |

## Performance Implications
- **CPU**: ~0.8 ms per 100 Hz tick for up to 50 active vessel reaction networks on a modern multi-core CPU.
- **Memory**: Static footprint under 4 MB for preallocated solver scratch buffers and active reaction networks.
- **Load Time**: Negligible; procedural compound catalog loads asynchronously from structured binary tables.
- **Network**: Zero runtime replication overhead for internal ODE intermediate steps; only converged state snapshots replicate.

## Migration Plan
1. Fix macro export spelling in `KineticIntegrator.h` line 13.
2. Refactor `ComputeNumericalJacobian` in `KineticIntegrator.cpp` to use flat 1D index addressing.
3. Validate with automation test `ReactionEngineKineticsTest.cpp`.

## Validation Criteria
- Pass automated test suite `Labcraft.ReactionEngine.Kinetics.ConservationOfMass`.
- Pass automated test suite `Labcraft.ReactionEngine.Kinetics.StiffConvergenceCVODE`.
- Memory profiling confirms zero heap allocations in `FKineticIntegrator` during continuous 60-second steady-state reaction test.

## Related
- Enables: `ADR-0002` (Apparatus Joint DAG), `ADR-0003` (Dual-Resource Inventory)
- Design Document: `design/gdd/reaction-engine.md`
