# ADR-0002: ASTM E676 Standard Taper Ground-Glass Joint DAG & Fluid Routing

## Status
Accepted

## Date
2026-11-18

## Last Verified
2026-11-18

## Decision Makers
- Technical Director (Architecture & Engine Boundaries)
- Gameplay Programmer (World Apparatus & Simulation)
- Systems Designer (Physical & Chemical Kinetics)

## Summary
Establish a Directed Acyclic Graph (DAG) hierarchy for modular glassware apparatus setups managed by `AApparatusAssemblyActor` coordinating attached `AGlasswareItemActor` instances. Standardize physical and logical joint coupling using ASTM E676 standard taper ground-glass joint dimensions (14/20, 24/40, 29/42, 34/45) with topological cycle detection to prevent fluid/gas feedback loops. Model gravitational liquid transfer via Torricelli drainage equations ($Q = C_d A \sqrt{2gh}$) and dynamic aggregate center-of-mass shifts, while stabilizing Chaos physics by disabling individual rigid body simulation on clamped components and evaluating aggregate assembly physics at a throttled 10 Hz rate.

## Engine Compatibility

| Field | Value |
|-------|-------|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | Physics |
| **Layer** | Core |
| **Knowledge Risk** | LOW |
| **References Consulted** | `docs/engine-reference/unreal/VERSION.md`, `Source/Labcraft/Public/Glassware/ApparatusAssemblyActor.h`, `Source/Labcraft/Public/Glassware/GlasswareItemActor.h` |
| **Post-Cutoff APIs Used** | None (standard Chaos Rigid Body sweeps and Actor Component attachment hierarchies) |
| **Verification Required** | Joint socket compatibility rejection (male 14/20 rejected on female 24/40), cycle detection rejection during loop formation, Torricelli mass transfer conservation |

## ADR Dependencies

| Field | Value |
|-------|-------|
| **Depends On** | ADR-0001 (Chemical mixture and molar transport data structures) |
| **Enables** | ADR-0003, ADR-0004 |
| **Blocks** | Epic: `glassware-physics` |
| **Ordering Note** | Must be accepted before authoring open-world modular lab setups and field distillation mechanics |

## Context

### Problem Statement
In Labcraft, players can deploy glassware on arbitrary uneven open-world terrain (rocky ground, soil, wooden benches) and connect multiple laboratory components (flasks, distillation heads, Liebig condensers, vacuum takeoff adapters, receiving flasks) into custom apparatus circuits. These assemblies present two major technical challenges:
1. **Physical Stability**: Connecting multiple rigid bodies via standard physics constraints (e.g., Chaos weld or ball-and-socket constraints) results in jitter, rotational drift on steep slopes, and numerical instability under variable mass ratios (a full 2000 mL boiling flask connected to an empty 50 mL adapter).
2. **Topological Routing**: Fluid and vapor transport must follow realistic thermodynamic paths (vapor rises through distillation head, condenses in Liebig jacket, drains into receiver). If players construct closed physical loops (e.g., feedback adapters), naive recursive traversal creates infinite loops or stack overflows.

### Constraints
- Standard laboratory glassware specifications (ASTM E676) must be rigorously enforced for taper angle (1:10 taper) and ground-glass sizing.
- Mass flow must conserve liquid volume and chemical moles between parent and child vessels.
- Physical stability must remain rock-solid on slopes up to 35 degrees without vibrating or sliding.

### Requirements
- Detect and reject cyclical connections in fluid and pneumatic routing via topological analysis (`ValidateAssemblyCircuit`).
- Compute liquid outflow rate dynamically using Torricelli's Law based on vessel tilt angle $\theta$ and aperture exit area.
- Recalculate center of mass as liquid shifts, tipping un-clamped vessels when the center of mass exceeds the base support polygon.

## Decision

We decide to implement apparatus assemblies using an explicit Directed Acyclic Graph (DAG) architecture managed by `AApparatusAssemblyActor`:

1. **Logical Joint Sockets**:
   - Each `AGlasswareItemActor` defines an array of `FApparatusJointSocket` entries with socket transform, gender (`Male` or `Female`), and size (`Joint_14_20`, `Joint_24_40`, `Joint_29_42`, `Joint_34_45`).
   - Two joints connect physically and logically if and only if:
     $$\text{Size}_{\text{A}} == \text{Size}_{\text{B}} \quad \text{and} \quad \text{Gender}_{\text{A}} \ne \text{Gender}_{\text{B}}$$

