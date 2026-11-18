# Webcam Hand Tracking & Multimodal Input

> **Status:** Draft
> **Last Updated:** 2026-11-17
> **Implements Pillars:** Immersion, Mastery, Scientific authenticity, Accessibility

## Summary

Webcam Hand Tracking provides a camera-based spatial interaction system allowing players to conduct delicate laboratory manipulations—such as micro-pipetting, volumetric pouring, and stopcock rotation—using their bare hands via standard RGB webcams. The architecture employs an optimized MediaPipe 21-keypoint tracking pipeline with an automatic fallback to Unreal Engine's built-in optical tracker. High-frequency jitter is eliminated using an adaptive One Euro (1€) filter. The system seamlessly arbitrates input between webcam hand tracking, gamepads (Gamesir Nova Lite, Nintendo Switch Joy-Cons with gyro support), and traditional mouse/keyboard WASD setups without dropping active interactions.

> **Quick reference** — Layer: `Presentation/Input` · Priority: `MVP` · Key deps: `Glassware Physics`, `Reaction Engine`, `Inventory System`

---

## 1. Overview

Laboratory chemistry requires tactile dexterity and spatial finesse. The Webcam Hand Tracking system translates real-time webcam video feeds into 3D skeletal hand rigs controlling virtual laboratory hands. Players naturally pinch to grasp test tubes, twist wrists to rotate burette stopcocks during titrations, and depress thumbs to control micropipette plunger stroke depths. When tracking confidence degrades or a webcam is unavailable, the Enhanced Input System transparently bridges controls to dedicated gamepads (supporting dual-stick analog precision and six-axis motion/gyro on Switch Joy-Cons) or precision mouse-wheel cursor modes.

---

## 2. Player Fantasy

- **Total Tactile Immersion:** Reach directly into the fume hood, grasp a volumetric flask, and swirl reagents with genuine hand movements rather than clicking abstract menus.
- **Physical Dexterity Mastery:** Cultivate real physical "finger-fitness"—learning the delicate muscle control needed to titrate dropwise without overshooting the equivalence point.
- **Natural Spatial Intuition:** Transfer physical spatial habits (holding glassware at eye level to read menisci, steadying a pipette with two hands) directly into gameplay.
- **Hardware Inclusivity:** Enjoy physical hand interactions with a standard $20 desktop webcam, while retaining full access via traditional controllers or mouse/keyboard.

---

## 3. Detailed Rules

### 3.1 Tracking Pipeline & Architecture
1. **MediaPipe Primary Pipeline:** The primary tracker ingests a 720p 30/60 FPS RGB video stream, estimating 21 3D hand landmarks per hand (wrist, thumb CMC/MCP/IP/TIP, and four joints per finger).
2. **UE Built-in Fallback:** If the external MediaPipe runtime fails to initialize or encounters a process crash, the engine switches seamlessly within 100 ms to UE 5.4's native optical tracking pipeline.
3. **One Euro (1€) Filtering:** Raw $(x, y, z)$ landmark coordinates pass through dual-rate adaptive low-pass filters to eliminate trembling and sensor jitter during stationary precision tasks while maintaining zero-lag responsiveness during rapid reaches.
4. **Coordinate Mapping:** Normalized camera viewport coordinates $[-1, 1]$ are projected into the player's 3D workspace interaction volume anchored in front of the lab bench camera view.

### 3.2 Core Laboratory Gestures
- **Precision Pinch:** Thumb tip to index finger tip distance ($d_{pinch} < 25\text{ mm}$) initiates a pinch grasp. Used for holding micro-pipettes, tweezers, spatulas, and test tube necks.
- **Power Grip:** All four finger tips flexed toward the palm ($d_{grip} < 40\text{ mm}$) initiates a power cylinder grasp for beakers, Erlenmeyer flasks, and reagent bottles.
- **Plunger Actuation:** With a pipette gripped, the distance between the thumb tip and index MCP joint controls the linear plunger depression ($0.0 - 1.0$), governing liquid aspiration and dispensing.
- **Stopcock Twist:** Relative angular rotation between thumb and index finger around the vessel valve axis controls stopcock bore aperture ($0^\circ = \text{Closed}, 90^\circ = \text{Open}$).
- **Vessel Swirl / Agitation:** Orbiting the wrist in an elliptical plane induces rotational vortex forces in liquid contents via `Glassware Physics`.

### 3.3 Multimodal Input Arbitration & Fallbacks
1. **Priority Arbitration:** Active input device is determined dynamically by user interaction:
   $$\text{ActiveInput} = \begin{cases} 
   \text{WebcamHandTracking} & \text{if } C_{tracking} \ge C_{min} \text{ and } T_{idle} < 2.0\text{ s} \\ 
   \text{Gamepad} & \text{if Gamepad thumbstick/button actuated} \\ 
   \text{MouseKeyboard} & \text{Default fallback} 
   \end{cases}$$
