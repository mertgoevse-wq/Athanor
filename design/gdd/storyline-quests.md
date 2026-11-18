# Storyline & Quests

> **Status:** Draft
> **System:** `storyline-quests`
> **Engine/Test Context:** Unreal Engine 5.4 / Unreal Automation Spec
> **Last Updated:** 2026-11-17
> **Implements Pillars:** Scientific authenticity, learning through consequence, recoverable failure, mastery

## Summary

Storyline & Quests defines a deterministic, single-player narrative framework connecting 14 lab-specific arcs through scientific evidence, mentor–rival–regulator relationships, reputation consequences, and recoverable branch outcomes. Each storyline turns discipline practice into authored decisions rather than detached errands: the player investigates, validates, presents, withholds, or challenges simulated findings, while failures redirect the arc instead of ending the game. Drug-related content remains simulation-only and non-actionable throughout.

> **Quick reference** — Layer: `Feature` · Priority: `MVP` · Key dependencies: `Lab Types`, `Reaction Engine`, `Analytical Instruments`, `Inventory System`, [`Skill Progression`](skill-progression.md), `Reputation & Honour` ([`reputation-honour.md`](reputation-honour.md), being authored in parallel)

## Overview

The player advances from specialist novice towards Principal Investigator by completing one authored storyline for each configured lab type. Every arc has a mentor who teaches the discipline's legitimate practice, a rival who pressures or contests that practice, and a regulator who tests whether the player's evidence and conduct can withstand scrutiny. Quests use stable identifiers, explicit prerequisites, objective predicates, item reservations, branch flags, and idempotent consequences. Lab credentials and skills establish capability through [`skill-progression.md`](skill-progression.md); conduct and social standing establish trust through `Reputation & Honour` in [`reputation-honour.md`](reputation-honour.md). The narrative layer consumes those facts but does not silently grant credentials, alter skill calculations, or redefine reputation rules.

The 14 arcs may be played in any order allowed by lab and quest prerequisites. Cross-lab references recognise prior decisions, but no storyline is required to resolve another storyline's critical path. The convergence quest that recognises the player as Principal Investigator becomes available after every lab storyline has reached a recorded terminal resolution and its completion consequences have committed. Scientific and institutional tensions remain fictionalised and non-procedural: quests test interpretation, documentation, ethics, and simulated evidence rather than providing actionable laboratory instructions.

## Player Fantasy

- **Immersion — scientist in society:** Practise a discipline whose work matters beyond the bench, then face credible pressure from teachers, competitors, institutions, and affected communities.
- **Understanding — evidence has limits:** Learn that a result is not a conclusion until provenance, uncertainty, reproducibility, chain of custody, and ethical authority have been examined.
- **Agency — consequential authorship:** Decide whom to trust, what standard of proof is sufficient, and whether to publish, challenge, disclose, license, remediate, or pause. Branches alter relationships and later context without pretending every choice is equally honourable.
- **Mastery — Principal Investigator:** Integrate all 14 disciplines, recover from failed work, and earn leadership by producing defensible evidence under competing incentives.
- **Motivation alignment:** In Self-Determination Theory terms, scientific objectives build **competence**, branch choices preserve **autonomy**, and recurring mentor, rival, regulator, and community relationships create **relatedness**. Achievers receive visible arc closure; Explorers uncover optional evidence and cross-lab context.

## Detailed Rules

### Canonical Quest Record

1. Every storyline, quest, objective, branch, consequence bundle, and reserved item has an immutable, data-authored identifier. Display names may change without changing save keys.
2. Every quest record contains: `StorylineID`, `LabType`, `QuestID`, content version, owning role, prerequisite quest IDs, required world flags, lab and skill requirements, reputation requirement, conflict tags, objective list, branch definitions, consequence bundles, failure policy, fallback contact, estimated-duration inputs, and safety classification.
3. The owning role is `Mentor`, `Rival`, `Regulator`, or `System`. The named character may present the quest, but state belongs to the quest record rather than the NPC instance.
4. Valid objective types are `Observe`, `CollectEvidence`, `Analyse`, `Interpret`, `Present`, and `Choose`. An objective definition specifies its predicate, evidence provenance requirement, reservation policy, checkpoint boundary, and failure policy.
5. Drug, controlled-substance, genetic, radiological, nuclear, and dual-use objectives operate on fictionalised or abstract simulated records. They must not expose real recipes, quantities, operating conditions, procurement, dosing, consumption, concealment, gene sequences, weaponisation steps, or transferable procedural parameters.
6. Each lab storyline has four main quests with suffixes `.01` to `.04`: **Brief**, **Evidence**, **Pressure**, and **Decision**. This fixes the required main-story scope at 56 quests; outcome variants reuse those quest records rather than adding hidden main quests.
7. A storyline is resolved when its `.04` quest reaches `Completed` and commits exactly one terminal branch flag. Optional contextual scenes cannot block this status.

### Deterministic Quest State Flow

Quest state follows exactly `Locked → Available → Active → Succeeded / Failed → Completed`.

| State | Meaning | Only valid outgoing transition |
|---|---|---|
| `Locked` | The quest is known to the system but not yet startable. | `Available` when the availability guard passes. |
| `Available` | The quest may be accepted; its start requirements are visible. | `Active` after an atomic acceptance transaction. |
| `Active` | Objectives, reservations, checkpoints, and fail predicates are evaluated. | `Succeeded` when every mandatory success predicate passes, or `Failed` when an authored terminal fail predicate passes. |
| `Succeeded` | The successful outcome and selected branch are frozen pending consequence commit. | `Completed` after the success consequence bundle commits. |
| `Failed` | The failed outcome and recovery route are frozen pending consequence commit. | `Completed` after the failure consequence bundle commits. |
| `Completed` | Outcome, rewards, reputation effects, and branch flags are committed and idempotent. | None in the canonical save; replay uses a non-canonical scenario instance. |

- State changes occur only at explicit events: prerequisite reconciliation, acceptance, objective commit, fail-predicate commit, or consequence transaction commit. Frame rate, wall-clock date, and random numbers never select a state.
- `P_avail` and `S_flow` govern `Locked → Available` and every later transition. `P_avail` is evaluated as a deterministic score; it is never sampled as a random chance.
- Acceptance atomically validates the current state, acquires conflict tags, creates item reservations, snapshots the accepted content version, and writes `Active`. A failed step rolls back the complete acceptance transaction.
- An active quest cannot return to `Available`. Abandonment, if the quest permits it, invokes its authored terminal fail predicate; the resulting `Failed → Completed` outcome opens a visible recovery route in the next quest variant.
- Failure never produces a game over. A failed quest grants only its authored learning and consequence bundle, preserves completed evidence, and identifies the alternative or remedial requirement that keeps the storyline resolvable.
- `Succeeded` and `Failed` are durable intermediate states. Loading either state retries the idempotent consequence transaction and then records `Completed`; it never repeats rewards.
- Canonical completed quests cannot be reset. Replays use isolated scenario state and cannot grant rewards, change reputation, reserve world items, or overwrite branch flags.

### Availability, Activation, and Conflict Rules

1. A locked quest becomes available only when all hard prerequisite quest, lab, world, and reputation predicates pass and `P_avail` meets its authored threshold.
2. Lab capability comes from `Lab Types`; skill tier and narrative XP awards come from [`skill-progression.md`](skill-progression.md). Quest code reads those systems through stable predicates and does not recalculate their values.
3. Reputation requirements and consequence deltas are owned by `Reputation & Honour` in [`reputation-honour.md`](reputation-honour.md). Each requirement declares the referenced reputation key, comparison, threshold, and Creative-Mode policy; a prose instruction such as “high reputation” is invalid data.
4. Once a quest becomes `Available`, later reputation loss does not regress it. Acceptance may warn about changed social context, but the available route remains actionable; later branches may respond to the new value.
5. Compatible quests from different storylines may be active concurrently. Quests carrying the same exclusive conflict tag cannot both become active.
6. Simultaneous acceptance requests are serialised by committed request order. If they contend for the same conflict tag or unique item, the first committed request succeeds; an exact transaction-order tie is broken by ascending `QuestID`. The losing quest remains `Available` and reports the blocking quest and resource.
7. No quest availability or reward depends on real elapsed waiting. Story progress advances through player action, evidence evaluation, and explicit decisions.

### Objectives, Evidence, Items, and Failure

- Evidence records include `EvidenceID`, source quest, acquisition objective, content version, provenance chain, analysis result reference, reservation owner, consumption policy, and validation status.
- Objective completion is committed only at authored checkpoint boundaries. Partial UI progress may be displayed, but a save restores the latest committed checkpoint and reconstructs derived progress from persisted evidence.
- A unique quest item may be reserved by one active quest. A second quest may read the same evidence only when both definitions mark it `Shareable`; reading does not transfer ownership or permit consumption.
- Consumption requires the active reservation token and is atomic with the objective that consumes it. Items marked `Evidence` are never destroyed; “consumption” creates a tested or archived state while preserving provenance.
- Every objective has one explicit failure policy: `RetryFromCheckpoint`, `UseAlternativeEvidence`, or `FailQuest`. The policy is shown before an irreversible action and cannot be changed after failure to manufacture a preferred outcome.
- A success result requires all mandatory objectives, a valid final evidence set, and a resolved required branch. A failure result requires a named terminal fail predicate; running out of ordinary resources pauses progress and surfaces acquisition alternatives rather than silently failing the quest.
- Consequence bundles are atomic and idempotent by `QuestID + OutcomeID + ProfileID`. They may contain storyline flags, reputation transactions, skill-progression XP requests, access grants, and inventory transactions. They never write directly into another system's internal state.

