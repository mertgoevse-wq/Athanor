# Interaction Pattern Library

> **Status**: Approved
> **Author**: user + ux-designer
> **Last Updated**: 2026-11-18
> **Template**: Interaction Pattern Library

---

## Overview

The Labcraft Interaction Pattern Library establishes the interaction grammar for physical laboratory chemistry simulation. The interaction model balances **scientific tactility** (fine-motor manipulation of fragile borosilicate glassware and sensitive instruments) with **ergonomic accessibility** across three supported input modalities:
1. **Desktop Precision (Mouse & Keyboard)**: Pixel-precise raycasts, mouse-wheel fine tuning, and tactile modifier keys (Shift for micro-stepping, Ctrl for snapping).
2. **Dual-Stick Gamepad (Gamesir Nova Lite, Switch Joy-Cons)**: Analog trigger fluid pouring curves, dual-stick spatial rotation, and haptic rumble cues for ground-glass joint seating.
3. **Contactless Computer Vision (Webcam Hand Tracking via MediaPipe & UE Plugin)**: 21-landmark skeletal hand tracking, One Euro adaptive filtering, pinch grasp detection, and wrist-rotation stopcock control.

All interactions adhere to the core design pillar: **First-principles physical determinism without frustration**. Mechanical actions (spills, joint stress, thermal runaways) are physically simulated, but input transitions and fallbacks are resilient and error-tolerant.

---

## Pattern Catalog

| Pattern ID | Name | Category | Primary Inputs | Target Systems / Screens |
|------------|------|----------|----------------|--------------------------|
| `IP-01` | Precision Joint Snap & Assembly | Physical Manipulation | Mouse Drag, Gamepad Sticks, Pinch Grasp | Glassware Physics, Assembly Bench |
| `IP-02` | Continuous Analog Tilt-and-Pour | Physical Manipulation | Mouse Pitch, Analog Triggers, Wrist Rotation | Vessel Manipulation, Reaction Vessels |
| `IP-03` | Rotational Control (Stopcock & Dials) | Physical Manipulation | Mouse Wheel/Drag, Thumbsticks, Forearm Twist | Separatory Funnels, Mantles, Stirrers |
| `IP-04` | Two-Phase Chemical Transaction | Inventory & Data | Left Click / Drag, Gamepad Face Buttons | Inventory Grid, Reagent Shelf |
| `IP-05` | Spectral Data Visualizer & ROI Zoom | Data Display & Analysis | Box-Select, Pinch-to-Zoom, D-Pad Stepping | Analytical Instruments (NMR, MS, HPLC) |
| `IP-06` | Multimodal Input Arbitration & Safe Loss | Input & Safety | Automatic Fallback Watchdog | Global Laboratory Gameplay |
| `IP-07` | Emergency Safety Reflex Activation | Reaction & Safety | Dedicated Hotkey, Radial Grip, Hand Plunge | Safety & Eyewash Stations, Fire Response |

---

## Patterns

### IP-01: Precision Joint Snap & Assembly

**Category**: Physical Manipulation  
**Used In**: Glassware workbench, distillation apparatus assembly, field chemistry setups.

**Description**:  
Enables players to connect modular ASTM standard taper ground-glass joints (14/20, 24/40) into rigid apparatus DAG networks. When a compatible male taper approaches a female joint socket within snap tolerance, a magnetic visual halo and alignment ghost indicate connection validity.

**Specification**:
- **Proximity & Angle Threshold**: Active snap zone triggers at $\le 4\,\text{cm}$ socket-to-cone distance and $\le 15^\circ$ angular deviation.
- **Input Mapping**:
  - *Mouse/Keyboard*: Left-click hold to drag piece in 3D; holding `Shift` locks translation to joint insertion axis; release within halo to snap.
  - *Gamepad*: Right stick translates in screen space; Left Trigger (`LT`) engages joint lock alignment; `A` confirms attachment.
  - *Webcam*: Index-thumb pinch grasp holds item; bringing piece within socket threshold displays lock ring; releasing pinch seats joint.
- **Visual & Audio Feedback**: Translucent dielectric highlight changes from Cyan (valid joint) to Amber (mismatched taper size, e.g., 14/20 vs 24/40); sharp ground-glass ceramic friction audio chirp upon successful seating.
- **Accessibility Requirements**: Snap assist radius adjustable from $0.5\times$ to $3.0\times$ in settings. Optional toggle mode replaces click-and-hold with single click pickup / single click release.

**When to Use**: Assembling multi-piece glassware circuits (reflux condensers, Dean-Stark traps, vacuum adapters).  
**When NOT to Use**: Freehand item placement on tables or floor terrain (uses terrain surface drop raycast).

---

### IP-02: Continuous Analog Tilt-and-Pour

**Category**: Physical Manipulation  
**Used In**: Reagent transfer, Erlenmeyer mixing, titration burettes, waste disposal.

