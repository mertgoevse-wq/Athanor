# Character Progression, Attributes & RPG Systems

> **Status:** Draft
> **Last Updated:** 2026-11-17
> **Implements Pillars:** Mastery, Progression, Immersion, Discovery, Roleplaying depth

## Summary

Character Progression, Attributes & RPG Systems defines the player character's growth, personal attributes, gear upgrading, moral alignment, and high-tier endgame capabilities. The system features: (1) an attribute and health point (HP) leveling track that scales character survivability; (2) specialized clandestine skills including **Theft, Lockpicking, Safe-cracking, and Infiltration** for acquiring restricted reagents; (3) a physical **Dexterity and Finger-Fitness** attribute that damps hand tremors and governs micropipetting and stopcock precision; (4) a **RuneScape-style inventory and gear tiering system** where tools and protective apparel upgrade across 5 discipline tiers; (5) a dynamic **Honour, Academic Respect & Underground Reputation** network with faction trust dynamics; and (6) an endgame **Creature Summoning & Alchemical Awakening** system where legendary entities (e.g., Pyrophoric Phoenix, Bio-Alchemical Dragons) are synthesized and awakened through multi-stage biochemical/alchemical questlines.

> **Quick reference** — Layer: `Core/Gameplay` · Priority: `MVP` · Key deps: `Skill Progression`, `Inventory System`, `Reaction Engine`, `Storyline & Quests`, `Safety & Accidents`

---

## 1. Overview

The character system blends hard-science simulation with classic RPG progression. Characters develop six core attributes: Constitution (governing maximum HP and toxin tolerance), Dexterity/Finger-Fitness (governing manual manipulation steadiness and reaction times), Clandestine Agility (governing stealth, lockpicking, and sleight of hand), Intellect (governing analytical instrument resolution and recipe comprehension), Chemical Acuity (governing sensory evaluation and colorimetric judgment), and Charisma (governing academic debate, black-market bargaining, and regulatory evasion). High-tier alchemists progress from basic student glassware to automated liquid-handling rigs, navigate delicate ethical balances between academic prestige and underground trust, and ultimately conduct legendary alchemical awakenings.

---

## 2. Player Fantasy

- **Rags-to-Alchemist Mastery:** Begin as an unsteady undergraduate fumbling with broken test tubes and low HP, evolving into a grandmaster alchemist with high physical stamina, ironclad contamination resistance, and master-tier equipment.
- **The Clandestine Infiltrator:** Sneak into university stockrooms after hours, pick electronic keycard locks, and crack temperature-controlled narcotic safes to liberate rare precursors and restricted catalysts.
- **Physical Finger-Fitness:** Feel tangible mechanical growth as high Dexterity transforms turbulent hand tremors into buttery-smooth micro-pipetting and precision stopcock control.
- **Moral Identity & Consequences:** Shape your identity as a revered academic dean adhering to strict safety codes, an infamous underground synthesist supplying the black market, or an independent corporate mercenary.
- **Mythic Scientific Awakening:** Pursue the pinnacle of alchemical mastery—synthesizing life itself through intense pyrophoric and recombinant biochemical reactions that awaken legendary creatures.

---

## 3. Detailed Rules

### 3.1 Base Attributes & HP Leveling
The player character possesses six core attributes rated from level 1 to 99:
1. **Constitution ($CON$):** Determines Max HP ($HP_{max}$), chemical burn mitigation, systemic toxicity resistance, and recovery rate from hospitalisation.
2. **Dexterity / Finger-Fitness ($DEX$):** Governs tremor suppression ($\sigma_{tremor}$), pouring angle precision, burette stopcock sensitivity, and micropipette plunger accuracy.
3. **Clandestine Agility ($CLAN$):** Governs lockpicking difficulty tolerance, safe-cracking tumbler sweet-spots, stealth movement noise, and sleight-of-hand reagent pocketing speed.
4. **Intellect ($INT$):** Unlocks advanced reaction retrosynthesis trees, spectral deconvolution speed, and complex reaction optimization algorithms.
5. **Chemical Acuity ($ACU$):** Improves visual identification of precipitates, smell/odor recognition thresholds, and TLC spot resolution.
6. **Charisma / Standing ($CHA$):** Influences reagent purchase discounts, regulatory audit leniency, academic grant approval rates, and black-market commission cuts.

