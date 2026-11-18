# ADR-0003: Dual-Resource Inventory & Continuous Molar Accounting

## Status
Accepted

## Date
2026-11-18

## Last Verified
2026-11-18

## Decision Makers
- Systems Designer (Economy & Chemical Kinetics)
- Gameplay Programmer (Inventory & Progression)
- Technical Director (Architecture & Engine Boundaries)

## Summary
Reconcile discrete integer inventory equipment slots (10–40 slots scaling with character Dexterity and equipment tier) with continuous floating-point chemical mass, volume, and molar accounting ($V = m / \rho(T)$). Implement a transactional two-phase reservation/commit protocol (`ReserveChemicalTransfer`, `CommitChemicalTransfer`, `RollbackChemicalTransfer`) between the inventory container system and the reaction engine. Isolate high-frequency molar changes from the Gameplay Ability System (GAS), utilizing GAS solely for discrete character attributes and status effects while storing chemical molar quantities in double-precision structures to eliminate floating-point conservation drift.

## Engine Compatibility

| Field | Value |
|-------|-------|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | Core |
| **Layer** | Core |
| **Knowledge Risk** | LOW |
| **References Consulted** | `docs/engine-reference/unreal/VERSION.md`, `Source/Labcraft/Public/RPG/LabcraftCharacterAttributes.h`, `design/gdd/inventory-system.md` |
| **Post-Cutoff APIs Used** | None |
| **Verification Required** | Transaction rollback on container breakage, exact mass conservation during item transfers, volume thermal expansion overflow checks |

## ADR Dependencies

| Field | Value |
|-------|-------|
| **Depends On** | ADR-0001 (Chemical mixture representation), ADR-0002 (Glassware container definitions) |
| **Enables** | None |
| **Blocks** | Epic: `inventory-system` |
| **Ordering Note** | Connects gameplay equipment management to physical chemistry simulation |

## Context

### Problem Statement
In RPG gameplay, inventory systems must be legible, organized, and rewarding. Labcraft uses a RuneScape-inspired discrete slot inventory (starting at 10 slots at Tier 1 and expanding to 40 slots at Tier 4 based on character Dexterity and backpack upgrades). Glassware (flasks, beakers, test tubes) and solid equipment (burners, stands, spatulas) occupy discrete integer slots.

However, chemistry is fundamentally continuous: a flask may contain 0.142 moles of acetone, 0.035 moles of iodine, and 50 mL of water, where the solution's volume expands and contracts dynamically with temperature according to physical density $\rho(T)$. If inventory transactions treat chemicals as discrete stackable items, fractional molar stoichiometry is lost. Conversely, if chemistry is decoupled from inventory, players could dupe reagents during container transfers or exploit volume expansion to bypass inventory capacity.

### Constraints
- Canonical units at the inventory boundary are strictly SI: mass in kilograms ($\text{kg}$), volume in litres ($\text{L}$), temperature in Kelvin ($\text{K}$), and density in $\text{kg}/\text{L}$.
- No chemical mass or moles may be lost or created during item transfers, container pouring, or inventory packing.
- High-frequency chemical kinetics (running at 100 Hz in the reaction engine) must not trigger expensive Gameplay Ability System (GAS) replication or attribute recalculations on the player.

### Requirements
- Provide a two-phase transactional boundary between discrete inventory slots and continuous reaction mixtures.
- Enforce volume capacity limits: if liquid thermal expansion causes $V > V_{\text{vessel}}$, trigger overflow spillage.
- Maintain double-precision molar accounting across all save/load and transfer operations.

## Decision

We decide to implement the Dual-Resource Inventory & Continuous Molar Accounting pattern:

1. **Two-Tier Resource Separation**:
   - **Tier 1 (Discrete Equipment Slots)**: Handled by `ULabcraftInventoryComponent`. Glassware, instruments, and dry tools occupy integer slots (e.g., 250 mL Erlenmeyer = 1 slot, 2000 mL heating mantle = 2 slots).
   - **Tier 2 (Continuous Chemical Payloads)**: Each container item holds an internal `FChemicalMixture` payload containing continuous molar quantities of chemical species ($n_i$), total mass ($m = \sum n_i M_i$), and temperature ($T$).