**Description**:  
Provides continuous control over vessel inclination angle ($\theta$). Once $\theta$ exceeds the dynamic fill-height spill threshold ($\theta_{spill}$), liquid volume drains following Torricelli outflow ($Q = C_d A \sqrt{2gh}$), with visual liquid stream rendering and real-time molar accounting.

**Specification**:
- **Threshold Cueing**: HUD displays a dynamic level arc showing current tilt $\theta$, critical spill angle $\theta_{spill}$, and brim overflow point.
- **Input Mapping**:
  - *Mouse/Keyboard*: Right-click drag vertically or Mouse Wheel increments tilt angle in smooth $1^\circ$ (default) or $0.2^\circ$ (with `Ctrl` precision mode) steps.
  - *Gamepad*: Right Trigger (`RT`) analog pull smoothly maps $0.0 \to 1.0$ to $0^\circ \to 120^\circ$ vessel inclination.
  - *Webcam*: Wrist roll/pitch angle directly dictates flask angle.
- **Visual & Audio Feedback**: Vessel lip forms surface droplet meniscus; audible liquid pouring stream with acoustic pitch modulated by liquid viscosity and stream thickness. Dual-stage HUD alert at $75\%$ and $90\%$ of $\theta_{spill}$.
- **Accessibility Requirements**: "Pour Rate Limiter" option caps maximum pouring velocity. "Auto-Transfer" menu option available for players with motor tremors, allowing direct entry of target molar quantities.

**When to Use**: Pouring liquid mixtures, dispensing solvent from wash bottles, transferring slurries.  
**When NOT to Use**: Solid granular powder additions (uses spatula scoop tap interaction).

---

### IP-03: Rotational Control (Stopcock & Dials)

**Category**: Physical Manipulation  
**Used In**: Separatory funnels, gas flow valves, magnetic stirrer tachometers, heating mantle variacs.

**Description**:  
Continuous or detented $0^\circ \to 360^\circ$ angular input governing aperture open-fraction or power delivery percentage.

**Specification**:
- **Input Mapping**:
  - *Mouse/Keyboard*: Click-and-drag circular tangent or Mouse Wheel scrolling over dial hitbox; numeric readout overlays dial.
  - *Gamepad*: Right Stick circular orbit or D-Pad Up/Down for discrete $5\%$ steps.
  - *Webcam*: Two-finger key twist gesture (thumb and index finger rotating around palm axis).
- **Visual & Audio Feedback**: Mechanical click audio at $15^\circ$ detent intervals; needle/dial position indicator with high-contrast LED numeric value; heating mantles exhibit thermal red-glow emissive ramp.
- **Accessibility Requirements**: Direct keyboard value entry box accessible via double-click on any dial/stopcock; full screen reader announcement of dial percentage changes.

**When to Use**: Operating continuous rate valves, vacuum stopcocks, thermal wattage regulators, stirring hotplates.  
**When NOT to Use**: Discrete on/off toggle switches (uses toggle button press).

---

### IP-04: Two-Phase Chemical Transaction

**Category**: Inventory & Data  
**Used In**: Chemical storage cabinets, reagent shelves, analytical sample preparation.

**Description**:  
Reconciles discrete inventory slots with continuous thermodynamic solutions. Transferring a chemical container reserves requested moles, validates solubility and vessel capacity, and commits the transfer atomically.

**Specification**:
- **Transaction Flow**:
  1. *Select Reagent*: Hover/focus container to display Chemical ID, purity, temperature, volume, and hazard tags.
  2. *Quantity Dialog*: Default slider offers quick fractions ($10\%$, $25\%$, $50\%$, $100\%$, or exact stoichiometry match).
  3. *Validation Check*: Real-time density calculation checks target vessel overfill and chemical compatibility.
  4. *Commit / Cancel*: Single confirm action executes atomic transfer.
- **Input Mapping**:
  - *Mouse/Keyboard*: Drag-and-drop icon onto recipient vessel; quick double-click opens molar transfer modal.
  - *Gamepad*: `A` button opens transfer context menu; Left/Right bumpers step standard molar aliquots ($0.01\,\text{mol}$, $0.1\,\text{mol}$, $1.0\,\text{mol}$).
- **Accessibility Requirements**: High-contrast hazard symbols (GHS toxicity, flammability, corrosive icons) accompanying all color badges; text-to-speech chemical name and concentration pronunciation.

**When to Use**: Moving stock reagents from storeroom bottles into reaction glassware.  
**When NOT to Use**: In-situ reaction mixing during physical pouring (governed by `IP-02`).

---

### IP-05: Spectral Data Visualizer & ROI Zoom

**Category**: Data Display & Analysis  
**Used In**: Analytical instruments (1H/13C NMR, GC-MS fragmentation, FTIR absorbance, HPLC chromatograms).

**Description**:  
Interactive 2D data plotting canvas allowing chemist players to inspect spectra, zoom into multiplet splitting patterns, integrate peak areas, and measure chemical shift differences ($\delta$ in ppm, $m/z$, or retention time).