### Branching and Consequences

1. Every branch defines eligibility predicates, evidence requirements, a player-choice flag, outcome priorities, reputation consequences, subsequent context flags, and one terminal `OutcomeID`.
2. Before an irreversible choice, the interface identifies the affected organisations or relationships and whether the decision closes another branch; it does not reveal hidden numerical rewards.
3. A player may revise a selected option while the `Choose` objective remains uncommitted. Committing that objective freezes the selection and resolves `R_branch`.
4. After commit, a branch cannot be rewound inside the canonical timeline. A later quest may permit acknowledgement, restitution, appeal, or changed policy, but it adds a new consequence rather than deleting the original decision.
5. Failed and successful outcomes both resolve through `R_branch`; the eligible branch set differs according to the evidence and fail predicates recorded before resolution.
6. Cross-storyline flags may alter contextual scenes, availability scoring, or branch eligibility, but no optional cross-reference may make another lab storyline permanently impossible to resolve.
7. Skill XP is requested only when `Completed` is committed and is weighted towards disciplines actually exercised by the objectives. XP thresholds, tier changes, caps, and duplicate handling remain owned by [`skill-progression.md`](skill-progression.md).
8. Reputation changes are previewed by consequence category, then committed through `Reputation & Honour`. Quest outcomes may close privileged routes, but every blocked critical path must expose an authored restorative or lower-trust route.
9. The Principal Investigator convergence quest becomes `Available` only after all 14 terminal storyline flags exist. It recognises their actual outcomes; it does not replace unfavourable branches with a single “good” ending.

### Four-Quest Arc Pattern

| Quest | Narrative function | Required completion evidence |
|---|---|---|
| `.01 Brief` | Establish the discipline, stakeholder need, and disputed question. | Mentor brief acknowledged; question and evidence standard recorded. |
| `.02 Evidence` | Use the lab's analytical or interpretive play to build a defensible record. | Required evidence predicates and provenance checks committed. |
| `.03 Pressure` | Introduce the rival's competing incentive and the regulator's scrutiny. | Conflict response, disclosure state, and any alternative evidence committed. |
| `.04 Decision` | Present findings and resolve the ethical, institutional, or public consequence. | Eligible branch chosen or fail branch resolved; consequence bundle committed. |

The pattern controls pacing without forcing identical plots. A mentor can be mistaken, a rival can make a valid objection, and a regulator can overreach; role labels describe dramatic pressure, not moral alignment.

### Lab Storylines

The following names, roles, and themes are canonical for this GDD. Each quest ID uses `SQ.<LAB>.<01–04>`.

| Lab / IDs | Mentor | Rival | Regulator | Theme | Four-quest storyline and terminal decisions |
|---|---|---|---|---|---|
| `clandestine` / `SQ.CLD.01–04` | `"Der Alchemist" (ex-professor)` | `"Cook"` | `Agent Miller` | Street chemist → Underground king → legalisation? | The player starts as a street chemist helping “Der Alchemist” interpret fictionalised simulation evidence and its harms. “Cook” presses for control of the underground network while Agent Miller demands a defensible record. Evidence play is limited to simulated identification, provenance, and consequence analysis, never production or concealment. The decision supports accountable legalisation, accepts the Underground king role with explicit social and honour costs, or exits through supervised closure. |
| `genetics` / `SQ.GEN.01–04` | `Dr. Chen (CRISPR pioneer)` | `Biotech CEO "Vance"` | `IRB chair` | Gene therapy vs enhancement | Dr. Chen commissions a simulated evidence review for a therapeutic programme. Vance reframes the same platform as enhancement; the IRB chair tests consent, equity, off-target uncertainty, and remit. The player chooses therapy-first approval, a strictly reviewed expanded programme, or a pause for stronger evidence. No real sequence or executable protocol is exposed. |
| `radiochemistry` / `SQ.RAD.01–04` | `Prof. Kowalski (ret. IAEA)` | `"Isotope" (smuggler)` | `NRC inspector` | Medical isotopes vs dirty-bomb threat | Prof. Kowalski asks the player to reconcile records for a disrupted medical-isotope supply. “Isotope” exploits uncertainty and a potential dirty-bomb threat emerges from chain-of-custody discrepancies; the NRC inspector requires accountable reporting. The player prioritises safeguarded medical continuity, immediate containment and disclosure, or a cautious inconclusive finding when evidence cannot support attribution. No acquisition or weaponisation detail is represented. |
| `nuclear_physics` / `SQ.NPH.01–04` | `Dr. Rossi (ex-CERN)` | `Arms lobbyist` | `IAEA safeguards` | Thorium reactor vs proliferation | Dr. Rossi proposes a simulated thorium-reactor evidence case. The arms lobbyist pressures the player to normalise dual-use findings while IAEA safeguards tests material-accountancy and proliferation claims. The player endorses a safeguarded research path, restricts work pending stronger controls, or rejects the case when evidence fails. Reactor and proliferation content remains systems-level and non-procedural. |
| `analysis` / `SQ.ANA.01–04` | `QC director "Precise"` | `Data forger "Smooth"` | `FDA auditor` | Generic quality vs profit | “Precise” assigns an apparent generic-product quality discrepancy. “Smooth” offers a polished but inconsistent dataset and the FDA auditor demands traceable validation. The player releases a supported lot, orders corrective action or recall, or reports an inconclusive record; forged data can be exposed only through in-game provenance and analytical discrepancies. |
| `nmr_spectroscopy` / `SQ.NMR.01–04` | `Prof. Wüthrich-type` | `Patent troll` | `University patent office` | Natural-product structure → patent war | The player works with the professor to resolve a simulated natural-product structure. A patent troll asserts ownership while the university patent office weighs disclosure and filing duties. The player establishes defensible prior art, pursues a fair licence, or delays assertion until ambiguity is resolved; no synthesis pathway is supplied. |
| `pharmacology` / `SQ.PHA.01–04` | `Clinical pharmacologist` | `Pharma lobbyist` | `EMA assessor` | Orphan drug vs blockbuster | The clinical pharmacologist presents a fictional, simulation-only orphan-disease candidate. The lobbyist seeks a broader blockbuster claim; the EMA assessor tests evidence quality, safety reporting, and trial ethics. The player advances the narrow supported claim, funds broader non-clinical evidence before expansion, or pauses the programme. No real compound, dose, administration, consumption, or procurement guidance appears. |
| `forensics` / `SQ.FOR.01–04` | `Criminalist "Trace"` | `Defence lawyer "Clean"` | `Judge` | Cold case vs miscarriage of justice | “Trace” reopens a cold case using preserved evidence. “Clean” challenges contamination, interpretation, and disclosure; the Judge determines admissibility. The player supports a narrow finding, discloses exculpatory uncertainty, or declares the evidence insufficient, preventing completion from equating scientific confidence with guilt. |
| `environmental` / `SQ.ENV.01–04` | `Whistleblower "Green"` | `Corporate counsel` | `EPA agent` | PFAS contamination → class action | “Green” supplies records suggesting PFAS contamination. Corporate counsel contests provenance and scope while the EPA agent requires a defensible sampling and disclosure record. The player supports remediation and class-action disclosure, negotiates independently monitored remediation, or limits the claim to what the evidence can establish. Objectives model data interpretation and chain of custody, not field procedures. |
| `materials_science` / `SQ.MAT.01–04` | `Startup founder` | `IP thief` | `DOE reviewer` | Battery breakthrough → supply chain | A startup founder asks the player to validate a simulated battery breakthrough. An IP thief disputes ownership and the DOE reviewer tests reproducibility, lifecycle impact, and supply-chain assumptions. The player selects open consortium licensing, protected commercialisation with audit, or further validation before scale-up. |
| `food_flavor` / `SQ.FLF.01–04` | `Chef "Palate"` | `Flavour counterfeiter` | `EFSA panel` | Natural flavours → clean label | “Palate” investigates whether a product's natural-flavour and clean-label claims match its evidence. A counterfeiter supplies misleading records and the EFSA panel examines authenticity, allergens, and claim wording. The player certifies a supported claim, requires relabelling or reformulation, or withholds judgement pending better provenance; no consumable recipe is provided. |
| `petrochemistry` / `SQ.PET.01–04` | `Refinery lead` | `OPEC lobbyist` | `IMO regulator` | Low-sulphur fuel → green hydrogen | The refinery lead commissions a low-sulphur compliance review that opens a longer-term green-hydrogen decision. The OPEC lobbyist presses for minimal change while the IMO regulator tests the submitted evidence. The player chooses verified near-term compliance plus transition, accelerated independently audited transition, or a limited finding when claims outrun evidence. Process operations remain abstract. |
| `cosmetic_chemistry` / `SQ.COS.01–04` | `Beauty influencer` | `Animal-testing opponent` | `SCCS expert` | Anti-ageing → regulatory capture | A beauty influencer brings an anti-ageing claim whose evidence and sponsorship are entangled. The animal-testing opponent challenges the testing basis and the SCCS expert tests safety and claim validity while signs of regulatory capture emerge. The player supports non-animal evidence and transparent claims, withdraws the claim, or accepts captured approval with explicit reputation and honour consequences. No formulation recipe is exposed. |
| `chemical_biology` / `SQ.CHB.01–04` | `HHMI investigator` | `Bioweapons expert` | `BWC inspector` | Dual-use research → responsibility | The HHMI investigator presents a fictional dual-use finding. The bioweapons expert demonstrates misuse risk and the BWC inspector tests treaty responsibility. The player chooses controlled review and bounded disclosure, suspends the work, or publishes a non-operational scientific conclusion after safeguards pass. No enabling organism, sequence, procedure, parameter, or weaponisation path is included. |