2. **Gamepad Integration:**
   - **Gamesir Nova Lite:** Left stick controls bench traversal; right stick controls hand pointer in 3D; triggers control grip strength and pipette plunger depth; face buttons trigger rapid actions (quench, drop, stir).
   - **Switch Joy-Cons:** Supports decoupled two-handed interaction. Joy-Con gyroscope/accelerometer streams map 1:1 to virtual hand orientation, enabling physical wrist tilting for pours.
3. **Mouse & Keyboard Precision Mode:** Mouse wheel acts as an analog depth/twist axis; holding `Shift` engages micro-stepping for titration stopcocks ($0.1^\circ$ per notch).

### 3.4 Tracking Loss & Safety Recovery
1. **Grace Period Buffer:** If tracking is lost (e.g., hand leaves camera frustum or is occluded by arm), the held glassware does not instantly fall. The system locks the item in a stable "suspended grasp" for $1.5\text{ seconds}$.
2. **Safe Bench Release:** If tracking is not re-acquired within the grace period, the held object gently transitions downward to the nearest bench surface. If no surface exists, the game pauses and prompts the player.

---

## 4. Formulas

### 4.1 One Euro (1€) Adaptive Filter
The cutoff frequency $f_c$ adapts dynamically to the speed of movement $\dot{x}$:
$$f_c = f_{c,min} + \beta |\dot{x}|$$
$$\alpha = \frac{1}{1 + \frac{\tau}{\Delta t}}, \quad \tau = \frac{1}{2\pi f_c}$$
$$\hat{x}_i = \alpha x_i + (1 - \alpha) \hat{x}_{i-1}$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $f_c$ | float64 | $0.5 - 30.0\text{ Hz}$ | Calculated | Adaptive low-pass filter cutoff frequency |
| $f_{c,min}$ | float64 | $0.5 - 2.0\text{ Hz}$ | Tuning Knob | Minimum cutoff (high smoothing for stationary precision) |
| $\beta$ | float64 | $0.001 - 0.1$ | Tuning Knob | Speed coefficient (reduces lag during quick motions) |
| $|\dot{x}|$ | float64 | $\ge 0.0\text{ m/s}$ | Differentiated | Velocity of hand landmark coordinate |
| $\alpha$ | float64 | $0.0 - 1.0$ | Calculated | Smoothing factor applied to current landmark position |
| $\hat{x}_i$ | float64 | Coordinate | Output | Filtered, jitter-free 3D coordinate |

### 4.2 Pinch Grasp Distance Metric
$$d_{pinch} = \sqrt{(x_{thumb} - x_{index})^2 + (y_{thumb} - y_{index})^2 + (z_{thumb} - z_{index})^2}$$
$$GripState = \begin{cases} 
\text{Released} & \text{if } d_{pinch} > d_{release} \\ 
\text{Transitioning} & \text{if } d_{pinch,min} \le d_{pinch} \le d_{release} \\ 
\text{Locked} & \text{if } d_{pinch} < d_{pinch,min} 
\end{cases}$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $d_{pinch}$ | float64 | $0.0 - 150.0\text{ mm}$ | Skeletal Rig | Euclidean distance between thumb and index tips |
| $d_{pinch,min}$ | float64 | $20.0 - 25.0\text{ mm}$ | Calibration | Threshold for secure pinch acquisition |
| $d_{release}$ | float64 | $35.0 - 45.0\text{ mm}$ | Calibration | Hysteresis threshold to prevent grasp flickering |

### 4.3 Stopcock Angular Aperture
$$\theta_{aperture} = \text{clamp}\left(\frac{|\theta_{hand} - \theta_{initial}|}{\pi / 2}, 0.0, 1.0\right) \times 90^\circ$$

| Variable | Type | Range | Source | Description |
|---|---|---|---|---|
| $\theta_{aperture}$| float64 | $0.0^\circ - 90.0^\circ$ | Vessel State | Physical opening angle of burette stopcock |
| $\theta_{hand}$ | float64 | $[-\pi, \pi]$ | Wrist Tracking | Real-time roll angle of operator hand |
| $\theta_{initial}$ | float64 | $[-\pi, \pi]$ | Grasp Event | Hand orientation angle at moment of grasp |

---

## 5. Edge Cases

- **Lighting Fluctuations:** If ambient lighting drops below 100 lux, the MediaPipe pipeline detects increased landmark covariance, raises an on-screen lighting indicator, and increases the 1€ filter smoothing coefficient by 50%.
- **Rapid Hand Exits:** If the player pulls their hand rapidly out of view while pouring liquid, the pouring angle freezes for 500 ms before returning upright to prevent involuntary chemical flooding.
- **Webcam Disconnect:** Sudden USB disconnection immediately halts hand tracking, pauses open continuous pouring actions, and transfers control to the active mouse cursor with an on-screen toast.
- **Two Hands Intersecting:** When two hands overlap in the 2D image plane, the depth network resolves z-ordering; if confidence drops below $0.4$, each hand freezes at its last reliable 3D position.

