# Accessibility Requirements

> **Status**: Committed
> **Author**: user + ux-designer
> **Last Updated**: 2026-11-18
> **Accessibility Tier Target**: Standard
> **Platform(s)**: PC / Console (Xbox Series X/S, PlayStation 5)
> **External Standards Targeted**:
> - WCAG 2.1 Level AA
> - AbleGamers CVAA Guidelines
> - Xbox Accessibility Guidelines (XAG) [Yes — full alignment]
> - PlayStation Accessibility (Sony Guidelines) [Yes — full alignment]
> **Accessibility Consultant**: None engaged (internal studio standards)
> **Linked Documents**: `design/gdd/systems-index.md`, `design/ux/interaction-patterns.md`, `docs/architecture/architecture.md`
> **Template**: Accessibility Requirements

---

## Accessibility Tier Definition

### Tier Definitions

| Tier | Core Commitment | Typical Effort |
|------|----------------|----------------|
| **Basic** | Critical player-facing text is readable at standard resolution. No feature requires color discrimination alone. Volume controls exist for music, SFX, and voice independently. The game is completable without photosensitivity risk. | Low — primarily design constraints |
| **Standard** | All of Basic, plus: full input remapping on all platforms, subtitle support with speaker identification, adjustable text size, at least one colorblind mode, and no timed input that cannot be extended or toggled. | Medium — requires dedicated implementation work |
| **Comprehensive** | All of Standard, plus: screen reader support for menus, mono audio option, difficulty assist modes, HUD element repositioning, reduced motion mode, and visual indicators for all gameplay-critical audio. | High — requires platform API integration and significant UI architecture |
| **Exemplary** | All of Comprehensive, plus: full subtitle customization (font, size, color, background, position), high contrast mode, cognitive load assist tools, tactile/haptic alternatives for all audio-only cues, and external third-party accessibility audit. | Very High — requires dedicated accessibility budget and specialist consultation |

### This Project's Commitment

**Target Tier**: **Standard** (with selected Comprehensive features for physical simulation)

**Rationale**:  
Labcraft is a scientific chemistry simulation RPG with realistic physical interactions (joint snapping, analog fluid pouring, stopcock tuning, and spectral analysis). To ensure that fine-motor dexterity barriers never prevent chemistry students or players with physical disabilities from mastering syntheses:
1. All physical manipulation interactions provide direct digital/numeric alternatives (direct molar entry dialogs, snap assist multipliers, auto-pour toggles).
2. Color-coded chemical indicators (titration endpoints, pH strips, precipitate states, gas evolutions) are backed by redundant icons, text tags, and tooltips.
3. Subtitles with speaker identification cover 100% of narrative dialogue and contextual mentor guidance.
4. Input modalities support seamless switching between Keyboard/Mouse, Gamepad, and Contactless Webcam tracking, with fail-safe velocity dampening on tracking loss.

**Features explicitly in scope (beyond tier baseline)**:
- **Pour Rate Limiter & Auto-Transfer**: Allows motor-impaired players to transfer precise chemical volumes without analog trigger or wrist fine-control.
- **Colorblind Palettes (Protanopia, Deuteranopia, Tritanopia)**: Full spectrum remap for chemical color changes, flame test spectra, and HUD warning arcs.
- **Photosensitivity / Flash Safeguards**: Visual strobe reduction and no flash rate exceeding 2 Hz during chemical combustions or electric arcs.

**Features explicitly out of scope**:
- Full text-to-speech screen reader integration for deep 2D NMR spectral contours (covered via exportable CSV tabular data).

---

## Visual Accessibility

| Feature | Target Tier | Scope | Status | Implementation Notes |
|---------|-------------|-------|--------|---------------------|
| Minimum text size — menu UI | Standard | All menu screens | Committed | 24px minimum at 1080p, scaling proportionally at 4K. |
| Minimum text size — subtitles | Standard | All voiced content | Committed | 32px minimum at 1080p with opaque backing plate. |
| Minimum text size — HUD telemetry | Standard | Real-time vessel telemetry | Committed | 20px minimum for temperature, pressure, and tilt readouts. |
| Text contrast ratio | Standard | All UI and menus | Committed | Minimum 4.5:1 ratio for body text (WCAG AA); 7:1 for subtitles. |
| Colorblind modes (Protan, Deutan, Tritan) | Standard | Chemical solutions, HUD alerts, wiring | Committed | Full shader-based LUT correction and palette shifting. |
| Color-as-only-indicator audit | Basic | All systems | Committed | Every chemical color shift is paired with text label or icon. |
| UI scaling | Standard | Menus and HUD | Committed | Slider range 75% to 150% (default 100%). |
| Motion / screen shake reduction | Standard | Explosions, centrifuges, vehicle travel | Committed | Toggle in settings to disable camera bob, blur, and violent screen shake. |
| Strobe / flash reduction | Basic | Combustions, electrical arcs | Committed | Flash frequency clamped below 2 Hz; optional 80% luminance dampener. |
| Subtitles — speaker identification | Standard | All 14 lab storyline dialogues | Committed | Speaker name prepended with high-contrast badge. |