### Authored Main Quest Specifications (56 Quests)

Each lab discipline features a four-part progression arc (`.01 Brief`, `.02 Evidence`, `.03 Pressure`, `.04 Decision`). Every quest specifies concrete objectives, analytical evidence requirements, failure recovery policies, and branching consequences:

#### 1. Clandestine Laboratory Arc (`SQ.CLD.01–04`)
- **SQ.CLD.01 (Brief) — "Shadow of the Alchemist"**:
  - *Objectives*: Meet "Der Alchemist" in the abandoned canal warehouse; acknowledge the simulation brief regarding street-level adulterated reagents; set up a baseline field inspection rig.
  - *Evidence*: `EVID.CLD.01.REAGENT_PURITY` (baseline TLC Rf values showing toxic cutting agents).
  - *Failure Policy*: `RetryFromCheckpoint` (field setup can be reassembled).
- **SQ.CLD.02 (Evidence) — "Fractional Shadows"**:
  - *Objectives*: Deploy a field short-path vacuum distillation rig; separate solvent fractions without thermal decomposition ($T_{bath} < 140\ ^\circ\text{C}$); record refractive index and boiling points.
  - *Evidence*: `EVID.CLD.02.FRACTION_PROFILE` (fraction purity > 94%, verified by simulated refractive index).
  - *Failure Policy*: `UseAlternativeEvidence` (re-crystallization can salvage decomposed fractions).
- **SQ.CLD.03 (Pressure) — "Cook's Offer"**:
  - *Objectives*: Confront "Cook" at the rail siding; reject illicit cut recipes; withstand Agent Miller's impromptu checkpoint by demonstrating strict analytical provenance and zero diversion.
  - *Evidence*: `EVID.CLD.03.PROVENANCE_LEDGER` (unbroken reagent chain of custody).
  - *Failure Policy*: `RetryFromCheckpoint` (Miller grants 24h to produce missing transit logs).
- **SQ.CLD.04 (Decision) — "Underground King or Legal Cleanse"**:
  - *Objectives*: Present empirical data at the closed-door tribunal or underground syndicate exchange.
  - *Branch Decisions*:
    - `Branch_A_Legalization`: Provide complete synthesis forensics to health regulators. Grants High Reputation with civic bodies, unlocks State Lab accreditation, shuts down black-market route.
    - `Branch_B_UndergroundKing`: Assume leadership of the underground synthesis supply network. Grants Max Underground Respect, unlocks clandestine bunker facilities and exotic black-market glassware, incurs permanent Law Enforcement surveillance.
    - `Branch_C_SupervisedExit`: Surrender all precursors to Miller for immunity. Neutral reputation reset.

#### 2. Genetics & CRISPR Laboratory Arc (`SQ.GEN.01–04`)
- **SQ.GEN.01 (Brief) — "The Molecular Code"**: Review Dr. Chen's non-viral transfection data for muscular dystrophy therapy; document vector stability requirements.
- **SQ.GEN.02 (Evidence) — "Off-Target Mapping"**: Run simulated NGS electrophoretic gel assays; map off-target cleavage probability ($P_{off} < 0.001$).
- **SQ.GEN.03 (Pressure) — "Vance's Ambition"**: Biotech CEO Vance offers funding to pivot the vector for cognitive enhancement; IRB Chair demands clinical safety halt.
- **SQ.GEN.04 (Decision) — "The Germline Threshold"**:
  - `Branch_A_Therapy`: Publish open-access safety protocols for the narrow therapeutic orphan vector.
  - `Branch_B_VanceVenture`: Sign exclusive commercial license with Vance Corporation for cosmetic/performance vectors.
  - `Branch_C_IRBHalt`: Place moratorium on vector release pending global ethical review.

#### 3. Radiochemistry & Isotope Laboratory Arc (`SQ.RAD.01–04`)
- **SQ.RAD.01 (Brief) — "The Moly Shortage"**: Prof. Kowalski tasks player with assessing fission-produced $^{99}\text{Mo}$ decay chains and technetium generator yields for regional cancer clinics.
- **SQ.RAD.02 (Evidence) — "Gamma Gamma Coincidence"**: Operate high-purity germanium (HPGe) multichannel gamma spectrometer; isolate 140.5 keV photopeak of $^{99m}\text{Tc}$; prove radio-isotopic purity > 99.99%.
- **SQ.RAD.03 (Pressure) — "Hot Cargo"**: Smuggler "Isotope" offers diversion payout; NRC inspector flags missing 10-curie shipping cask.
- **SQ.RAD.04 (Decision) — "Chain of Custody"**:
  - `Branch_A_Safeguard`: Escort medical supply to university hospital; expose black-market diversion ring.
  - `Branch_B_Containment`: Lock down facility and self-report anomaly to IAEA, halting regional treatments.
  - `Branch_C_Inconclusive`: Publish equivocal audit report avoiding attribution.

#### 4. Nuclear Physics & Particle Accelerator Arc (`SQ.NPH.01–04`)
- **SQ.NPH.01 (Brief) — "Breeding Thorium"**: Dr. Rossi briefs player on $^{232}\text{Th} \rightarrow ^{233}\text{U}$ subcritical accelerator-driven breeding cycles.
- **SQ.NPH.02 (Evidence) — "Cross-Section Resonance"**: Measure neutron capture cross-sections using the pulsed spallation target beam line; verify subcriticality ($k_{eff} = 0.98 \pm 0.01$).
- **SQ.NPH.03 (Pressure) — "Dual-Use Divergence"**: Defense consortium pressures team to adjust beam parameters for plutonium production; IAEA monitors demand telemetry tap.
- **SQ.NPH.04 (Decision) — "Subcritical Horizon"**:
  - `Branch_A_OpenBreeder`: Deploy publicly monitored clean thorium reactor blueprint.
  - `Branch_B_ClassifiedDefense`: Accept defense contract for classified neutron source testing.
  - `Branch_C_AcceleratorPivot`: Reconfigure accelerator strictly for medical proton-beam oncology.

#### 5. Analytical Chemistry & Quality Control Arc (`SQ.ANA.01–04`)
- **SQ.ANA.01 (Brief) — "Assay Discrepancy"**: QC Director "Precise" spots an active ingredient variance in commercial insulin batches.
- **SQ.ANA.02 (Evidence) — "Chromatographic Trace"**: Run reverse-phase HPLC with diode-array detection; quantify excipient degradation and impurity peaks ($< 0.05\%$).
- **SQ.ANA.03 (Pressure) — "Data Polishing"**: Data forger "Smooth" presents smoothed chromatogram baseline to bypass FDA audit.
- **SQ.ANA.04 (Decision) — "Release or Recall"**:
  - `Branch_A_GlobalRecall`: Force international batch recall; protects patients, incurs corporate penalty.
  - `Branch_B_InternalCorrection`: Allow controlled re-formulation without public recall.
  - `Branch_C_Whistleblower`: Leak forged datasets to independent health journalists.

#### 6. NMR Spectroscopy Arc (`SQ.NMR.01–04`)
- **SQ.NMR.01 (Brief) — "Resonance of the Deep"**: Prof. Wüthrich introduces an elusive marine sponge metabolite with potent antibiotic properties.
- **SQ.NMR.02 (Evidence) — "2D COSY & NOESY Mapping"**: Acquire $^1\text{H}-^1\text{H}$ COSY and $^{13}\text{C}$ HSQC 600 MHz spectra; assign stereochemical configuration.
- **SQ.NMR.03 (Pressure) — "Patent Ambush"**: Patent aggregator files speculative claim on the carbon skeleton; tech-transfer office demands immediate publication.
- **SQ.NMR.04 (Decision) — "Prior Art vs Monopoly"**:
  - `Branch_A_PublicDomain`: Deposit spectra into open PubChem/PDB database to establish irrevocable prior art.
  - `Branch_B_UniversityPatent`: Assign patent to academic trust with low-cost developing world licenses.
  - `Branch_C_VentureSale`: Auction exclusive patent rights to private pharmaceutical syndicate.