2. **Topological Cycle Detection**:
   - Before completing joint attachment, `AApparatusAssemblyActor::ValidateAssemblyCircuit()` executes a 3-color Depth-First Search (white/gray/black DFS) on the directed adjacency graph.
   - If a back-edge is discovered (gray node encountered), the circuit forms a cycle. The system rejects the connection if intended as open drainage, or switches the circuit state to `ClosedPneumaticLoop`, activating overpressure tracking.

3. **Chaos Physics Stabilization & Dynamic Center of Mass**:
   - Individual freestanding glassware uses Chaos rigid body simulation with ground trace snapping (`LineTraceSingleByChannel`).
   - As recommended by engine validation, once glassware is clamped to an iron lab stand (`bIsClampedToStand == true`) or attached to an active `AApparatusAssemblyActor`, individual physics simulation is disabled (`SetSimulatePhysics(false)`).
   - The parent assembly actor maintains the aggregate mass and composite center of mass:
     $$\mathbf{R}_{\text{CoM}} = \frac{\sum m_i \mathbf{r}_i}{\sum m_i}$$
   - Center-of-mass updates to the Chaos physics body are throttled to a fixed 10 Hz rate to prevent sleep disruption and solver instability.

4. **Torricelli Liquid Drainage**:
   - Liquid outflow rate $Q$ ($\text{m}^3/\text{s}$) across an open joint or pouring mouth is computed via:
     $$Q = C_d A_{\text{exit}} \sqrt{2 g h_{\text{eff}}(\theta)}$$
     where $C_d \approx 0.62$ is the discharge coefficient, $A_{\text{exit}}$ is the joint internal bore area, and $h_{\text{eff}}(\theta)$ is the liquid column height above the lowest rim point at tilt angle $\theta$.

### Architecture Diagram

```text
┌────────────────────────────────────────────────────────────────────────┐
│ AApparatusAssemblyActor (Root Physical Assembly)                       │
│  ├── Composite Mass & Center-of-Mass Calculator (Throttled @ 10 Hz)   │
│  └── Logical Adjacency Graph (Directed Acyclic Graph)                  │
│       │                                                                │
│       ├── Node 0: RoundBottomFlask (Root Vessel, Male 24/40)           │
│       │     │                                                          │
│       │     └──► Connected to Node 1: DistillationHead (Female 24/40)  │
│       │           │                                                    │
│       │           ├──► Port A (Top): ThermometerAdapter (Female 14/20) │
│       │           │                                                    │
│       │           └──► Port B (Side): LiebigCondenser (Male 24/40)     │
│       │                 │                                              │
│       │                 └──► Node 3: VacuumAdapter (Female 24/40)      │
│       │                       │                                        │
│       │                       └──► Node 4: ReceivingFlask (Fem 24/40)  │
└────────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌────────────────────────────────────────────────────────────────────────┐
│ StepApparatusTransport(DeltaTime):                                     │
│  1. Check Cycle: DFS 3-Color Search (No cyclic liquid loops)           │
│  2. Vapor Transport: Density & Clausius-Clapeyron P_vap gradient       │
│  3. Condensation: Coolant efficiency T_jacket < T_boil                 │
│  4. Liquid Runoff: Torricelli outflow Q = Cd * A * sqrt(2*g*h)        │
└────────────────────────────────────────────────────────────────────────┘
```

### Key Interfaces

```cpp
class LABCRAFT_API IApparatusJointInterface
{
public:
    virtual bool CanAttachJoint(const FApparatusJointSocket& TargetSocket) const = 0;
    virtual bool AttachJoint(AActor* ChildApparatus, const FName& SocketName) = 0;
    virtual void DetachJoint(const FName& SocketName) = 0;
    virtual double RouteFluidTransfer(double RequestedMolesPerSecond, double DeltaTime) = 0;
};

UCLASS()
class LABCRAFT_API AApparatusAssemblyActor : public AActor
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Glassware")
    bool ValidateAssemblyCircuit();

    UFUNCTION(BlueprintCallable, Category = "Labcraft|Glassware")
    void StepApparatusTransport(float DeltaTime);

    UFUNCTION(BlueprintCallable, Category = "Labcraft|Glassware")
    void UpdateCompositeCenterOfMass();
};
```