### Color-as-Only-Indicator Audit

| Location | Color Signal | What It Communicates | Non-Color Backup | Status |
|----------|-------------|---------------------|-----------------|--------|
| Chemical Vessels | Clear to Pink shift | Phenolphthalein titration endpoint | Floating pH badge with numeric value ($8.2 \to 10.0$) and droplet icon | Resolved |
| Joint Snap Ghost | Cyan vs Amber halo | Valid joint taper vs size mismatch | Checkmark icon vs "Size Mismatch (14/20 vs 24/40)" text badge | Resolved |
| Vessel Tilt Warning | Yellow / Red arc | $75\%$ and $90\%$ of critical spill angle | Pulsing numeric degrees from spill ($\Delta\theta^\circ$) and warning triangle icon | Resolved |
| Hazard GHS Badges | Red diamond border | Toxic, Corrosive, Flammable classes | Official GHS pictograms and text acronyms (CORR, TOX, FLAM) | Resolved |
| Instrument Monitors | Peak trace color | Analyte retention or chemical shift | Numerical peak list table with retention time and area integrals | Resolved |

---

## Motor Accessibility

| Feature | Target Tier | Scope | Status | Implementation Notes |
|---------|-------------|-------|--------|---------------------|
| Full input remapping | Standard | Keyboard/Mouse, Gamepad | Committed | All actions rebindable with conflict warnings; persisted to profile. |
| Seamless input switching | Standard | Global runtime | Committed | Auto-detects mouse, gamepad stick, or webcam movement without pause. |
| Hold-to-press alternatives | Standard | Pouring, dragging, zoom | Committed | Every sustained hold has a single-click toggle alternative. |
| Rapid input alternatives | Standard | Centrifuge hand-crank, emergency stop | Committed | Zero button mashing; single press or hold activates mechanism. |
| Pour rate limiter | Comprehensive | Fluid transfer (`IP-02`) | Committed | Caps pour speed to prevent accidental overfills due to motor tremor. |
| Joint snap assist multiplier | Comprehensive | Glassware assembly (`IP-01`) | Committed | Proximity snap radius adjustable from $0.5\times$ to $3.0\times$. |
| Webcam loss fail-safe | Standard | Contactless tracking (`IP-06`) | Committed | 120ms optical watchdog freezes held vessels safely on tracking loss. |

---

## Cognitive Accessibility

| Feature | Target Tier | Scope | Status | Implementation Notes |
|---------|-------------|-------|--------|---------------------|
| Pause anywhere | Basic | All gameplay states | Committed | Unconditional pause during synthesis, streaming, and cutscenes. |
| Fail-safe accident recovery | Standard | All 14 lab types | Committed | No catastrophic Game Over; incidents trigger cleanup, hospital, or fines. |
| Tutorial persistence | Standard | All procedures | Committed | All lesson steps and mentor instructions reviewable in Lab Manual. |
| Objective & quest clarity | Standard | 14 Lab storyline quests | Committed | Current objective, target compound, and needed glassware visible in 1 keypress. |
| Real-time formula breakdown | Standard | Kinetic & thermodynamic equations | Committed | Inspecting a reaction displays simplified qualitative summary alongside raw math. |
| Tooltip reading time | Standard | Chemical property inspections | Committed | Tooltips stay open until dismissed or cursor leaves hitbox (no auto-timeout). |

---

## Auditory Accessibility

| Feature | Target Tier | Scope | Status | Implementation Notes |
|---------|-------------|-------|--------|---------------------|
| 100% Subtitle coverage | Basic | All spoken lines | Committed | Includes mentors, rivals, regulators, and emergency PA announcements. |
| Independent volume controls | Basic | Audio mixer | Committed | Master, Music, Ambience, Equipment SFX, Dialogue, UI sliders (0–100%). |
| Closed captions for critical SFX | Comprehensive | Safety & equipment alerts | Committed | Directional text captions: `[Overpressure Hiss (Right)]`, `[Glassware Clink]`. |
| Visual directional audio indicators | Comprehensive | Spills, leaks, alarms | Committed | Screen-edge chevron indicator pointing toward off-screen audio events. |
| Mono audio output | Comprehensive | Global audio | Committed | Clean stereo-to-mono downmix preserving channel volume balance. |

---

## Platform Accessibility API Integration

| Platform | API / Standard | Features Planned | Status | Notes |
|----------|---------------|-----------------|--------|-------|
| PC (Windows) | Windows Ease of Access / CommonUI | Full remapping, high-contrast UI mode, subtitle display | Committed | Uses Unreal CommonUI input routing and focus navigation. |
| Steam | Steam Input API | Steam Deck controller profiles, gyro aiming, radial menus | Committed | Native Steam Input action manifest (`game_actions.vdf`). |
| Xbox Series X/S | Xbox Game Core Accessibility (XAG) | Controller remapping, high-contrast, speech-to-text | Committed | Complies with XAG 101, 102, 107, 112. |
| PlayStation 5 | Sony Accessibility Guidelines | Haptic trigger resistance, mono audio, screen reader tags | Committed | DualSense adaptive triggers provide tactile joint seating resistance. |