**Specification**:
- **Canvas Navigation**:
  - *Pan*: Middle-mouse click drag / Gamepad Left Stick pan.
  - *Zoom*: Mouse Wheel / Gamepad Right Trigger (zoom in), Left Trigger (zoom out) centered on reticle.
  - *Peak Picker*: Hovering within $5\,\text{px}$ of spectral maxima snaps vertical cursor and displays PPM/frequency coordinates.
  - *Integration Box*: Click-and-drag across baseline calculates area under curve normalized to proton count.
- **Visual Feedback**: Crisp vector-line rendering with anti-aliasing; baseline guide line; integration integral curve in distinct color (Emerald Green on Dark Slate background).
- **Accessibility Requirements**: High-contrast mode (monochrome with dotted/dashed line distinction for overlapping traces); keyboard shortcuts for peak stepping (Tab / Shift+Tab); exportable tabular CSV data view.

**When to Use**: Structural elucidation and reaction monitoring on NMR, Mass Spectrometer, and Chromatography monitors.  
**When NOT to Use**: Real-time HUD telemetry graphs (uses simplified sparkline HUD meters).

---

### IP-06: Multimodal Input Arbitration & Safe Loss

**Category**: Input & Safety  
**Used In**: Global laboratory session, seamless input switching.

**Description**:  
Manages live input transitions between Mouse/Keyboard, Gamepad, and Webcam hand tracking. If webcam tracking suffers optical occlusion, low illumination, or boundary exit, tracking state smoothly transitions into a safe hold mode to prevent accidental dropping or shattering of held glassware.

**Specification**:
- **Watchdog Timeout**: If hand landmarks are lost for $> 120\,\text{ms}$, tracking velocity dampens to zero; held vessel freezes at last known spatial coordinates.
- **Takeover Priority**: Any physical hardware event (mouse movement $> 5\,\text{px}$ or gamepad stick deflection $> 10\%$) immediately overrides camera input without mode dialog interruption.
- **Visual Feedback**: HUD displays unobtrusive tracking status icon in upper peripheral zone (Green: Lock, Amber: Tracking Degraded, Grey: Standby).
- **Accessibility Requirements**: Player can lock preferred input device in settings, ignoring camera input entirely.

**When to Use**: Background arbitration throughout all physical lab interactions.  
**When NOT to Use**: Menu-only UI flows where standard focus navigation dominates.

---

### IP-07: Emergency Safety Reflex Activation

**Category**: Reaction & Safety  
**Used In**: Chemical splash incidents, thermal runaway fires, toxic gas leaks, glassware implosions.

**Description**:  
Rapid emergency intervention pattern for decontaminating the player or mitigating lab incidents before injury accumulates. Designed for high-stress, low-cognitive-load execution.

**Specification**:
- **Activation Gestures**:
  - *Mouse/Keyboard*: Pressing emergency hotkey (`Space` or `R`) or clicking prominent screen-edge emergency prompt immediately turns player to nearest safety station (eyewash, safety shower, fume hood sash).
  - *Gamepad*: Pressing both shoulder buttons (`LB` + `RB`) simultaneously activates emergency flush.
  - *Webcam*: Raising both palms flat toward camera triggers instant emergency override.
- **Visual & Audio Feedback**: Screen peripheral red-pulsing vignette transitions to cool blue water wash; prominent audible klaxon alarm with immediate voice reassurance ("Emergency Eyewash Engaged — 15s Continuous Flush").
- **Accessibility Requirements**: Never requires rapid button mashing; single press or hold option available; visual flashing alarms respect photosensitivity guidelines ($\le 2\,\text{Hz}$ flash frequency).

**When to Use**: Responding to active chemical exposures, acid burns, or facility fires.  
**When NOT to Use**: Routine cleaning of glassware at standard sinks (uses standard washing interaction).

---

## Gaps & Patterns Needed

1. **Virtual Reality / Spatial 6-DOF Hand Controllers**: While Labcraft targets PC/Console with webcam tracking, full 6-DOF spatial controller patterns (OpenXR) should be defined for future VR hardware extensions.
2. **Mobile / Tablet Companion Touch Gestures**: Remote instrument monitoring via tablet companion app (pinch-to-zoom spectra, remote emergency shutdown) requires touch-native pattern definitions.

---

## Open Questions

| ID | Topic | Priority | Proposed Resolution |
|---|---|---|---|
| `OQ-UX-01` | Dropwise micro-titration control with webcam tracking | Medium | Implement secondary gesture (thumb-index double tap) to deliver discrete $0.05\,\text{mL}$ droplets when continuous pour is too coarse. |
| `OQ-UX-02` | Gamepad vibration intensity for fragile glassware stress | Low | Map Chaos rigid-body impact impulses to low-frequency gamepad haptic rumble with configurable scale ($0\% \to 200\%$). |