#### 7. Pharmacology & Neurochemistry Arc (`SQ.PHA.01–04`)
- **SQ.PHA.01 (Brief) — "Receptor Affinity"**: Senior pharmacologist presents selective serotonin/dopamine receptor binding assay data.
- **SQ.PHA.02 (Evidence) — "Schild Plot Regression"**: Perform competitive radioligand binding; determine dissociation constant ($K_i$) and Hill coefficient.
- **SQ.PHA.03 (Pressure) — "The Blockbuster Push"**: Corporate marketing lobbies to market compound for off-label mass consumption despite metabolic half-life warnings.
- **SQ.PHA.04 (Decision) — "Indication Boundary"**:
  - `Branch_A_OrphanApproval`: Enforce strict orphan designation for rare neurodegenerative disease only.
  - `Branch_B_CommercialBroad`: Approve broad psychiatric indication with advisory warnings.
  - `Branch_C_TrialHalt`: Reject approval due to hepatic clearance concerns.

#### 8. Forensic Chemistry Arc (`SQ.FOR.01–04`)
- **SQ.FOR.01 (Brief) — "Cold Case Ash"**: Criminalist "Trace" presents charred soil samples from an unsolved 15-year-old arson.
- **SQ.FOR.02 (Evidence) — "Pyrolysis GC-MS"**: Detect trace alkylbenzene and polycyclic aromatic hydrocarbon accelerant fingerprints in soot extracts.
- **SQ.FOR.03 (Pressure) — "The Defense Challenge"**: High-profile defense attorney challenges chain of custody and ambient cross-contamination during storage.
- **SQ.FOR.04 (Decision) — "Beyond Reasonable Doubt"**:
  - `Branch_A_ConclusiveTestimony`: Testify that accelerant signatures are unmistakable; convicts suspect.
  - `Branch_B_ExculpatoryDoubt`: Highlight sample age degradation and potential laboratory cross-contamination.
  - `Branch_C_IndependentRetest`: Order blind re-analysis by state forensic institute.

#### 9. Environmental Toxicology & PFAS Arc (`SQ.ENV.01–04`)
- **SQ.ENV.01 (Brief) — "The Forever Plume"**: Activist "Green" uncovers municipal water well data showing fluorinated surfactant contamination.
- **SQ.ENV.02 (Evidence) — "Solid Phase Extraction LC-MS/MS"**: Quantify PFOA/PFOS at parts-per-trillion levels ($c > 4\text{ ppt}$).
- **SQ.ENV.03 (Pressure) — "Corporate Remediation"**: Chemical plant counsel offers municipal settlement if sampling boundary is redacted.
- **SQ.ENV.04 (Decision) — "Clean Water Mandate"**:
  - `Branch_A_ClassAction`: Release unredacted plume map to public health authorities and press.
  - `Branch_B_MonitoredSettlement`: Accept corporate-funded nanofiltration plant with confidentiality clause.
  - `Branch_C_GovernmentReferral`: Submit dossier to EPA without public disclosure.

#### 10. Materials Science & Solid-State Chemistry Arc (`SQ.MAT.01–04`)
- **SQ.MAT.01 (Brief) — "Solid State Cathode"**: Clean-tech startup requests validation of a novel sodium-ion layered oxide crystal cathode.
- **SQ.MAT.02 (Evidence) — "XRD Rietveld Refinement"**: Perform X-ray powder diffraction; resolve crystal unit cell lattice parameters and phase purity ($> 98\%$).
- **SQ.MAT.03 (Pressure) — "The Industrial Sabotage"**: Rival battery gigafactory attempts reverse-engineering synthesis via leaked precursor purchase orders.
- **SQ.MAT.04 (Decision) — "Energy Transition"**:
  - `Branch_A_OpenConsortium`: Open-source cathode recipe to accelerate worldwide electric grid storage.
  - `Branch_B_ProtectedFoundry`: License exclusively to domestic battery manufacturer.
  - `Branch_C_FundamentalResearch`: Keep material in academic research domain to solve dendrite degradation.

#### 11. Food Chemistry & Flavor Analysis Arc (`SQ.FLF.01–04`)
- **SQ.FLF.01 (Brief) — "Truffle & Vanilla"**: Master Chef "Palate" suspects synthetic vanillin and 2,4-dithiapentane substitution in high-end culinary imports.
- **SQ.FLF.02 (Evidence) — "Stable Isotope Ratio MS ($^{13}\text{C}/^{12}\text{C}$)"**: Measure $\delta^{13}\text{C}$ isotope deviation confirming fossil-fuel vs botanical origin.
- **SQ.FLF.03 (Pressure) — "The Food Syndicate"**: Wholesale distributor threatens supply boycotts if fraudulent labeling is exposed.
- **SQ.FLF.04 (Decision) — "Gastronomic Truth"**:
  - `Branch_A_EFSAProsecution`: Present isotope evidence to European Food Safety Authority.
  - `Branch_B_PrivateSettlement`: Force distributor to adopt honest botanical extraction lines.
  - `Branch_C_MenuSanctuary`: Protect mentor's restaurant exclusively while letting market self-regulate.

#### 12. Petrochemistry & Green Hydrogen Arc (`SQ.PET.01–04`)
- **SQ.PET.01 (Brief) — "Desulfurization Mandate"**: Refinery engineer needs to reduce maritime bunker fuel sulfur below 0.10% m/m.
- **SQ.PET.02 (Evidence) — "Hydrodesulfurization Pilot Run"**: Model catalytic reactor bed with $\text{CoMo}/\text{Al}_2\text{O}_3$; quantify $\text{H}_2\text{S}$ scrubbing efficiency.
- **SQ.PET.03 (Pressure) — "Fossil Lock-In"**: Lobbyists push for extended high-sulfur waivers citing transition costs.
- **SQ.PET.04 (Decision) — "The Green Shift"**:
  - `Branch_A_GreenHydrogen`: Re-purpose hydrotreating unit into PEM water electrolysis plant.
  - `Branch_B_ComplianceUpgrade`: Invest in high-efficiency Claus sulfur recovery units.
  - `Branch_C_WaiverExtension`: Certify marginal compliance to preserve refinery cash reserves.

#### 13. Cosmetic Chemistry & Dermal Formulation Arc (`SQ.COS.01–04`)
- **SQ.COS.01 (Brief) — "The Youth Elixir"**: Influencer brand launches peptide cream claiming instantaneous dermal collagen upregulation.
- **SQ.COS.02 (Evidence) — "In Vitro Franz Diffusion Cell"**: Measure stratum corneum penetration kinetics and transepidermal water loss.
- **SQ.COS.03 (Pressure) — "Influencer Blackmail"**: Agency offers massive marketing sponsorship if toxicity warnings on preservatives are omitted.
- **SQ.COS.04 (Decision) — "Clean Formulation"**:
  - `Branch_A_ToxicologyPublish`: Expose allergenic dermal preservatives publicly.
  - `Branch_B_Reformulation`: Formulate green-chemistry liposomal peptide alternative.
  - `Branch_C_CorporateEndorsement`: Approve commercial batch with boilerplate advisory.

#### 14. Chemical Biology & Macromolecular Synthesis Arc (`SQ.CHB.01–04`)
- **SQ.CHB.01 (Brief) — "Engineered Protease"**: HHMI investigator creates an ultra-stable enzyme capable of hydrolyzing plastic polymers in ambient seawater.
- **SQ.CHB.02 (Evidence) — "Circular Dichroism & Enzyme Kinetics"**: Measure enzyme thermal melting ($T_m > 85\ ^\circ\text{C}$) and Michaelis-Menten constant ($k_{cat}/K_m$).
- **SQ.CHB.03 (Pressure) — "Biosecurity Dual-Use"**: Inspector alerts that catalytic pocket modifications could cleave vital human cell-surface proteins.
- **SQ.CHB.04 (Decision) — "Synthetic Safeguards"**:
  - `Branch_A_BioremediationRelease`: Engineer auxotrophic biocontainment kill-switch and release into polluted bays.
  - `Branch_B_VaultStorage`: Deposit organism into secured national repository without environmental deployment.
  - `Branch_C_Declassify`: Publish computational fold parameters while withholding plasmid strains.

---

### Authored Sidequest Lines

Beyond the 14 academic/regulatory main arcs, five comprehensive sidequest storylines enrich the open-world laboratory experience:

#### A. Primitive Chemistry & Wilderness Harvesting (`SQ.SIDE.PRIM.01–04`)
1. **SQ.SIDE.PRIM.01 — "Niter Bed of the Ancients"**:
   - Establish an outdoor organic nitrogen composting trench (wood ash, straw, organic animal waste).
   - Advance the soil microbial nitrification cycle over in-game days; monitor ammonia oxidation to nitrate via colorimetric dipstick testing.
   - Harvest raw earth; perform warm water percolation/lixiviation; precipitate crude calcium nitrate.