### 3.2 Theft, Lockpicking & Infiltration Mechanics
1. **Security Tiers:** Academic, industrial, and government facilities protect reagents behind five lock tiers:
   - *Tier 1 (Cabinet Keypad):* Simple tumbler/electronic pin locks holding general solvents and common salts.
   - *Tier 2 (Chemical Safe):* Standard steel dial safes holding controlled schedule-IV chemicals and precious metal catalysts.
   - *Tier 3 (Ventilated Precursor Vault):* Multi-pin electronic deadbolts holding scheduled precursors (pseudoephedrine, safrole, ergotamine).
   - *Tier 4 (Hazardous Bio/Radio Chamber):* Biometric scan + dual-keycard interlocks holding radioisotopes and toxic viral vectors.
   - *Tier 5 (State Research Sanctuary):* Timed vault doors requiring multi-stage cracking algorithms and EMP circuit bypasses.
2. **Lockpicking Mini-Game:** Physical lockpicking simulates tension wrench torque and pick height. Higher $CLAN$ level increases sweet-spot angle and pin break tolerance.
3. **Safe-Cracking Audio Mechanics:** Dial safe-cracking requires listening to rotational tumbler clicks (visualized on HUD with high $ACU$ or headphone spatial audio).
4. **Sleight of Hand (Pocketing):** When an NPC lab inspector or mentor is present, pocketing a reagent requires passing an opposed check:
   $$CLAN_{\text{roll}} \text{ vs. } NPC_{\text{perception}}$$
   Failing triggers an immediate **Caught Stealing Event**, increasing police heat and slashing local reputation.

### 3.3 Dexterity & Finger-Fitness System
1. **Tremor Damping:** Hand tremors (natural webcam jitter or simulated character fatigue) are physically damped by the character's $DEX$ score.
2. **Pipetting Accuracy:** When dispensing sub-microliter volumes ($0.1 - 10.0\ \mu\text{L}$), higher $DEX$ levels snap plunger stop depths to nominal calibration marks, eliminating meniscus overshoot.
3. **Stopcock Flow Control:** Fine titration near the equivalence point (pink phenolphthalein end-point) requires dropwise dispensing ($0.05\text{ mL/drop}$). High $DEX$ guarantees single-drop delivery without accidental stream release.

### 3.4 RuneScape-Style Equipment & Inventory Progression
Equipment advances through 5 progressive material tiers corresponding to discipline ranks:
1. **Tier 1 (Student / Novice):** Standard cotton lab coat (basic spill absorption), nitrile gloves (low solvent resistance), standard borosilicate beakers, manual plastic pipettes. Inventory capacity: 16 discrete slots, $15\text{ kg}$ weight limit.
2. **Tier 2 (Technician / Adept):** Heavy-duty Nomex coat (fire-retardant), neoprene gloves (acid/base resistant), amber light-shielded glassware, mechanical push-button pipettes. Inventory capacity: 24 discrete slots, $25\text{ kg}$ weight limit.
3. **Tier 3 (Research Fellow / Expert):** Teflon-coated fluoropolymer lab suit, butyl rubber gauntlets (high vapor resistance), high-vacuum ground-glass joints, ergonomic micropipettes with digital displays. Inventory capacity: 32 discrete slots, $40\text{ kg}$ weight limit.
4. **Tier 4 (Principal Investigator / Master):** Positive-pressure hazmat suit with internal HEPA air filtration, silver-shield laminated gloves, automated electronic multichannel pipettes, quartz high-temperature vessels. Inventory capacity: 48 discrete slots, $60\text{ kg}$ weight limit.
5. **Tier 5 (Alchemical Grandmaster):** Hermetic titanium-weave alchemical battle-labcoat (impervious to all acids, flames, and radiation up to 500 mSv), haptic exoskeleton gloves (zero fatigue, absolute micro-precision), diamond-coated reaction autoclaves, automated robotic microfluidic synthesizers. Inventory capacity: 64 discrete slots, $100\text{ kg}$ weight limit.