2. **Two-Phase Reservation/Commit Protocol**:
   All reagent transfers between vessels or between inventory lots and reaction apparatus must execute through atomic transactions:
   ```text
   Phase 1 (Reservation):
     FChemicalTransferReservation Token = Inventory->ReserveChemicalTransfer(
         SourceContainer, TargetContainer, MolarTransferRequest);
     // Verifies source has sufficient moles and target has sufficient physical volume V_free.
     // Puts source moles into a 'Reserved' state.

   Phase 2a (Commit - on success):
     Inventory->CommitChemicalTransfer(Token);
     // Atomically deducts from source, adds to target, recalculates target temperature & density.

   Phase 2b (Rollback - on interruption/spill/breakage):
     Inventory->RollbackChemicalTransfer(Token);
     // Restores reserved moles to source without loss.
   ```

3. **Separation of GAS from Chemical Kinetics**:
   - Player character attributes (`CurrentHealth`, `CurrentStamina`, `Dexterity`, `ScientificHonor`) are managed via Gameplay Ability System (`ULabcraftCharacterAttributes` refactored to derive from `UAttributeSet`).
   - Chemical reaction kinetics, molar concentrations, and thermal changes operate exclusively inside pure C++ structures and actor components (`UGlasswarePhysicsComponent`).
   - GAS is invoked strictly for discrete events: applying Gameplay Effects for toxic vapor inhalation, acid skin burns, or encumbrance debuffs when total inventory mass exceeds the player's carry limit.

4. **Double-Precision Conservation**:
   - All internal molar numbers and masses are stored as `double` (64-bit float).
   - Conversions to `float` are permitted only at the presentation boundary for UMG/CommonUI display text.

### Architecture Diagram

```text
┌────────────────────────────────────────────────────────────────────────┐
│ PLAYER INVENTORY (ULabcraftInventoryComponent)                         │
│  - Slot Capacity: 10 to 40 Discrete Slots (Scaled by Dexterity Tier)   │
│  - Total Mass: Sum(Equipment Mass + Chemical Mass)                     │
│                                                                        │
│  Slot 0: [Erlenmeyer Flask 250mL] ───► FChemicalMixture                │
│  Slot 1: [Reagent Bottle 500mL]   ───► FChemicalMixture                │
│  Slot 2: [Bunsen Burner]          ───► Empty (Dry Equipment)           │
└───────────────────────────────────┬────────────────────────────────────┘
                                    │
               Two-Phase Transaction Boundary (Atomic)
               ReserveTransfer -> CommitTransfer / Rollback
                                    │
                                    ▼
┌────────────────────────────────────────────────────────────────────────┐
│ WORLD REACTION APPARATUS (AGlasswareItemActor / AApparatusAssemblyActor)│
│  - Continuous Reaction Engine (FKineticIntegrator @ 100 Hz)            │
│  - Dynamic Thermal Density: V(T) = Mass / Density(T)                   │
│  - Overfill Spill Check: If V(T) > V_max -> Trigger Surface Spill     │
└────────────────────────────────────────────────────────────────────────┘
```

### Key Interfaces

```cpp
USTRUCT(BlueprintType)
struct FChemicalTransferReservation
{
    GENERATED_BODY()

    UPROPERTY()
    FGuid TransactionID;

    UPROPERTY()
    bool bIsValid = false;

    UPROPERTY()
    double ReservedMassKg = 0.0;

    UPROPERTY()
    double ReservedVolumeLiters = 0.0;
};

class LABCRAFT_API ULabcraftInventoryComponent : public UActorComponent
{
public:
    FChemicalTransferReservation ReserveChemicalTransfer(
        UGlasswareItemActor* Source,
        UGlasswareItemActor* Target,
        const TMap<FString, double>& RequestedMoles);

    bool CommitChemicalTransfer(const FChemicalTransferReservation& Reservation);
    void RollbackChemicalTransfer(const FChemicalTransferReservation& Reservation);
};
```