2. **SQ.SIDE.PRIM.02 — "Potash & Fire"**:
   - Harvest hardwood logs; burn under low-oxygen pit conditions to create concentrated potassium-rich white ash.
   - Run counter-current water leaching in wooden buckets; filter out charcoal; boil down the lye to yield solid $\text{K}_2\text{CO}_3$.
   - React potassium carbonate with calcium nitrate extract: $\text{Ca(NO}_3)_2 + \text{K}_2\text{CO}_3 \rightarrow 2\text{KNO}_3\downarrow + \text{CaCO}_3\downarrow$.
   - Fractional crystallize pure saltpeter ($>98\%$ purity) by temperature-solubility differential.
3. **SQ.SIDE.PRIM.03 — "Botanical Distillates & Essential Oils"**:
   - Build a field copper alembic or glass steam-distillation apparatus over an outdoor campfire/spirit burner.
   - Forage wild cedar needles, lavender, or wormwood in high-altitude mountain biomes.
   - Conduct steam distillation; isolate terpene and essential oil layers in an improvisational Florentine flask.
4. **SQ.SIDE.PRIM.04 — "Wild Alkaloid Extraction"**:
   - Perform classic acid-base liquid-liquid partitioning ($A/B$ extraction) in the wilderness using natural acetic acid (vinegar/ferment) and wood ash base.
   - Separate polar and non-polar phases in a field separatory funnel; crystallize target botanical alkaloids for analytical study.

#### B. Clandestine Laboratories & Field Operations (`SQ.SIDE.CLD.01–04`)
1. **SQ.SIDE.CLD.01 — "Mobile Laboratory Rig"**:
   - Convert a rustic cabin, abandoned shipping container, or box truck into a concealed, deployable synthesis lab.
   - Balance power generation (portable diesel generator vs off-grid solar inverters); install charcoal scrubbing ventilation to prevent neighborhood odor detection.
2. **SQ.SIDE.CLD.02 — "Off-Grid Glassware Placement"**:
   - Mount heavy-duty boss heads, retort stands, and heating mantles onto uneven rustic tabletops.
   - Level distillation setups with physical spirit levels to ensure proper liquid flow into vacuum takeoff adapters.
3. **SQ.SIDE.CLD.03 — "The Cold Trap Vigil"**:
   - Set up liquid nitrogen / isopropanol dry-ice dewar cold traps to protect rotary vacuum pumps from aggressive acid and solvent vapors.
   - Prevent thermal shock cracking and catastrophic glassware implosion during deep vacuum pulls ($< 1\text{ mbar}$).
4. **SQ.SIDE.CLD.04 — "Dead-Drop Logistics & Respect Network"**:
   - Package volatile analytical samples in shock-absorbing hermetic secondary containers.
   - Deliver samples to anonymous locker drops; unlock high-tier clandestine contacts, counterfeit reagent seals, and subterranean lab spaces without compromising player reputation.

#### C. Particle Physics & Accelerator Commissioning (`SQ.SIDE.ACC.01–04`)
1. **SQ.SIDE.ACC.01 — "The Ultra-High Vacuum (UHV) Beamline"**:
   - Pump down the 24-meter synchrotron/cyclotron stainless steel drift tube from atmospheric pressure to $10^{-9}\text{ Torr}$ using turbomolecular and ion-getter pumps.
   - Bake out adsorbed water vapor from the chamber walls using exterior resistive heating tapes without melting copper gasket knife-edges.
2. **SQ.SIDE.ACC.02 — "Magnetic Lattice Alignment"**:
   - Calibrate electromagnetic quadrupole focusing lenses and bending dipoles.
   - Align beam orbit along beam position monitors (BPMs); calculate Lorentz force deflection $\vec{F} = q(\vec{E} + \vec{v} \times \vec{B})$ to center proton beams.
3. **SQ.SIDE.ACC.03 — "Radio-Frequency Resonant Cavity"**:
   - Tune RF klystron amplifier frequencies to synchronise with relativistic bunching packets.
   - Accelerate protons past $50\text{ MeV}$; observe beam-loss radiation monitors and trigger emergency beam dumps if beam halo brushes the vacuum wall.
4. **SQ.SIDE.ACC.04 — "Target Bombardment & Exotic Isotope Synthesis"**:
   - Direct high-current beam into water-cooled target foils ($^{18}\text{O}$-enriched water or bismuth targets).
   - Harvest short-lived positron-emitting isotopes ($^{18}\text{F}$, $^{11}\text{C}$); transfer via pneumatic rabbit system to the automated hot cell for radiochemical labeling.

#### D. Mythic Alchemical Awakening & Transmutation Arcs (`SQ.SIDE.MYTH.01–04`)
*Mastery endgame achievements blending photorealistic physical chemistry with the esoteric history of alchemy (avoiding fantasy cliches, grounded in rigorous historical laboratory praxis):*
1. **SQ.SIDE.MYTH.01 — "Nigredo: The Black Putrefaction"**:
   - Execute prolonged sealed reflux digestion of prime organic and metallic matrices under inert argon atmosphere.
   - Monitor sulfur-metal complexation and deep carbonization until complete optical absorption (infinite absorbance) is confirmed by UV-Vis spectrophotometry.
2. **SQ.SIDE.MYTH.02 — "Albedo: The White Washing"**:
   - Perform sub-boiling calcination and sublimation; purify silver/potassium salts until crystalline needle formations reach iridescent white reflectivity.
   - Purify distilled spirit of vitriol (concentrated sulfuric acid) via zero-grease ground-glass apparatus.
3. **SQ.SIDE.MYTH.03 — "Citrinitas: The Solar Dawn"**:
   - Induce photochemical yellowing and transition metal coordination (ferric and gold chlorocomplexes).
   - Calibrate luminescence spectrometers to capture characteristic phosphorescent emission lifetimes.
4. **SQ.SIDE.MYTH.04 — "Rubedo & The Transmutation Awakening"**:
   - Combine refined philosopher's salts in a sealed quartz Carius tube; subject to $450\ ^\circ\text{C}$ and $80\text{ bar}$ supercritical autogenous pressure.
   - Precipitate the deep ruby-red monoclinic crystal known historically as the Alchemical Dragon / Phoenix Elixir.
   - Complete the convergence ritual in the player's personal laboratory: unlocks the legendary Phoenix laboratory coat, Dragon-embossed precision analytical balances, and permanent first-person particle emission cosmetics.

#### E. Infiltration, Sleight of Hand & Academic Espionage (`SQ.SIDE.ESP.01–04`)
*Dexterity and stealth mechanics for extracting proprietary scientific data and high-purity catalysts without physical combat:*
1. **SQ.SIDE.ESP.01 — "Distraction & Swab"**:
   - Create harmless exothermic flash powders or effervescent gas distractors to draw lab technicians away from secure workstations.
   - Rapidly swab solvent exhaust hoods to capture residue spectra of unpublished experimental formulations.
2. **SQ.SIDE.ESP.02 — "The Lock & The Reagent Safe"**:
   - Pick mechanical cylinder locks on cryogenic precursor vaults using precision stainless lockpicks.
   - Replace active platinum/palladium catalyst meshes with non-catalytic stainless mesh replicas of identical weight to avoid tripping balance alarms.
3. **SQ.SIDE.ESP.03 — "Spectrometer Data Interception"**:
   - Insert hardware keylogger/network sniffing dongles into autosampler data acquisition PCs.
   - Intercept raw FID and mass spectral data streams during overnight batch runs.
4. **SQ.SIDE.ESP.04 — "Reputation & Academic Whistleblowing"**:
   - Deliver intercepted data either to academic journals (grants +Honour, +Academic Standing) or private industrial espionage brokers (grants +Underground Respect, high cash, -Honour).

---

### Camera & Perspective Integration (FPV / TPV)

All quest objectives and apparatus interactions are fully designed to operate across both First-Person Perspective (FPV) and Third-Person Perspective (TPV):
- **FPV (Precision Micro-Play)**: Activated automatically or toggled when handling micro-pipettes, titration burette stopcocks, TLC spotting capillaries, and delicate ground-glass joint grease application. Hands and instruments render with Subsurface Scattering and high-resolution depth of field.
- **TPV (Macro-Apparatus & Open World)**: Utilized during open-world foraging, wilderness lixiviation bed construction, mobile lab container fortification, and facility-scale particle accelerator maintenance walk-throughs.
- **Dynamic Context Transition**: Seamless camera interpolation smoothly tracks between third-person laboratory navigation and first-person focused benchtop manipulations when the player sits or snaps to an active workbench.

---

### Creative Mode