### 3.5 Honour, Academic Respect & Underground Reputation
The player's social identity is tracked across four orthogonal reputation axes ($[-1000, +1000]$):
1. **Academic Respect ($R_{acad}$):** Earned through publishing high-purity syntheses, peer review, and passing safety audits. Unlocks university dean grants, advanced beamline access, and visiting professorships.
2. **Underground Trust ($R_{und}$):** Earned through completing clandestine black-market deliveries, synthesising novel uncatalogued phenethylamines/tryptamines, and cracking rival vaults. Unlocks clandestine chemists, counterfeit identity brokers, and illicit chemical bulk suppliers.
3. **Regulatory Heat ($H_{reg} \in [0, 1000]$):** Increases when chemical inventory audits detect missing precursors, when toxic waste is illegally dumped in the city, or when police detect laboratory chemical burns. High heat triggers surprise DEA/regulatory raids, asset freezes, and checkpoint inspections.
4. **Ethical Standing / Honour ($H_{hon} \in [-1000, +1000]$):** Altruistic acts (e.g., manufacturing life-saving antidotes, testing street samples for toxic fentanyl contaminants, cleaning environmental river spills) raise Honour; predatory or weaponized chemical syntheses lower it.

### 3.6 Creature Summoning & Alchemical Awakening
High-tier alchemists can unlock the lost art of biochemical/alchemical awakening through legendary multi-stage questlines:
1. **The Pyrophoric Phoenix:**
   - *Concept:* An entity born from controlled organometallic phosphorus allotropes, pyrophoric silanes, and self-catalyzing redox cascades.
   - *Synthesis Protocol:* Requires preparing a triple-distilled triethylborane/white phosphorus matrix, stabilized in an inert argon-saturated quartz crucible, ignited under laser pulse resonance.
   - *Companion Utility:* Provides a permanent ambient heating aura (acts as a portable hotplate/mantle up to $800\text{ K}$), accelerates endothermic reaction rates by 25%, and can sacrifice itself to instantly revive the player from fatal explosions.
2. **The Bio-Alchemical Dragon:**
   - *Concept:* A bio-engineered chimera grown in an advanced perfusion bioreactor, combining reptilian genome fragments, hyper-dense chitinous armor plated with organo-silicon polymers, and an internal enzymatic hypergolic propellant organ.
   - *Synthesis Protocol:* Requires 80 hours of simulated continuous perfusion culture, precise CRISPR-Cas9 genetic insertion of fire-resistant extremophile genes, and feeding a diet of pyrophoric nitrocellulose and liquid oxygen carriers.
   - *Companion Utility:* Functions as an all-terrain mount capable of rapid aerial flight across all 6 open-world regions, possesses an internal high-pressure reflux gland for bulk field synthesis, and incinerates hazardous chemical spill zones with targeted plasma exotherms.
3. **Summoning Ritual Matrix:** Summonings are not magical incantations; they are complex thermodynamic operations requiring catalytic circle geometry, precise stoichiometry, and real-time gas exhaust management. Failure results in massive high-explosive detonation and catastrophic toxic fallout.

---

## 4. Formulas

### 4.1 Maximum HP Scaling
$$HP_{max} = HP_{base} + \lfloor 15.0 \cdot (CON - 1)^{1.25} \rfloor$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $HP_{max}$ | float64 | $100.0 - 2,500.0$ | Attribute Set | Maximum character health points |
| $HP_{base}$ | float64 | $100.0$ | Constant | Baseline student health |
| $CON$ | int32 | $1 - 99$ | Character State | Constitution attribute level |

### 4.2 Finger-Fitness Tremor Damping
$$\sigma_{tremor}(DEX, \text{Fatigue}) = \sigma_0 \cdot \exp\left(-0.035 \cdot DEX\right) \cdot (1.0 + 0.5 \cdot \text{Fatigue})$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $\sigma_{tremor}$| float64 | $0.05 - 5.0\text{ mm}$ | Output | Standard deviation of physical hand tremor |
| $\sigma_0$ | float64 | $5.0\text{ mm}$ | Baseline | Raw untrained baseline tremor magnitude |
| $DEX$ | int32 | $1 - 99$ | Character State | Dexterity / Finger-Fitness level |
| $\text{Fatigue}$ | float64 | $0.0 - 1.0$ | Physical State | Character physical/mental exhaustion factor |