### Implementation Guidelines
- Programmers must never deduct chemical moles without obtaining a valid `FChemicalTransferReservation`.
- High-frequency chemical integration ticks must never broadcast GAS Gameplay Effects per frame; status effects must trigger only on crossing threshold concentrations (e.g., $C_{\text{vapor}} > \text{IDLH}$).
- Volume checks must evaluate thermal expansion dynamically: $V = \frac{m}{\rho(T)}$. A closed container heated past its volume capacity must raise an overpressure warning.

## Alternatives Considered

### Alternative 1: Discrete Chemical "Units" / Stacking (e.g., 1 Item = 100 mL)
- **Description**: Treat chemicals like standard RPG stackable items with discrete integer quantities.
- **Pros**: Simplifies UI and standard inventory grids.
- **Cons**: Destroys accurate chemical stoichiometry; impossible to represent fractional molar ratios in catalytic reactions or titration endpoints.
- **Rejection Reason**: Incompatible with first-principles chemistry simulation.

### Alternative 2: Infinite Fluid Pouch / Abstract Resource Pool
- **Description**: Store chemicals in an abstract fluid wallet without physical container association.
- **Pros**: Eliminates container slot management.
- **Cons**: Removes glassware handling, physical container constraints, and spatial survival gameplay.
- **Rejection Reason**: Contradicts laboratory craft fantasy.

## Consequences

### Positive
- Perfect reconciliation between RPG backpack progression and physical chemistry stoichiometry.
- Zero chemical duplication or deletion during interrupted actions or lag spikes.
- Clear performance boundary: Game thread UI and GAS remain lightweight while physical chemistry runs at 100 Hz.

### Negative
- Requires maintaining explicit transaction lifecycles for pouring and pipetting.
- Additional serialization complexity in save games for continuous mixture states.

## Risks & Mitigations
- **Risk: Single-Precision Floating-Point Drift**: Repeated transfers of fractional milliliters could lead to non-zero remainder ghost moles.
  - *Mitigation*: Store all quantities in 64-bit `double` and snap residual moles $< 10^{-12}\,\text{mol}$ to zero.
- **Risk: Thermal Expansion Container Burst in Backpack**: Heating a sealed vial and placing it into inventory could explode in the backpack.
  - *Mitigation*: Add container stress warnings to the item tooltip and prevent placing actively boiling sealed vessels into non-protective backpack slots.

## GDD Requirements Addressed

| GDD System | Requirement | How This ADR Addresses It |
|------------|-------------|--------------------------|
| `inventory-system.md` | §1.2 Equipment Slots vs Chemical Mass | Discrete slot grid with continuous molar mixture payloads |
| `inventory-system.md` | §2.1 Two-Phase Reaction Reservation | `ReserveChemicalTransfer` / `CommitChemicalTransfer` transaction protocol |
| `inventory-system.md` | §3.1 Thermal Expansion & Density Bounds | Real-time density calculation $V = m / \rho(T)$ with overfill spillage |

## Performance Implications
- **CPU**: Transaction validation takes $< 0.02\,\text{ms}$ on pouring interaction.
- **Memory**: Each active chemical mixture occupies $< 256\,\text{bytes}$ in memory.
- **Load Time**: Minimal overhead; serialized compactly as binary arrays of `(CompoundID, Moles)` tuples.
- **Network**: Only transactional commit results replicate across server-client boundaries.

## Migration Plan
1. Refactor `ULabcraftCharacterAttributes` to derive from `UAttributeSet` for standard GAS player stats.
2. Implement `FChemicalTransferReservation` transaction methods in `Labcraft` inventory module.
3. Validate with automation test `RPGAttributesTest.cpp` and `ChemicalDatabaseTest.cpp`.

## Validation Criteria
- Automated test verifies that transferring 0.123456 moles of ethanol across 1,000 successive containers conserves mass to within $10^{-10}\,\text{kg}$.
- Interrupted pouring transfers cleanly rollback with zero ghost reagent creation.

## Related
- Depends On: `ADR-0001` (Numerical Kinetic Solver), `ADR-0002` (Apparatus Joint DAG)
- Design Document: `design/gdd/inventory-system.md`
