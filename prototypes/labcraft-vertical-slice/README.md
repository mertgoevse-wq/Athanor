<!-- VERTICAL SLICE - NOT FOR PRODUCTION -->
<!-- Validation Question: Does a player, starting from nothing, experience the scientific authenticity and discovery of real organic synthesis within 4 minutes, without developer guidance — and can we execute this complete loop at representative Unreal Engine quality? -->
<!-- Date: 2026-11-18 -->

# Labcraft Vertical Slice: Organic Synthesis Simulation

> **Build Type**: Pre-Production Vertical Slice Prototype  
> **Target Scenario**: Esterification Synthesis of Methyl Salicylate (Oil of Wintergreen)  
> **Duration**: 3–5 Minutes Continuous Playthrough  
> **Engine**: Unreal Engine 5.4.4 (Target) / 5.8 (Reference)  
> **Architecture Compliance**: Stamped against `docs/architecture/control-manifest.md` (Version: 2026-11-18)  

---

## 1. Validation Purpose

This vertical slice validates whether the core Labcraft loop delivers its intended player fantasy — **the feeling of mastery, scientific discovery, and physical competence in a laboratory setting** — within a 4-minute unguided gameplay session, while validating the production velocity and technical feasibility of the Unreal Engine 5.4/C++ architecture.

---

## 2. Playable Scenario: Methyl Salicylate Esterification

The player is tasked with synthesizing **Methyl Salicylate** ($\text{C}_8\text{H}_8\text{O}_3$, Oil of Wintergreen) via Fischer esterification:
$$\text{Salicylic Acid} + \text{Methanol} \xrightarrow{\text{H}_2\text{SO}_4,\ 85^\circ\text{C}} \text{Methyl Salicylate} + \text{H}_2\text{O}$$

### The 4-Stage Core Game Loop:
1. **[Start - Apparatus Assembly]**:
   - Player picks up a 250 mL round-bottom flask and places it on the heating mantle.
   - Picks up a 24/40 Liebig reflux condenser and connects it to the flask neck.
   - Proximity snap halo triggers (`IP-01`, `ADR-0002`); ground-glass ceramic friction chirp confirms joint seating.
2. **[Challenge 1 - Reagent Transfer & Stoichiometry]**:
   - Dispense $0.10\,\text{mol}$ ($13.8\,\text{g}$) Salicylic Acid and $0.50\,\text{mol}$ ($20.3\,\text{mL}$) Methanol.
   - Add $0.5\,\text{mL}$ concentrated Sulfuric Acid catalyst via dropwise burette/pipette.
   - Two-phase transaction (`IP-04`, `ADR-0003`) validates capacity and reserves moles. Liquid outflow uses Torricelli analog pouring curve (`IP-02`).
3. **[Challenge 2 - Thermal Regulation & 100 Hz Kinetics]**:
   - Rotate heating mantle variac dial (`IP-03`) to $85^\circ\text{C}$.
   - The 100 Hz numerical kinetic integrator (`ADR-0001`) runs stiff ODE integration.
   - Player monitors HUD telemetry: reflux condenser cooling jacket keeps vapor pressure under control; prevents overpressure bursting ($P < 1.8\,\text{atm}$).
4. **[Resolution - Spectral Elucidation & Level-Up]**:
   - Once conversion exceeds $95\%$, player withdraws a $10\,\mu\text{L}$ aliquot into an NMR tube.
   - Loads NMR spectrometer and opens 2D spectral visualizer (`IP-05`).
   - Integrates the characteristic methyl ester singlet at $\delta = 3.92\,\text{ppm}$ ($3\text{H}$) and the phenolic $-\text{OH}$ singlet at $\delta = 10.75\,\text{ppm}$ ($1\text{H}$).
   - Purity confirmed ($98.2\%$ purity, $95.4\%$ yield).
   - Organic Chemistry XP awarded ($+350\,\text{XP}$), triggering level-up animation: **Novice $\to$ Adept Organic Chemist**.

---

## 3. Controls & Modalities

| Action | Mouse & Keyboard | Gamepad (Xbox / Joy-Con) | Contactless Webcam |
|---|---|---|---|
| Translate / Pick Item | Left Click Hold & Drag | Right Stick + `A` Button | Index-Thumb Pinch Grasp |
| Align & Snap Joint (`IP-01`) | `Shift` + Release in Halo | `LT` (Joint Lock) + `A` | Release Pinch in Ghost Ring |
| Analog Pour Tilt (`IP-02`) | Right Click Drag / Wheel | Right Trigger (`RT`) Analog Pull | Wrist Roll/Pitch Angle |
| Rotate Variac Dial (`IP-03`) | Mouse Wheel over Dial | Right Stick Orbit / D-Pad | Two-Finger Key Twist |
| ROI Spectral Zoom (`IP-05`) | Box Drag / Mouse Wheel | Triggers (`RT` Zoom / `LT` Out) | Two-Hand Framing Gesture |
| Emergency Eyewash (`IP-07`) | `Spacebar` / Click Screen Edge | `LB` + `RB` Dual Shoulder | Double Palm Raise |