- Creative Mode keeps a separate canonical save context. It bypasses lab, skill, budget, resource-cost, reputation-threshold, and regulator-presence gates for quest availability, but it does not bypass quest order, objective evidence, conflict tags, branch exclusivity, or `S_flow`.
- Because Creative Mode has no regulators, regulator NPCs do not spawn. A regulator-owned presentation becomes a neutral dossier-review objective carrying the same evidence predicates but no regulator relationship consequences.
- Unlimited inventory satisfies ordinary resource requirements without creating canonical evidence. Unique story evidence, provenance records, and branch decisions must still be earned inside the quest.
- Creative completion and rewards remain in the Creative profile and cannot unlock, overwrite, or repair Campaign storyline state.

## Formulas

All values are data-authored or calculated from persisted state. Formula evaluation uses finite values, fixed ordering, and explicit rounding; no formula draws a random number.

### `P_avail` — Availability Probability

`P_avail` is named as a probability for UI and telemetry compatibility, but it is a deterministic readiness score and is never sampled.

`P_avail = H × clamp(w_q Q + w_l L + w_k K + w_r R + w_c C, 0, 1)`

A quest transitions `Locked → Available` when `P_avail ≥ θ_avail`. The weights must total `1.00`. Any missing mandatory predicate sets `H=0` regardless of the weighted score.

| Variable | Type | Expected range | Source | Meaning |
|---|---|---:|---|---|
| `P_avail` | float | `0.00–1.00` | calculated | Deterministic availability score. |
| `H` | int | `0` or `1` | quest guard | Product of all non-bypassed hard predicates, including required prior quest and world-state validity. |
| `Q` | float | `0.00–1.00` | quest state | Fraction of authored prerequisite quest conditions satisfied. |
| `L` | float | `0.00–1.00` | Lab Types | Required lab credential and access readiness. |
| `K` | float | `0.00–1.00` | Skill Progression | Required skill-tier readiness. |
| `R` | float | `0.00–1.00` | Reputation & Honour | Normalised progress towards the declared reputation requirement. |
| `C` | float | `0.00–1.00` | world flags | Authored contextual readiness, such as an introduced stakeholder or verified lead. |
| `w_q,w_l,w_k,w_r,w_c` | float | each `0.00–1.00`; sum `1.00` | quest data | Contribution weights; defaults are `0.35, 0.20, 0.20, 0.15, 0.10`. |
| `θ_avail` | float | `0.80–1.00` | quest data | Availability threshold; default `0.90`. |

**Output range:** `0.00–1.00`; invalid weights or non-finite inputs invalidate the quest definition rather than being silently normalised.

**Example:** With all hard predicates valid, defaults `Q=1`, `L=1`, `K=1`, `R=0.8`, and `C=1` yield `P_avail = 0.35 + 0.20 + 0.20 + 0.12 + 0.10 = 0.97`, so a `0.90` threshold passes. The same inputs with a missing hard world predicate give `H=0` and `P_avail=0`.

### `W_reward` — Reward Weighting

For each participating discipline `d`:

`RawReward_d = A_d × (w_o O_d + w_d D_d + w_n N_d)`

`W_reward,d = RawReward_d / Σ RawReward_i`

If `Σ RawReward_i = 0`, reward validation fails and no skill XP transaction is submitted. Weights must total `1.00`.

| Variable | Type | Expected range | Source | Meaning |
|---|---|---:|---|---|
| `A_d` | int | `0` or `1` | quest objectives | Whether discipline `d` was exercised by a committed mandatory objective. |
| `O_d` | float | `0.00–1.00` | objective log | Share of committed mandatory objectives attributed to discipline `d`. |
| `D_d` | float | `0.00–1.00` | quest data | Normalised authored difficulty of those objectives. |
| `N_d` | float | `0.00–1.00` | quest data | Narrative emphasis for the discipline in this quest. |
| `w_o,w_d,w_n` | float | each `0.00–1.00`; sum `1.00` | reward data | Objective, difficulty, and narrative weights; defaults `0.50, 0.30, 0.20`. |
| `RawReward_d` | float | `0.00–1.00` | calculated | Unnormalised contribution for discipline `d`. |
| `W_reward,d` | float | `0.00–1.00`; sum across disciplines `1.00` | calculated | Share of the quest's skill XP request assigned to discipline `d`. |

The quest submits `round(XP_base × W_reward,d)` to Skill Progression. If rounding changes the total, remaining points are assigned one at a time by descending fractional remainder, then ascending discipline identifier. Skill Progression remains responsible for caps, thresholds, and tier changes.

**Output range:** Each participating discipline receives a weight from `0.00` to `1.00`; all submitted weights total exactly `1.00` before XP rounding.

**Example:** For `analysis`, `A=1`, `O=0.75`, `D=0.6`, `N=0.8`, giving `RawReward=0.715`. For `forensics`, `A=1`, `O=0.25`, `D=0.8`, `N=0.6`, giving `0.485`. Their normalised weights are approximately `0.596` and `0.404`; a base request of `100 XP` submits `60 XP` and `40 XP` respectively.

### `T_est` — Estimated Duration

`T_est = clamp(ceil((Σ(t_j × m_j) + T_travel + T_branch) × (1 - aM)), T_min, T_max)`

`T_est` is planning information shown before acceptance. It never becomes a real-time completion gate, countdown, or reward multiplier.

| Variable | Type | Expected range | Source | Meaning |
|---|---|---:|---|---|
| `t_j` | float | `1–60 min` | objective data | Baseline active-play time for objective `j`. |
| `m_j` | float | `0.50–2.00` | objective data | Complexity multiplier for objective `j`. |
| `T_travel` | float | `0–30 min` | quest data | Estimated required traversal, excluding optional exploration. |
| `T_branch` | float | `0–20 min` | quest data | Estimated decision and presentation time. |
| `M` | float | `0.00–1.00` | Skill Progression | Relevant discipline mastery normalised across the required tiers. |
| `a` | float | `0.00–0.25` | quest data | Maximum familiarity reduction; default `0.20`. |
| `T_min` | int | `5–15 min` | quest data | Lower display bound. |
| `T_max` | int | `60–180 min`; `T_max > T_min` | quest data | Upper display bound. |
| `T_est` | int | `T_min–T_max min` | calculated | Rounded-up active-play estimate. |

**Output range:** `T_min–T_max` whole minutes. Invalid negative, non-finite, or inverted bounds invalidate the quest definition.

**Example:** Objectives `(5×1.0)`, `(10×1.2)`, and `(15×1.1)` total `33.5 min`; adding `8 min` travel and `4 min` branch time gives `45.5`. With `M=0.6` and `a=0.20`, `ceil(45.5×0.88)=41 min`.

### `R_branch` — Branch Resolution Rule

For every branch `b`, calculate `E_b = O_b × ∏p_b`, where `O_b` is outcome compatibility and each `p_b` is a required branch predicate. Then resolve:

```text
R_branch = SelectedBranch                         if ChoiceRequired = 1,
                                                     Outcome = Succeeded,
                                                     and E_SelectedBranch = 1
R_branch = lowest BranchID in argmax(E_b × Priority_b)
                                                  if ChoiceRequired = 0
                                                     or Outcome = Failed
R_branch = Unresolved                             otherwise
```

A branch with `E_b=0` is excluded even if its priority is high. `Unresolved` cannot transition to `Succeeded` or `Failed`; the choice or missing evidence must be resolved first.

| Variable | Type | Expected range | Source | Meaning |
|---|---|---:|---|---|
| `p_b` | int | `0` or `1` | evidence and world predicates | One authored eligibility predicate for branch `b`. |
| `O_b` | int | `0` or `1` | quest outcome | Whether branch `b` supports the frozen success or failure outcome. |
| `E_b` | int | `0` or `1` | calculated | Complete eligibility of branch `b`. |
| `Priority_b` | int | `1–100` | branch data | Tie-breaking priority for automatic branches; it never overrides a valid committed player choice. |
| `ChoiceRequired` | int | `0` or `1` | branch data | Whether success requires an explicit player selection. |
| `SelectedBranch` | identifier | one configured branch ID or null | committed choice | Player selection while the `Choose` objective is uncommitted. |
| `Outcome` | enum | `Succeeded` or `Failed` | quest state | Frozen terminal evaluation used to filter branches. |
| `R_branch` | identifier | eligible branch ID or `Unresolved` | calculated | The sole resolved branch. |

**Output range:** Exactly one eligible configured branch identifier, or `Unresolved`. An automatic priority tie resolves by ascending stable `BranchID`, never load order.

**Example:** A successful decision requires a choice; branches `Remediate` and `Conceal` are both eligible, and the player commits `Remediate`, so `R_branch=Remediate` regardless of automatic priority. If the quest fails and eligible failure branches `InsufficientEvidence` and `EvidenceLost` have priorities `80` and `60`, `R_branch=InsufficientEvidence`.

### `S_flow` — State-Flow Validity

`S_flow(s,t,e) = D_s × A_s,t × G_t × V_e`

The requested transition commits only when `S_flow=1`.