### Implementation Guidelines
- Programmers must never execute `SetCenterOfMassOffset` on an individual simulated glassware body while attached to an assembly.
- All joint connections must verify size and gender compatibility before initiating spatial attachment.
- When an open aperture pours liquid without a connected female receiver joint, `ProcessSurfaceSpill()` must be invoked to trigger terrain/substrate chemistry (wood charring, limestone bubbling, soil contamination).

## Alternatives Considered

### Alternative 1: Full Chaos Physics Constraints (Weld / Ball-and-Socket)
- **Description**: Connect each glassware piece with standard Unreal physics constraint components.
- **Pros**: Relies entirely on built-in physics engine solver.
- **Cons**: Severe constraint fighting, jitter under extreme mass discrepancies (e.g. 2 kg flask attached to 40 g adapter), inability to trace gas/liquid thermodynamic circuits.
- **Rejection Reason**: Mechanically unstable and does not provide logical fluid routing.

### Alternative 2: Monolithic Pre-Assembled Static Meshes
- **Description**: Provide pre-modeled complete distillation or reflux apparatus setups as single items.
- **Pros**: Simplifies physics and mesh rendering.
- **Cons**: Destroys player agency and sandbox experimentation; prevents custom lab setups.
- **Rejection Reason**: Directly contradicts the core Labcraft design pillar of creative, authentic laboratory experimental design.

## Consequences

### Positive
- Robust, jitter-free physical stability on uneven terrain and lab benches.
- Realistic laboratory assembly mechanics adhering to ASTM standards.
- Deterministic mass and fluid transport tracing through complex distillation columns.
- Clear separation between physics simulation and logical chemical transport.

### Negative
- Requires maintaining dual hierarchies: Unreal component attachment tree and logical DAG transport graph.
- Detaching intermediate glassware pieces requires graph traversal to split assemblies.

## Risks & Mitigations
- **Risk: Unbalanced Physics Tipping**: A high center of mass on an un-clamped tripod may tip unexpectedly when filled.
  - *Mitigation*: Trigger visual warning toasts via HUD when tilt exceeds $0.75 \theta_{\text{spill}}$ and enforce iron lab stand clamping for multi-piece tall assemblies.
- **Risk: Overpressure Explosion in Closed Loop**: Sealing an apparatus without a vent port while heating causes runaway pressure.
  - *Mitigation*: Flag closed circuits in `ValidateAssemblyCircuit()` and trigger physical glass shattering (`ShatterGlassware`) when internal pressure exceeds borosilicate limit (3.5 bar).

## GDD Requirements Addressed

| GDD System | Requirement | How This ADR Addresses It |
|------------|-------------|--------------------------|
| `glassware-physics.md` | §2.1 ASTM Ground-Glass Joint DAG | Standard taper sockets with DFS validation in `AApparatusAssemblyActor` |
| `glassware-physics.md` | §2.2 Torricelli Outflow & Dynamic Spill | Formula $Q = C_d A \sqrt{2gh}$ implemented in `EvaluateTiltAndSpill` |
| `glassware-physics.md` | §2.3 Center-of-Mass Terrain Placement | Ground line-trace alignment and throttled composite CoM calculations |

## Performance Implications
- **CPU**: Graph traversal runs only on connection/disconnection ($< 0.05\,\text{ms}$). Fluid routing across 20 active assemblies consumes $< 0.3\,\text{ms}$ per frame.
- **Memory**: Tiny footprint ($< 1\,\text{KB}$ per assembly actor).
- **Load Time**: Zero impact; assembled state serializes as list of Actor GUID pairs.
- **Network**: Replicates root transform and joint connection events; intermediate transport runs locally on clients or authoritatively on server.

## Migration Plan
1. Ensure all procedural glassware meshes from Blender asset generation include socket points named `Socket_Joint_Male_14_20`, etc.
2. Verify `GlasswarePhysicsTest.cpp` covers ASTM socket mismatch rejections.

## Validation Criteria
- Automated test `Labcraft.Glassware.ASTMJointCompatibility` passes with 100% assertions.
- Automated test `Labcraft.Glassware.TorricelliDrainage` confirms mass balance.
- 5-piece distillation train remains physically stable on a 25-degree sloped terrain test map.

## Related
- Depends On: `ADR-0001` (Numerical Kinetic Solver)
- Enables: `ADR-0003` (Dual-Resource Inventory), `ADR-0004` (Borosilicate Shading)
- Design Document: `design/gdd/glassware-physics.md`