### 4.3 Theft Detection Probability
$$P_{detect} = \text{clamp}\left(\frac{BaseAlert \cdot (1.0 - 0.008 \cdot CLAN) \cdot LightFactor}{CamDist \cdot StealthMod}, 0.01, 0.99\right)$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $P_{detect}$ | float64 | $0.01 - 0.99$ | Output | Probability per second of being detected |
| $BaseAlert$ | float64 | $1.0 - 5.0$ | Security Profile | Guard/camera vigilance multiplier |
| $CLAN$ | int32 | $1 - 99$ | Character State | Clandestine Agility level |
| $LightFactor$ | float64 | $0.2 - 1.5$ | Environmental | Ambient illumination factor (shadow vs daylight) |
| $CamDist$ | float64 | $\ge 1.0\text{ m}$ | Spatial Engine | Distance to nearest sensor/guard |
| $StealthMod$ | float64 | $1.0 - 3.0$ | Apparel State | Noise-dampening gear multiplier |

### 4.4 Alchemical Awakening Resonance Score
$$\Phi_{summon} = 0.35 \left(\frac{Q_{reaction}}{100}\right) + 0.25 \left(\frac{INT + ACU}{198}\right) + 0.20 \left(\frac{E_{purity}}{100}\right) + 0.20 \left(1.0 - \frac{|T_{core} - T_{target}|}{T_{target}}\right)$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $\Phi_{summon}$| float64 | $0.0 - 1.0$ | Output | Awakening harmony index ($\ge 0.85$ required for success) |
| $Q_{reaction}$| float64 | $0 - 100$ | Reaction Engine | Quality score of the synthesis phase |
| $INT, ACU$ | int32 | $1 - 99$ | Character State | Intellect and Chemical Acuity attributes |
| $E_{purity}$ | float64 | $0 - 100\%$ | Analytical Data | Purity of the catalyst/reagent matrix |
| $T_{core}$ | float64 | $\text{Kelvin}$ | Thermal Model | Actual core reactor temperature |
| $T_{target}$ | float64 | $\text{Kelvin}$ | Ritual Spec | Theoretical target activation temperature |

---

## 5. Edge Cases

- **Lockpick Fracture:** If tension exceeds maximum safe torque while picking a high-security lock, the pick shatters with a loud audible acoustic ping ($85\text{ dB}$ within $10\text{ m}$ radius), alerting nearby guards and jamming the keyway for 60 seconds.
- **Theft Caught in Action:** If an NPC witnesses theft, they do not trigger instant combat; they raise the alarm, lock facility exit gates, and report the missing lot number to the central chemical database, flagging any future sale as stolen goods.
- **Awakening Detonation:** If $\Phi_{summon} < 0.50$ at the moment of catalytic ignition, the containment vessel instantly detonates with a blast yield equivalent to $5\text{ kg TNT}$, obliterating the lab, triggering a Level 5 hazmat emergency, and hospitalizing the player.
- **Extreme High Dexterity:** At $DEX = 99$, tremors drop below optical sensor noise floors ($< 0.05\text{ mm}$), enabling flawless pipette aliquoting down to $0.01\ \mu\text{L}$ with zero calibration drift.

---

## 6. Dependencies

- **Upstream (Depends on):**
  - `Skill Progression` (`design/gdd/skill-progression.md`) — supplies base skill tree tiers and unlocks skill points to invest into attributes.
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — computes the reaction quality $Q$ and thermal dynamics governing alchemical awakenings.
  - `Inventory System` (`design/gdd/inventory-system.md`) — manages gear slots, wearable equipment items, and reagent inventory transactions.
- **Downstream (Depended on by):**
  - `Storyline & Quests` (`design/gdd/storyline-quests.md`) — gates questlines behind attribute thresholds, reputation levels, and summoning achievements.
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — reads $HP_{max}$ and Constitution to mitigate toxic chemical exposure and trauma.
  - `Open World` (`design/gdd/open-world.md`) — integrates stealth infiltration volumes, security guard perception cones, and dragon aerial travel.

---