---

## 6. Dependencies

- **Upstream (Depends on):**
  - Unreal Engine 5.4 Enhanced Input System — maps normalized actions to player abilities.
  - MediaPipe C++ Bridge / OpenCV Plugin — feeds video frames and landmark arrays.
- **Downstream (Depended on by):**
  - `Glassware Physics` (`design/gdd/glassware-physics.md`) — receives grasp points, pour tilt angles, and collision forces.
  - `Reaction Engine` (`design/gdd/reaction-engine.md`) — receives agitation frequencies and addition rates.
  - `Safety & Accidents` (`design/gdd/safety-accidents.md`) — monitors steady hand metrics, tremors, and sudden drops causing breakage.

---

## 7. Tuning Knobs

| Parameter | Type | Default | Safe Range | Gameplay Effect |
|---|---|---|---|---|
| `OneEuroMinCutoff` | float64 | $1.0\text{ Hz}$ | $0.2 - 5.0\text{ Hz}$ | Jitter suppression strength during motionless precision tasks |
| `OneEuroBeta` | float64 | $0.015$ | $0.001 - 0.100$ | Responsiveness during fast reaches |
| `PinchThresholdMm` | float64 | $25.0\text{ mm}$ | $15.0 - 40.0\text{ mm}$ | Distance required to trigger object grasp |
| `LostTrackingGracePeriod` | float64 | $1.5\text{ s}$ | $0.5 - 3.0\text{ s}$ | Time an item remains suspended before bench placement |
| `PipetteStrokeSensitivity`| float64 | $1.00$ | $0.50 - 2.50$ | Scaling factor between thumb deflection and plunger depth |
| `MinTrackingConfidence` | float64 | $0.65$ | $0.40 - 0.90$ | Landmark threshold below which fallback triggers |

---

## Acceptance Criteria

Implement as deterministic Unreal Automation Specs under `Labcraft.Input.HandTracking.*` and `Labcraft.Input.Fallback.*`.

1. `Labcraft.Input.HandTracking.Pipeline.MediaPipeInit` — **GIVEN** a valid video capture device, **WHEN** hand tracking starts, **THEN** MediaPipe initializes and produces 21 3D landmarks per hand at $\ge 30\text{ FPS}$.
2. `Labcraft.Input.HandTracking.Pipeline.UEFallback` — **GIVEN** MediaPipe process termination, **WHEN** tracking fails, **THEN** UE built-in optical tracker assumes control within $100\text{ ms}$ with zero memory leaks.
3. `Labcraft.Input.HandTracking.Filter.JitterReduction` — **GIVEN** a stationary hand with $\pm 5\text{ mm}$ artificial camera sensor noise, **WHEN** processed by the 1€ filter, **THEN** output landmark jitter is $< 0.5\text{ mm}$.
4. `Labcraft.Input.HandTracking.Filter.DynamicLag` — **GIVEN** a rapid hand movement at $1.5\text{ m/s}$, **WHEN** the 1€ filter runs, **THEN** tracking latency does not exceed $25\text{ ms}$.
5. `Labcraft.Input.HandTracking.Gesture.PinchDetection` — **GIVEN** thumb and index finger tip distance closing to $20\text{ mm}$, **WHEN** gesture recognition evaluates, **THEN** `IA_PinchGrip` transitions to `Active`.
6. `Labcraft.Input.HandTracking.Gesture.PipetteAspiration` — **GIVEN** a held micropipette, **WHEN** thumb-to-index MCP distance decreases by 50%, **THEN** liquid aspiration volume is exactly 50% of nominal tip volume.
7. `Labcraft.Input.HandTracking.Gesture.StopcockRotation` — **GIVEN** a pinched burette stopcock, **WHEN** the hand rotates $45^\circ$, **THEN** valve aperture reaches $50.0\%$ flow capacity within $0.5\%$ error.
8. `Labcraft.Input.HandTracking.Loss.GracePeriod` — **GIVEN** an active grasp on a 250mL flask, **WHEN** hand tracking is abruptly interrupted, **THEN** the flask remains suspended in place for $1.5\text{ seconds}$ without shattering.
9. `Labcraft.Input.Fallback.GamepadArbitration` — **GIVEN** active webcam tracking, **WHEN** the right thumbstick on a Gamesir Nova Lite is deflected, **THEN** control shifts immediately to gamepad mode without UI stutter.
10. `Labcraft.Input.Fallback.JoyConGyroPour` — **GIVEN** Nintendo Switch Joy-Con mode active, **WHEN** the right Joy-Con is tilted $60^\circ$ roll, **THEN** virtual glassware tilts $60.0^\circ$ and begins fluid discharge.
11. `Labcraft.Input.Fallback.MousePrecisionScroll` — **GIVEN** mouse/keyboard mode active and stopcock focused, **WHEN** mouse wheel is notched forward, **THEN** stopcock rotates in deterministic increments ($1.0^\circ$ normal, $0.1^\circ$ with Shift held).