---

## Per-Feature Accessibility Matrix

| System | Visual Concerns | Motor Concerns | Cognitive Concerns | Auditory Concerns | Addressed | Notes |
|--------|----------------|---------------|-------------------|------------------|-----------|-------|
| Reaction Engine | Temperature color cues | Quick heating cutoff | Complex kinetic equations | Overpressure boiling hiss | Yes | Numeric badges, pause, captions |
| Glassware Physics | Transparent glass caustics | Delicate joint alignment | Multi-piece DAG orientation | Glass breakage crash | Yes | High-contrast outlines, snap assist |
| Inventory System | Small item icons | Drag-and-drop precision | Mass vs slot accounting | Item click feedback | Yes | Grid zoom, numeric transfer modal |
| Analytical Instruments | Densely spaced peak lines | Reticle positioning | Multiplet splitting rules | Instrument beep signals | Yes | Peak list table, zoom, visual cues |
| Safety & Accidents | Peripheral red vignette | Emergency wash activation | Stress during active spills | Fire klaxon alarm | Yes | High-contrast alert, single-key wash |
| Open World Streaming | Map marker clutter | Driving steering control | 6-district orientation | Siren / vehicle audio | Yes | Waypoint pathing, driving assists |
| Storylines & Quests | Small dialogue font | Dialogue choice timing | Narrative triad branches | Voiced lines | Yes | 32px font, untimed dialogue, subtitles |

---

## Accessibility Test Plan

| Feature | Test Method | Test Cases | Pass Criteria | Responsible | Status |
|---------|------------|------------|--------------|-------------|--------|
| Text Contrast | Automated contrast analyzer | All UI screens at 1080p and 4K | Body text $\ge 4.5:1$, Subtitles $\ge 7:1$ | ux-designer | Committed |
| Colorblind Simulation | Coblis filter on captured scenes | Titration, HUD tilt alert, GHS badges | Information 100% readable without color | ux-designer | Committed |
| Full Input Remap | Manual controller/keyboard rebind | Remap all default keys, complete synthesis | All actions functional, bindings persist | qa-tester | Committed |
| Pour Rate Limiter | Motor tremor playtest simulation | Dispense $10.0\,\text{mL}$ with limiter on | No spill or volume overrun exceeds $\pm 0.2\,\text{mL}$ | qa-tester | Committed |
| Photosensitivity | Harding FPA tool audit | Flashiest reactions (thermite, sodium/water) | Zero flashes exceeding 2 Hz threshold | tech-artist | Committed |
| Subtitle Timing | Voice script audio sync check | All 14 lab storyline dialogue tracks | Subtitle matches spoken audio within 100ms | narrative-dir | Committed |

---

## Known Intentional Limitations

| Feature | Tier Required | Why Not Included | Risk / Impact | Mitigation |
|---------|--------------|-----------------|--------------|------------|
| Contactless Webcam Tracking in Low Light | Standard | Webcam computer vision requires $\ge 50\,\text{lux}$ ambient illumination | Webcam tracking drops in dark rooms | Automatic instant fallback to mouse/keyboard or gamepad (`IP-06`) |
| Real-Time Speech Recognition for Lab Commands | Comprehensive | High CPU inference overhead on target hardware budget | Hands-free verbal commands unavailable | Full gamepad and keyboard radial quick-select menus |

---

## Audit History

| Date | Auditor | Type | Scope | Findings Summary | Status |
|------|---------|------|-------|-----------------|--------|
| 2026-11-18 | ux-designer | Initial Specification | Complete Labcraft System Architecture | Standard tier defined with physical sim accommodations | Committed |

---

## External Resources

| Resource | URL | Relevance |
|----------|-----|-----------|
| WCAG 2.1 Guidelines | https://www.w3.org/TR/WCAG21/ | Web and UI text contrast and scaling criteria |
| Game Accessibility Guidelines | https://gameaccessibilityguidelines.com | Comprehensive game accessibility feature inventory |
| Xbox Accessibility Guidelines (XAG) | https://docs.microsoft.com/gaming/accessibility/guidelines | Xbox certification standards and best practices |
| PlayStation Accessibility | https://www.playstation.com/en-us/accessibility/ | Sony console accessibility standards |
| AbleGamers Includification | https://ablegamers.org/ | Assistive motor and cognitive design guidelines |

---

## Open Questions

| Question | Owner | Deadline | Resolution |
|----------|-------|----------|-----------|
| `OQ-ACC-01` | Should dual-camera stereo tracking be supported for depth-impaired players? | ux-designer | Pre-Production Gate | Fallback to standard 2D webcam tracking with single-camera monocular depth estimation. |
| `OQ-ACC-02` | Can NMR peak integration tables be exported to screen readers via OS clipboard? | ui-programmer | Sprint 1 | Implement standard `Ctrl+C` copy of tab-delimited peak tables. |