## 7. Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `BaseCharacterHP` | float64 | $100.0$ | $50.0 - 200.0$ | Starting health for novice characters |
| `MaxAttributeLevel` | int32 | $99$ | $50 - 100$ | Hard cap for all six core attributes |
| `LockpickBreakTorque` | float64 | $1.20\text{ N}\cdot\text{m}$ | $0.50 - 3.00\text{ N}\cdot\text{m}$ | Mechanical stress limit before lockpick failure |
| `PhoenixReviveCooldownHours`| float64 | $24.0\text{ h}$ | $1.0 - 72.0\text{ h}$ | In-game cooldown before Phoenix can save player from death |
| `DragonFlightSpeedKmh` | float64 | $120.0\text{ km/h}$| $50.0 - 250.0\text{ km/h}$| Fast-travel flight velocity across open-world regions |
| `ReputationDecayRate` | float64 | $0.05/\text{day}$ | $0.01 - 0.20/\text{day}$| Natural drift of reputation back toward neutral over time |

---

## Acceptance Criteria

Implement as deterministic Unreal Automation Specs under `Labcraft.Character.*`, `Labcraft.Theft.*`, `Labcraft.Reputation.*`, and `Labcraft.CreatureSummoning.*`.

1. `Labcraft.Character.Attribute.HPScaling` — **GIVEN** a character advancing from Constitution 1 to 50, **WHEN** $HP_{max}$ is evaluated, **THEN** health scales monotonically from $100.0$ to $2,042.0 \pm 1.0$ HP.
2. `Labcraft.Character.Attribute.TremorDamping` — **GIVEN** Dexterity 80, **WHEN** physical hand tremor is sampled, **THEN** $\sigma_{tremor}$ is reduced by $> 90\%$ compared to baseline Dexterity 1.
3. `Labcraft.Theft.Lockpicking.PinSuccess` — **GIVEN** a Tier 2 chemical safe, **WHEN** the player aligns pick angle within the $\pm 3.5^\circ$ sweet-spot and applies valid torque, **THEN** the tumbler successfully sets.
4. `Labcraft.Theft.Lockpicking.PickBreak` — **GIVEN** torque exceeding $1.20\text{ N}\cdot\text{m}$ outside the sweet-spot, **WHEN** stress updates, **THEN** the pick breaks, an acoustic alert event fires, and the lock jams.
5. `Labcraft.Theft.Stealth.DetectionScaling` — **GIVEN** a security guard $10\text{ m}$ away in shadow, **WHEN** $CLAN$ increases from 10 to 90, **THEN** detection probability $P_{detect}$ decreases by $> 60\%$.
6. `Labcraft.Theft.Reputation.CrimePenalty` — **GIVEN** a player caught stealing from the University stockroom, **WHEN** the theft event resolves, **THEN** Academic Respect drops by at least $150$ points and Regulatory Heat increases by at least $200$ points.
7. `Labcraft.Character.Equipment.TierSlotExpansion` — **GIVEN** a player equipping Tier 4 Hazmat gear, **WHEN** inventory capacity is queried, **THEN** available slots expand from 16 to 48 and weight capacity reaches $60\text{ kg}$.
8. `Labcraft.Reputation.Faction.UndergroundTrust` — **GIVEN** successful delivery of $99\%$ pure illicit phenethylamine, **WHEN** quest completes, **THEN** Underground Trust increases by $100$ and black-market vendor prices discount by $10\%$.
9. `Labcraft.CreatureSummoning.Phoenix.AwakeningSuccess` — **GIVEN** ritual parameters meeting $\Phi_{summon} = 0.92 \ge 0.85$, **WHEN** the ignition pulse triggers, **THEN** the Pyrophoric Phoenix entity spawns and bounds to the player character.
10. `Labcraft.CreatureSummoning.Phoenix.LethalRevive` — **GIVEN** a player with an active Phoenix companion taking lethal explosive damage, **WHEN** HP hits zero, **THEN** Phoenix consumes its life energy, revives player to 100% HP, and enters a 24-hour cooldown.
11. `Labcraft.CreatureSummoning.Dragon.FlightMount` — **GIVEN** the awakened Bio-Alchemical Dragon summoned in the open world, **WHEN** mounted, **THEN** the player transitions to aerial flight mode with speed exceeding $100\text{ km/h}$.
12. `Labcraft.CreatureSummoning.CatastrophicFailure` — **GIVEN** an awakening reaction with $\Phi_{summon} = 0.35 < 0.50$, **WHEN** reaction initiates, **THEN** a catastrophic detonation event triggers, destroying the vessel and applying 1000 damage to the surrounding radius.