| Variable | Type | Expected range | Source | Meaning |
|---|---|---:|---|---|
| `s` | enum | one canonical quest state | persisted quest | Current state. |
| `t` | enum | one canonical quest state | transition request | Requested destination state. |
| `e` | event | authored event identifier | event log | Event requesting the transition. |
| `D_s` | int | `0` or `1` | persisted quest | Current-state record exists, is valid, and matches the accepted content version. |
| `A_s,t` | int | `0` or `1` | fixed adjacency table | Whether the exact transition appears in the canonical state flow. |
| `G_t` | int | `0` or `1` | quest guards | Whether all destination guards pass, including branch resolution and consequence readiness. |
| `V_e` | int | `0` or `1` | event validator | Whether `e` is authorised for this quest, current state, and transaction key. |
| `S_flow` | int | `0` or `1` | calculated | Complete validity of the requested transition. |

The only adjacency entries with value `1` are `Locked→Available`, `Available→Active`, `Active→Succeeded`, `Active→Failed`, `Succeeded→Completed`, and `Failed→Completed`. All others, including self-transitions and outgoing transitions from `Completed`, are `0`.

**Output range:** Binary. A `0` rejects the transition without mutating quest, inventory, reputation, skill, or world state and records the failed guard for diagnostics.

**Example:** For `Active→Succeeded`, valid persisted state, passed success guards, and an authorised objective-completion event give `1×1×1×1=1`. A direct `Available→Completed` request gives `A_s,t=0`, so `S_flow=0` regardless of every other input.

## Edge Cases

- **Simultaneous conflicting quests:** Serialize acceptance transactions. The first committed transaction acquires the conflict tag and item reservations; if transaction order is exactly tied, ascending `QuestID` wins. Every losing quest remains `Available`, identifies the blocker, and is automatically re-evaluated when the tag is released. No partial reservation or duplicate activation persists.
- **Quest giver death or permanent unavailability:** Never alter quest state solely because an NPC instance disappears. For `Available` quests, route acceptance to the authored fallback contact or dossier. For `Active` quests, transfer presentation objectives to that fallback while preserving evidence and checkpoints. If the death is itself a branch event, apply its explicit consequence flag; do not infer a branch from absence. If no fallback is authored, validation blocks release of the quest definition.
- **Item consumed by another quest:** A reserved unique item cannot be consumed by another quest. Shared evidence is read-only unless the consuming quest owns a valid reservation token. If legacy or corrupted state records external consumption, restore an evidence-equivalent archived record when provenance exists; otherwise activate `UseAlternativeEvidence`. Use `FailQuest` only when that policy was authored and shown before consumption.
- **Save mid-quest:** Save only at committed objective and choice boundaries, plus the live reservation ledger. On load, restore the latest boundary, rebuild derived UI state, and validate reservations before allowing progress. An interrupted consequence transaction resumes idempotently from `Succeeded` or `Failed`; rewards and effects cannot double-commit.
- **Branch-choice reversal:** Before the `Choose` objective commits, replacing the selection is permitted and produces no consequences. After commit, deny timeline reversal. Any apology, appeal, restitution, or policy change is a later authored branch consequence that preserves the original flag. Isolated replay never changes canonical state.
- **Reputation gating:** A quest in `Locked` recalculates its declared reputation predicate whenever `Reputation & Honour` commits a relevant change. Once `Available`, later reputation loss does not relock it. If a critical route loses a preferred reputation branch, expose an authored restorative or lower-trust route; never require impossible grinding or leave the storyline without a resolvable `.04` quest.
- **Creative-Mode bypass:** Treat lab, skill, budget, resource-cost, reputation-threshold, and regulator-presence guards as satisfied according to their declared bypass policy. Preserve quest order, evidence predicates, unique story-item reservations, conflict tags, branch exclusivity, and `S_flow`. Replace regulator presentation with neutral dossier review. Keep all completion, rewards, and branch flags inside the Creative profile.
- **Two completion events in one frame:** Commit by the consequence idempotency key. The first valid transaction writes `Completed`; later duplicates read the committed result and produce no additional skill XP, reputation, inventory, or world effects.
- **Content update during an active quest:** Continue using the accepted content version. If that version is unavailable after update, migrate only through an authored mapping from old checkpoints, items, and branch flags. Without a complete mapping, return the quest to the last valid persisted snapshot under the bundled compatibility definition; never guess a branch.
- **Invalid or deleted dependency:** Keep the quest `Locked`, report the exact missing quest, lab, skill, reputation, item, objective, or branch identifier, and reject the data package. Do not reinterpret an unknown identifier as satisfied.
- **Cross-storyline contradiction:** Apply committed event flags in chronological commit order for context, while each storyline retains its own terminal branch. If two flags are declared mutually exclusive, prevent the second quest's acceptance through a conflict tag or offer its authored reconciliation variant; never overwrite the earlier flag silently.
- **Non-finite formula input:** Reject the affected availability, reward, duration, branch, or transition transaction atomically. Preserve the prior quest state and identify the invalid field; do not clamp `NaN`, infinity, malformed weights, or invalid identifiers into a playable result.
- **Sensitive-content data leak:** If any authored objective, evidence record, codex link, variable, or localisation text contains disallowed actionable drug, genetic, radiological, nuclear, or biological details, content validation fails and the quest cannot be packaged. Replacing such details with fictional identifiers must not preserve actionable values in metadata.

## Dependencies

- **Upstream (Depends on):**
  - `Lab Types & Facilities` (`design/gdd/lab-types.md`) — defines the 14 lab facilities across 6 regions as quest venues, equipment tiers, and credential milestones.
  - `Skill Progression` (`design/gdd/skill-progression.md`) — supplies player discipline skill levels required to unlock narrative arcs and evaluate analytical complexity.
  - `Analytical Instruments` (`design/gdd/analytical-instruments.md`) — generates analytical spectra (NMR, MS, HPLC) utilized as empirical evidence in quest submissions.
- **Downstream (Depended on by):**
  - `PiHKAL & TiHKAL Pathways` (`design/gdd/pihtkal-tihkal.md`) — embeds educational synthetic pathways into historical research arcs and academic/underground contracts.
  - `Character Customization & RPG Systems` (`design/gdd/character-customization.md`) — rewards narrative completion with reputation shifts, unique PPE coats, and alchemical creature awakening rituals (Phoenix, Dragon).
  - `Open World & Streaming` (`design/gdd/open-world.md`) — streams safe houses, quest-giver NPC locations, and clandestine courier drop points.

## Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `QuestAvailabilityThreshold` | float64 | $0.80$ | $0.50 - 1.00$ | Prerequisite reconciliation score required to shift quest from Locked to Available |
| `BranchChoiceGracePeriodSec` | float64 | $10.0\text{ s}$ | $0.0 - 30.0\text{ s}$ | Confirmation window before committing irrevocable narrative branch selections |
| `MaxActiveQuestsSimultaneous` | int32 | $5$ | $1 - 20$ | Maximum concurrent active storyline quests allowed to prevent tag lock contention |
| `ReputationRewardMultiplier` | float64 | $1.00$ | $0.25 - 3.00$ | Global scaling factor for reputation gains/losses upon quest resolution |
| `QuestEvidenceValidationTolerance` | float64 | $0.02$ | $0.005 - 0.05$ | Analytical spectral match error tolerance for quest evidence acceptance |

## Acceptance Criteria

Implement as deterministic Unreal Automation Specs under `Labcraft.Storyline.*`, using quest-store, inventory, lab, skill, reputation, NPC, and consequence-transaction test doubles.

1. `Labcraft.Storyline.StateFlow.Availability` — **GIVEN** a `Locked` quest whose hard predicates pass and whose `P_avail` meets `θ_avail`, **WHEN** prerequisite reconciliation commits, **THEN** its state becomes `Available` and no reward or item reservation is created.
2. `Labcraft.Storyline.StateFlow.Activation` — **GIVEN** an `Available` quest with free conflict tags and reservable items, **WHEN** acceptance commits, **THEN** its state becomes `Active`, all declared tags and items are reserved atomically, and the accepted content version is stored.
3. `Labcraft.Storyline.StateFlow.Success` — **GIVEN** an `Active` quest with every mandatory success predicate satisfied and a resolved branch, **WHEN** the final objective commits, **THEN** the state becomes `Succeeded` and remains there until consequence commit.
4. `Labcraft.Storyline.StateFlow.Failure` — **GIVEN** an `Active` quest whose authored terminal fail predicate passes, **WHEN** the failure event commits, **THEN** the state becomes `Failed`, completed evidence is preserved, and its recovery route is recorded.
5. `Labcraft.Storyline.StateFlow.Completion` — **GIVEN** a quest in `Succeeded` or `Failed`, **WHEN** its outcome consequence bundle commits, **THEN** the state becomes `Completed` with exactly one terminal `OutcomeID` and no outgoing canonical transition.
6. `Labcraft.Storyline.StateFlow.InvalidTransition` — **GIVEN** any request outside the six allowed state transitions, **WHEN** `S_flow` is evaluated, **THEN** it returns `0` and quest, inventory, reputation, skill, and world state remain unchanged.
7. `Labcraft.Storyline.StateFlow.DeterministicReplay` — **GIVEN** identical persisted inputs and the same ordered event log, **WHEN** quest evaluation is repeated across ten runs, **THEN** every run produces identical states, branches, rewards, and consequence keys without random sampling.
8. `Labcraft.Storyline.Formula.Availability` — **GIVEN** default weights with `H=1`, `Q=1`, `L=1`, `K=1`, `R=0.8`, and `C=1`, **WHEN** `P_avail` is calculated, **THEN** the result is `0.97`; **AND GIVEN** `H=0`, **THEN** the result is `0`.
9. `Labcraft.Storyline.Formula.RewardWeighting` — **GIVEN** raw discipline rewards `0.715` and `0.485` with `XP_base=100`, **WHEN** `W_reward` is normalised and rounded, **THEN** the submitted discipline awards are `60` and `40` and sum to `100`.
10. `Labcraft.Storyline.Formula.EstimatedDuration` — **GIVEN** objective time `33.5`, travel `8`, branch time `4`, mastery `0.6`, and familiarity coefficient `0.20`, **WHEN** `T_est` is calculated within valid bounds, **THEN** it returns `41` whole minutes and creates no countdown or timed failure.
11. `Labcraft.Storyline.Formula.BranchResolution` — **GIVEN** two eligible success branches and a committed required choice of `Remediate`, **WHEN** `R_branch` resolves, **THEN** it returns `Remediate` regardless of automatic branch priorities.
12. `Labcraft.Storyline.Formula.FlowValidity` — **GIVEN** valid data, guards, and event authorisation for `Active→Succeeded`, **WHEN** `S_flow` is calculated, **THEN** it returns `1`; **AND GIVEN** `Available→Completed`, **THEN** it returns `0`.
13. `Labcraft.Storyline.Formula.InvalidInput` — **GIVEN** a non-finite formula input, weights that do not total `1.00`, or an invalid duration bound, **WHEN** evaluation is requested, **THEN** the transaction is rejected without mutating quest state and identifies the invalid field.
14. `Labcraft.Storyline.Content.Coverage` — **GIVEN** the complete storyline dataset, **WHEN** lab keys and main quest IDs are enumerated, **THEN** exactly the 14 configured lab types are present, each has exactly `.01–.04`, and there are exactly 56 main quest records.
15. `Labcraft.Storyline.Content.Roles` — **GIVEN** any of the 14 storyline definitions, **WHEN** its canonical relationship data is inspected, **THEN** the mentor, rival, regulator, and theme exactly match the authoritative table in this document.
16. `Labcraft.Storyline.Content.ArcPattern` — **GIVEN** any storyline, **WHEN** its four main quests are completed in order, **THEN** `.01` records the disputed question, `.02` commits evidence, `.03` commits pressure and disclosure, and `.04` commits exactly one terminal branch.
17. `Labcraft.Storyline.Content.CrossLabIndependence` — **GIVEN** one unresolved optional cross-storyline reference, **WHEN** another lab storyline's critical path is evaluated, **THEN** that path retains at least one resolvable route and no optional reference is a hard blocker.
18. `Labcraft.Storyline.Content.SensitiveSafety` — **GIVEN** all quest data and localised narrative strings, **WHEN** sensitive-content validation scans drug, genetic, radiological, nuclear, and dual-use fields, **THEN** no real recipes, quantities, conditions, procurement, dosing, consumption, concealment, sequences, or weaponisation instructions are packageable.
19. `Labcraft.Storyline.Content.Convergence` — **GIVEN** fewer than 14 committed terminal storyline flags, **WHEN** the Principal Investigator quest is reconciled, **THEN** it remains `Locked`; **AND GIVEN** all 14 flags, **THEN** it becomes eligible for normal availability evaluation.
20. `Labcraft.Storyline.Conflict.SimultaneousAcceptance` — **GIVEN** two `Available` quests sharing an exclusive conflict tag and simultaneous acceptance requests, **WHEN** transactions commit, **THEN** exactly one becomes `Active` by committed order then ascending `QuestID`, while the other remains `Available` and names the blocker.
21. `Labcraft.Storyline.NPC.QuestGiverDeath` — **GIVEN** an `Active` quest whose giver dies or becomes permanently unavailable, **WHEN** the next presentation objective begins, **THEN** the authored fallback contact or dossier receives it and committed evidence, checkpoint, and quest state are preserved.
22. `Labcraft.Storyline.Inventory.Reservation` — **GIVEN** a unique item reserved by one `Active` quest, **WHEN** another quest attempts to consume it, **THEN** consumption is denied atomically and both quests retain their prior states.
23. `Labcraft.Storyline.Inventory.ShareableEvidence` — **GIVEN** evidence marked `Shareable` and reserved by one quest, **WHEN** another authorised quest reads it, **THEN** both can reference the same provenance record while only the reservation owner may change its tested or archived state.
24. `Labcraft.Storyline.Persistence.MidQuestSave` — **GIVEN** a save during an `Active` objective after one committed checkpoint and additional uncommitted UI progress, **WHEN** the save loads, **THEN** the committed checkpoint and reservations are restored and uncommitted progress is reconstructed or discarded without duplicate evidence.
25. `Labcraft.Storyline.Persistence.PendingConsequence` — **GIVEN** a save in `Succeeded` or `Failed` before the outcome bundle finishes, **WHEN** the save loads, **THEN** the same idempotency key resumes the bundle and reaches `Completed` exactly once.
26. `Labcraft.Storyline.Branch.PreCommitReversal` — **GIVEN** an uncommitted `Choose` objective, **WHEN** the player replaces one eligible selection with another, **THEN** the new selection is used and no consequence from the earlier selection is committed.
27. `Labcraft.Storyline.Branch.PostCommitReversal` — **GIVEN** a committed branch choice, **WHEN** reversal is requested, **THEN** the request is denied without deleting the original flag and only an authored later restitution, appeal, or policy-change quest may add context.
28. `Labcraft.Storyline.Reputation.LockedGate` — **GIVEN** a `Locked` quest below its declared reputation threshold, **WHEN** the referenced reputation rises to that threshold and all other guards pass, **THEN** availability is recalculated through `P_avail` and the quest may become `Available`.
29. `Labcraft.Storyline.Reputation.NoRelock` — **GIVEN** an `Available` quest, **WHEN** relevant reputation later falls below its original threshold, **THEN** it remains `Available`, warns of changed context, and retains at least one authored resolvable route.
30. `Labcraft.Storyline.CreativeMode.Bypass` — **GIVEN** a new Creative profile, **WHEN** a quest checks lab, skill, budget, resource-cost, reputation-threshold, and regulator-presence gates, **THEN** declared Creative bypasses satisfy them while quest-order, evidence, conflict, reservation, branch, and `S_flow` requirements remain enforced.
31. `Labcraft.Storyline.CreativeMode.RegulatorFallback` — **GIVEN** a regulator-owned presentation in Creative Mode, **WHEN** its objective starts, **THEN** no regulator NPC spawns and a neutral dossier review applies the same evidence predicates without regulator relationship consequences.
32. `Labcraft.Storyline.CreativeMode.ProfileIsolation` — **GIVEN** a completed Creative storyline and an unresolved Campaign version of that storyline, **WHEN** the Campaign profile loads, **THEN** Creative rewards, branch flags, and completion state have not altered the Campaign profile.
33. `Labcraft.Storyline.Reward.Idempotency` — **GIVEN** duplicate completion events with the same `QuestID`, `OutcomeID`, and `ProfileID`, **WHEN** both are processed, **THEN** exactly one skill XP request, reputation transaction, inventory transaction, and world consequence bundle commits.
34. `Labcraft.Storyline.Reward.SkillOwnership` — **GIVEN** a completed quest with weighted discipline XP requests, **WHEN** Skill Progression accepts them, **THEN** quest code does not alter skill tiers, thresholds, caps, or cooldowns directly and the cross-link resolves to [`skill-progression.md`](skill-progression.md).
35. `Labcraft.Storyline.Reward.ReputationOwnership` — **GIVEN** an outcome with reputation consequences, **WHEN** its bundle commits, **THEN** all reputation validation and mutation occurs through `Reputation & Honour` and the cross-link resolves to [`reputation-honour.md`](reputation-honour.md).
36. `Labcraft.Storyline.Failure.Recoverable` — **GIVEN** any authored main quest failure outcome, **WHEN** it reaches `Completed`, **THEN** the same storyline exposes an explicit alternative or remedial route that can still produce its terminal storyline flag without resetting unrelated completed quests.
37. `Labcraft.Storyline.ContentVersion.Migration` — **GIVEN** an active quest whose accepted content version is removed, **WHEN** a complete authored migration exists, **THEN** checkpoint, evidence, reservations, and branch state map deterministically; **AND WHEN** no complete migration exists, **THEN** no branch is guessed and the compatibility definition preserves the prior snapshot.
38. `Labcraft.Storyline.Replay.CanonicalIsolation` — **GIVEN** a `Completed` canonical quest, **WHEN** it is replayed in an isolated scenario, **THEN** the replay can reproduce objectives but cannot grant rewards, reserve world items, change reputation, alter terminal flags, or replace the canonical outcome.
