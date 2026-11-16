Research is complete enough to write up. Below is the full report (also note: curl to steamdb/npm registries was blocked by the proxy, so Meta Interaction SDK internals come from Meta's API reference pages rather than source).

---

# VR Throwing: how shipped games and SDKs do it — research report

Code read locally (all under `/home/claude/ext/`, nothing modified):

| Repo | Files read |
|---|---|
| `steamvr_unity_plugin` (ValveSoftware) | `Assets/SteamVR/InteractionSystem/Core/Scripts/Throwable.cs`, `VelocityEstimator.cs`, `Hand.cs`, `Assets/SteamVR/Input/SteamVR_Behaviour_Pose.cs`, `SteamVR_Action_Pose.cs`, `Assets/SteamVR/Scripts/SteamVR_RingBuffer.cs`, `InteractionSystem/Longbow/Scripts/Longbow.cs`, `ArrowHand.cs`, `Samples/Grenade/Grenade.cs` |
| `xri` (needle-mirror of com.unity.xr.interaction.toolkit **3.7.0**) | `Runtime/Interaction/Interactables/XRGrabInteractable.cs`, `Runtime/Interaction/Gaze/XRGazeAssistance.cs`, `Documentation~/xr-grab-interactable.md`, `xr-gaze-assistance.md` |
| `vrtk3` (VRTK tag 3.2.1) | `Assets/VRTK/Scripts/Interactions/GrabAttachMechanics/VRTK_BaseGrabAttach.cs`, `VRTK_InteractGrab.cs` |
| `zinnia` (VRTK v4 core) | `Runtime/Tracking/Velocity/AverageVelocityEstimatorProcess.cs`, `XRNodeVelocityEstimator.cs` |
| `godot-xr-tools` | `addons/godot-xr-tools/misc/velocity_averager.gd`, `functions/function_pickup.gd` |

Meta Interaction SDK source is only distributed through Meta's private UPM registry (blocked by the proxy; no GitHub mirror found), so ISDK details come from Meta's API reference pages.

---

## 0. Contractors VR–style "physical throw + off-hand arc" (requested first)

### 0.1 What could be verified about Contractors / Contractors Showdown (Caveman Studios)

Public written sources on the exact mechanics are thin; the game's own tutorial is in-headset and the Discord is not indexable. What is verifiable:

- **The arc exists and is the default way grenades are aimed in Contractors Showdown (Exfil Zone).** In a Feb-2025 Steam thread players describe "a janky throwing path to show you roughly where the grenade will go" (user Raell); another player (Hugh J Nuss) calls it "auto aim", a label Raell disputes. The thread confirms **free-hand throwing still exists alongside the indicator** and is "used mainly to throw around blind corners", and that a hard free-hand throw "just went straight to my feet" (classic late-release failure). Players asking for nerfs want the indicator removed and "manual throwing, as in Onward" (user sam) — i.e. Onward has **no** arc. Source: [Steam: "Grenades ruin the experience of Exfill mode…"](https://steamcommunity.com/app/2719160/discussions/0/594014716278392290/).
- **Reception is split exactly along the skill/accessibility line**: defenders say it is fair because everyone has it (Raell), detractors say it "removes skill" and that "if the throw path were removed, grenades would be fine" (Hugh J Nuss). Nobody in the thread complains that it is *inaccurate*; they complain it is *too* reliable in a lethal-grenade game. That is the key design lesson: a snapped arc must be balanced by fuse/damage/ammo, not by making the throw worse.
- **Patch-note history for throwables in Contractors (base game)** from Steam announcements:
  - v0.20.2 (22 May 2019): "Grenades are now less bouncy."
  - v0.62.5 (5 Jun 2020): "Modified grenade throw force to not letting it throw that far." (i.e. a throw-velocity scale was reduced).
  - v0.63.0 (13 Jun 2020): "Improved index controller grip input for better object pickup and throw." (analog-grip release tuning).
  - v0.93.0 (1 Sep 2022, "Game Experience Update"): "Added damping effect to the grenade pin", "Improved physics effect of all throwables", and "try out the throwing knife, and see how the knife revolves in the air now" — throwables previously "landed poorly and barely rolled". Source: [SteamDB patch 9433477](https://steamdb.info/patchnotes/9433477).
  - v0.93.3.0 (11 Nov 2022): "Reduced the grenade damage scale". v0.93.6 (3 Aug 2023): fixes for grenades floating after death and claymore triggered by grenade through walls.
  - Sources: [Steam news (≤2020)](https://store.steampowered.com/news/posts/?appids=963930&appgroupname=Contractors+VR&enddate=1592298091), [Steam news (2022–23)](https://store.steampowered.com/news/posts/?feed=steam_community_announcements&appids=963930&appgroupname=Contractors+VR&enddate=1691072646). No Steam patch note I could retrieve mentions the trajectory indicator itself, so it either shipped with Showdown (2024) or via the Quest build / unlisted notes.
- A grenade-through-wall exploit report confirms thrown grenades **inherit hand velocity** in base Contractors ([Steam bug thread](https://steamcommunity.com/app/963930/discussions/0/3104641787516114873/)).

**Not verifiable from public text** (treat as unconfirmed): exactly what toggles the indicator (off-hand raised vs. off-hand near the grenade vs. button), whether the launch speed is fixed or derived from live hand speed, and whether the release velocity is replaced 100% by the arc's launch velocity or blended. The player reports ("roughly where the grenade will go", "auto aim", free-hand still possible for blind corners) are consistent with: arc shown on an explicit secondary input, launch direction taken from the holding hand, and the release velocity replaced by the arc solution when the arc is active. I could not find evidence that the arc applies to throwing knives.

### 0.2 Other games using "preview while still throwing physically" or a close relative

| Game | Trigger for preview | Arc source | Snaps throw? | Source |
|---|---|---|---|---|
| **Resident Evil 4 (2023) VR Mode, PSVR2** | Option *Throwing Controls*: **Type A** = pure motion throw, no preview; **Type B** = hold L2/R2 to show predicted trajectory, release L1/R1 grab to throw | Hand aim (hold-to-aim) | Yes (Type B is described as "the more accurate option") | [seekingtech](https://seekingtech.com/how-to-change-the-throwing-controls-in-resident-evil-4-remake-vr), [gamertagmythras guide](https://gamertagmythras.com/blog/resident-evil-4/resident-evil-4-remake-vr-mode-guide) |
| **Hitman 3 VR (PSVR/PC)** | "While gripping an object hold **left trigger** to activate throw mode"; the **off hand (left controller) shapes the arc**; then "swing the right controller as if throwing and let go of the right grip quickly" — i.e. off-hand aim + physical release, the closest published analogue to the Contractors scheme | Off-hand pose | Partly — players still report throws "fall right in front of the player", so release speed still matters | [gameplay.tips guide](https://gameplay.tips/guides/hitman-3-vr-basics.html), [reddit thread](https://pol1.lr.ggtyler.dev/r/virtualreality/comments/s8m0vx/hitman_3_vr_good_and_bad) |
| **Forefront (Triangle Factory)** | Left stick sets a **range**; right arm throws and "must throw hard enough to reach the set range" | Range dial, not an arc | Partial (distance snapped, speed gated) | [BetaHub issue #133](https://app.betahub.io/projects/pr-7682550116/issues/133) — player calls it "unnecessarily difficult", wants pure physics |
| **Onward** | None — pure manual throw (cited by Showdown players as the no-assist reference) | – | No | Showdown thread above |
| **Pavlov VR** | None; notable for a 2018 grip-vs-trigger controversy: grip to grab, trigger to ready/cook, pull pin, **release trigger to throw**; dev Cy_Op: grip release "is not coming back as the main way to throw" because Vive grip releases flung controllers | – | No | [Steam thread](https://steamcommunity.com/app/555160/discussions/0/3307213006845757086) |
| **Half-Life: Alyx** | No arc; velocity-estimation trick only (see §1) | – | No | commentary below |
| **XRI XRGazeAssistance** (SDK) | Always-on, gaze-based | Solves parabola to gaze hit point | Partial (lerp 0.8) | code below |

I could not confirm an arc for Breachers, Ghosts of Tabor, Zero Caliber, Population: ONE or Rec Room from written sources (Rec Room's paintball-grenade guide describes charging/underhand tosses but no indicator: [briankoponen.com](https://www.briankoponen.com/rec-room-paintball-tips/)).

---

## 1. Velocity estimation — what each SDK/game actually does

### 1.1 SteamVR Interaction System (Valve) — `Throwable.cs` + `VelocityEstimator.cs` + `SteamVR_Behaviour_Pose.cs`
- Four `ReleaseStyle`s: `NoChange`, `GetFromHand` (**default**), `ShortEstimation`, `AdvancedEstimation`.
- `GetFromHand`: asks the runtime for the controller velocity **at a time offset**: `releaseVelocityTimeOffset = -0.011f` s → `OpenVR.Input.GetPoseActionDataRelativeToNow(handle, universe, -0.011, …)` and uses `pose.vVelocity`/`vAngularVelocity`. I.e. Valve's default is "the runtime's own velocity one frame (11 ms @90 Hz) *before* the release", a direct late-release compensation.
- `AdvancedEstimation` = `Hand.GetEstimatedPeakVelocities` → `SteamVR_Behaviour_Pose.GetEstimatedPeakVelocities`:
  ```csharp
  int top = historyBuffer.GetTopVelocity(10, 1);          // peak |v| in last 10 frames, +1 frame
  historyBuffer.GetAverageVelocities(out velocity, out angularVelocity, 2, top); // average of 2 frames before that
  ```
  History ring buffer size **30** (`new SteamVR_HistoryBuffer(30)`), one entry per rendered frame storing runtime pos/rot/vel/angVel. This is the "peak-window" scheme Valve describes for Alyx.
- `ShortEstimation` = `VelocityEstimator`: `velocityAverageFrames = 5`, `angularVelocityAverageFrames = 11`, samples at `WaitForEndOfFrame`, finite difference of **the held object's transform**, angular velocity from quaternion delta → axis-angle (`theta = 2 acos(w)`, wrapped to ±π).
- Post-scale: `scaleReleaseVelocity = 1.1f`; optional `scaleReleaseVelocityThreshold` (-1 = off) with `scaleReleaseVelocityCurve = EaseInOut(0, 0.1, 1, 1)` so drops/tosses get 10 % of the scale and only full throws get 110 % — a "drop vs toss vs throw" differentiator.
- `rigidbody.maxAngularVelocity = 50`; rigidbody interpolation is **disabled while held**, restored on release; velocity assigned directly (`rigidbody.velocity = …`) in `OnDetachedFromHand`.
- Attached-object follow constants (Hand.cs): `MaxVelocityChange = 10`, `VelocityMagic = 6000`, `AngularVelocityMagic = 50`, `MaxAngularVelocityChange = 20` (for `VelocityMovement` attach flag).

### 1.2 Half-Life: Alyx (Valve developer commentary, node `a3_01_throwing`, Tony Cox)
- Controllers are sampled once per frame (~11 ms) so throw intent is "an interesting signal processing problem"; Valve uses **IMU-derived velocity updated ~every 2 ms** so throwing is not tied to frame rate.
- Release velocity: "looks at the **ten frames before the player lets go** and **averages the three frames around peak controller velocity**", explicitly to estimate *when the player intended to release*. Source: [Combine OverWiki transcript](https://combineoverwiki.net/wiki/Developer_commentary/Half-Life:_Alyx).
- Gravity gloves (Jane Ng): launch impulse with consistent flight time, small in-flight steering impulses toward the hand, **generous catch range + subtle haptic when the object enters the range**.
- Players rank Alyx and the stock SteamVR example above most commercial games for this reason (u/Raicuparta, u/Petrie02 in [r/virtualreality thread](https://lr.eu.psf.lt/r/virtualreality/comments/19e1m3q/throwing_in_vr/kjb2pzx/?context=3)).

### 1.3 Unity XR Interaction Toolkit 3.7.0 — `XRGrabInteractable.cs`
Constants (lines 81–94):
```
k_ThrowSmoothingFrameCount = 20
k_DefaultThrowSmoothingDuration = 0.25f
k_DefaultThrowLinearVelocityScale = 1.5f
k_DefaultThrowAngularVelocityScale = 1f
k_DefaultAttachEaseInTime = 0.15f
k_DefaultMaxLinearVelocityDelta = 10f, k_DefaultMaxAngularVelocityDelta = 20f   (velocity-tracking follow only)
k_DeltaTimeThreshold = 0.001f  // skip samples when dt too small (Quest frame-timing quirk)
m_ThrowSmoothingCurve = AnimationCurve.Linear(1f, 1f, 1f, 0f)  // i.e. flat 1.0 → plain average
```
- `StepThrowSmoothing(rawTargetPose, dt)` records `(target.pos - last.pos)/dt` and Euler-delta angular velocity **of the raw attach target pose before easing/smoothing**, so follow-smoothing never dampens the throw.
- `GetSmoothedVelocityValue`: walks back from newest, weight = `curve.Evaluate(1 - age/duration)`, stops after `duration`; result × 1.5 scale. Detach happens at end of frame after `Drop`; `Detach()` clamps velocity (unless an `IXRAimAssist` is present, which is assumed to handle it) and writes `linearVelocity`/`angularVelocity`.
- `OnTeleported` rotates all buffered velocity samples by the teleport delta so a teleport mid-throw does not inject energy.
- `IXRAimAssist` hook: `GetAssistedVelocity(position, velocity, gravity)`; implementation `XRGazeAssistance` (§4).

### 1.4 Meta Interaction SDK (v65+) — RANSAC throw (API reference, source not public)
- `Oculus.Interaction.Throw.RANSACVelocity(samplesCount = 10, samplesDeadZone = 2, minHighConfidenceSamples = 2)`: "rolling sample buffer from which to seek consensus"; **`samplesDeadZone` = number of most-recent samples excluded** ("to avoid late/noisy release timing"). Underlying `RandomSampleConsensus<TModel>(maxDataPoints = 10, exclusionZone = 2)` generates a model from **pairs of samples** (`GenerateModel(i,j)`) and scores each against all models (`EvaluateModelScore`), returning the best-agreeing pair-velocity — a robust median-like estimate rather than a mean. `MaxSyntheticSpeed` caps speed of synthetic poses used to fill tracking gaps (`IHand.IsHighConfidence == false`). `Process(pose, time, isHighConfidence)` must be fed every frame; `GetVelocities(out velocity, out torque)`. Sources: [RANSACVelocity v78](https://developers.meta.com/horizon/reference/interaction/v78/class_oculus_interaction_throw_r_a_n_s_a_c_velocity/), [RandomSampleConsensus v72](https://developers.meta.com/horizon/reference/interaction/v72/class_oculus_interaction_random_sample_consensus).
- `ThrowWhenUnselected(Rigidbody, IPointable)` "tracks the movement of a rigidbody while it is selected … applies a throw velocity when it becomes fully unselected", event `WhenThrown(velocity, torque)` ([v207 ref](https://developers.meta.com/vr/reference/interaction/v207/class_oculus_interaction_throw_when_unselected)).
- Pre-v65 `StandardVelocityCalculator` exposed the ingredients Meta considered important: `TrendVelocityInfluence`, `TangentialVelocityInfluence` (with `AxisOfRotation`, `AxisOfRotationOrigin`, `CenterOfMassToObject` — the lever arm), `InstantVelocityInfluence`, `ExternalVelocityInfluence`, `StepBackTime`, `MaxPercentZeroSamplesTrendVeloc`, `BufferingParams{BufferLengthSeconds, SampleFrequency}` ([v69 ref](https://developers.meta.com/horizon/reference/unity/v69/class_oculus_interaction_throw_standard_velocity_calculator)).
- New `ThrowPhysicsProfile`/`ThrowTuner`: local-space `VelocityScale`, `VelocityAdd`, `MaxSpeed`; `SpinScale`, `SpinAdd`, `MaxSpin`; `AlignForwardOnce`, `KeepForwardToVelocity`, `ForwardLerpSpeed` (darts/spears/knives); `GravityScale` 0–4, `LocalConstantForce`, `LocalVelocityDamping`; body "flipping to dynamic one physics tick after release" ([Meta docs](https://developers.meta.com/horizon/documentation/unity/unity-isdk-throwing-objects/)).

### 1.5 Meta "First Steps" hand-tracking throw (Meta blog) — the most detailed published numbers
- Buffer hand transforms+velocities for **1 s**; on release **step back ~40 ms (~3 frames)** to offset tracking latency.
- High confidence (continuous data for previous 80 ms): use velocity from 40 ms earlier.
- Low confidence: use buffered velocity if |v| > **0.5 m/s** and within 180° of head-forward.
- Very low confidence: direction = 60 % (last-tracked→current) + 40 % head-forward, magnitude = 0.4 × first vector.
- Drop only after **75 ms** of continuous un-pinch; wait 15 ms after tracking regained; separate grab/drop thresholds; evaluate candidate throw vectors over the past second with recency weighting (fixes "dead drops" where objects fall straight down). Source: [Adding Hand Tracking to First Steps](https://developers.meta.com/horizon/blog/adding-hand-tracking-to-first-steps/).

### 1.6 VRTK 3.2.1 / Zinnia / Godot XR Tools / OpenXR
- VRTK3 `VRTK_BaseGrabAttach.ThrowReleasedObject`: raw runtime controller velocity × `InteractGrab.throwMultiplier (1)` × `BaseGrabAttach.throwMultiplier (1)`; angular copied unscaled; `throwVelocityWithAttachDistance` uses `rigidbody.GetPointVelocity(center + (center - controller))` — a crude lever-arm boost.
- Zinnia `AverageVelocityEstimatorProcess`: `velocityAverageFrames = 5`, `angularVelocityAverageFrames = 10` (same algorithm as Valve's estimator); `XRNodeVelocityEstimator` uses `XRNodeState.TryGetVelocity` (runtime velocity).
- Godot XR Tools `function_pickup.gd`: `velocity_samples = 5`, `impulse_factor = 1.0`; `XRToolsVelocityAverager` is **time-weighted** (Σdistance / Σdt) — the correct way to average variable-dt samples.
- OpenXR: `xrLocateSpace` returns `XrSpaceVelocity` (linear m/s, angular rad/s, validity bits) for the requested time; SteamVR additionally exposes history/prediction via `GetPoseActionDataRelativeToNow(secondsFromNow)` (negative = past), which is what Valve's `-0.011` uses.

### 1.7 Research numbers worth designing against
- **FauxThrow** (Yamac & O'Sullivan 2022): release-timing errors of **±10 ms are not noticed; ±20 ms and above are detected**; perceived wrongness correlates with **angular deviation of the trajectory (r≈0.8–0.9)**, not speed; most landing errors are **short** throws ([arXiv 2208.02166](https://ar5iv.labs.arxiv.org/html/2208.02166)).
- **GI'24 "Towards Better Throwing"** (UCF): controller-hold release most preferred (53 %), controller-press next; automatic distance-threshold release less preferred even when more accurate; 5-frame finite-difference velocity for controllers ([pdf](https://www.eecs.ucf.edu/~jjl/pubs/gi24-16final.pdf)).
- **Jeong/Stuerzlinger/Jeong TVCG**: with Meta ISDK defaults, endpoints are biased **left and downward, downward bias grows with distance**; vertical spread > horizontal; 67 % hit rate falling to 42 % at 3 m ([pdf](https://vvise.iat.sfu.ca/user/data/papers/throwmodel.pdf)).
- **UCL/TCD release detection**: wrist **rotation** is the single best real-time release predictor; their real-time system used a 9-frame average velocity ([poster](https://discovery-pp.ucl.ac.uk/10129945/1/VR2021___Throw_Detection__Poster__IEEE_.pdf)).

## 2. Release timing
- Binary release is the root problem (u/Onihikage: "we throw with our fingers, but the controller is in our palm … a binary difference"). Fixes used in shipping code: velocity from **before** release (Valve −11 ms; Meta −40 ms; ISDK dead-zone of 2 samples), **peak-window** averaging (Valve/Alyx: 10-frame window, 3 around peak), **robust consensus** (ISDK RANSAC over 10 samples excluding 2 newest).
- Analog release: Rescuties (Charlie Deck) released when trigger pressure eased **20 % below its peak since pickup**, with grab threshold set high enough to leave headroom; noted Vive trigger jitter and the ~80 %→click discontinuity ([Game Developer](https://www.gamedeveloper.com/design/why-throwing-in-vr-sucks-and-how-to-make-it-better)). Your 25 %-below-peak + backdating is the same family; Contractors' v0.63.0 note shows Index analog grip needed explicit tuning.
- Grip vs trigger: Pavlov devs moved *away* from grip release on Vive because wand grips caused controllers to be thrown; Index/Touch grips are fine. Offer both.
- Hand tracking adds 75 ms debounce; controllers should not.

## 3. Lever arm / centre of mass / spin
- Rescuties: measure velocity at the **physical controller's centre of mass** (calibrated by eye), not the virtual object; attaching the object 10–30 cm from the hand turns the hand into a "catapult"/"little spoon" where wrist flick dominates.
- VRTK's `throwVelocityWithAttachDistance` and ISDK's `TangentialVelocityInfluence`/`CenterOfMassToObject` are the explicit v = v_hand + ω × r terms. Rule: compute v at the **object's CoM** from hand velocity + ω×r with r = CoM − tracked-origin, but clamp |ω×r| (e.g. ≤ 50 % of |v_hand|) because ω is the noisiest signal.
- Spin: SteamVR averages ω over 11 frames vs 5 for v (ω is noisier); XRI uses Euler deltas; ISDK ThrowTuner caps `MaxSpin` and offers `KeepForwardToVelocity` for knives (align blade to velocity instead of trusting measured spin). Contractors v0.93.0 made the knife "revolve in the air" as a visual, which suggests scripted rotation rather than measured spin.

## 4. Assist designs
- **XRI XRGazeAssistance** (`Runtime/Interaction/Gaze/XRGazeAssistance.cs`): defaults `aimAssistRequiredAngle = 30°`, `aimAssistRequiredSpeed = 0.25 m/s`, `aimAssistPercent = 0.8`, `aimAssistMaxSpeedPercent = 10`. Algorithm: target = gaze ray end point; if angle(v, toTarget) > 30° → untouched; solve 2D ballistic for a **45° parabolic solution** `vx = sqrt(0.5 g d² /(d − Δy))` and a **low solution** (`sqrt(0.5 g d² / −Δy)` if target lower, else double horizontal speed); choose the one whose speed is closer to the thrown speed, with low-arc preferred (×0.25 penalty) when `velocity.y ≤ 0`; cap to `10 × speed`; final = `Slerp(dir, assistDir, 0.8) * lerp(speed, assistSpeed, 0.8)`.
- **Ancient Dungeon**: uses head position/gaze to correct direction *and speed*; widely cited as the best-feeling knife throw; makes release timing forgiving (u/Onihikage).
- **Alyx gravity gloves**: steering impulses in flight toward the hand (the same trick works toward a target).
- **Contractors Showdown**: full arc snap, community split (see §0). **Forefront**: range dial, disliked as unnatural. **RE4 VR**: offers both modes as a user option — the safest pattern.
- Tolerance heuristics from the data: correct **direction** generously (angular error is what people perceive, FauxThrow) but correct **speed** conservatively and never *below* the physical speed (short throws are the universal complaint).

## 5. Trajectory previews
- Hold-to-aim previews shipped in RE4 VR Mode (Type B) and Hitman 3 VR (left-trigger "throw mode", off-hand shapes arc). Teleport arcs are the common rendering precedent: dotted/segmented parabola sampled every ~20–30 ms of flight, terminated at first collision, with a landing disc and a colour change for valid/invalid.
- Arc input: RE4 uses the holding hand's aim; Hitman uses the off hand; XRI gaze-assist uses the gaze hit as the *target* and solves speed. For a fixed-speed arc, direction = holding hand forward (tilted so a level hand ≈ 30–40° launch), speed = per-throwable constant (optionally 2 bands: soft/hard from current hand speed).
- Showdown reception shows that an always-available snapped arc must be gated (explicit gesture/input) and balanced.

## 6. Haptics (Valve reference values)
- Longbow draw: pulse `RemapNumber(draw, 0, 0.5 m, 100 → 500 µs)` every 1 cm of draw on both hands; 400 µs at full draw; nock settle 500 µs.
- Arrow release (ArrowHand.cs): on the **other** hand, 1500 → 800 → 500 → 300 µs at 50 ms spacing (decaying "twang").
- Alyx: subtle haptic when an object enters the catch range. Meta First Steps: grab/drop *audio* reduced false grab attempts.
- SteamVR `Hand.TriggerHapticPulse(ushort µs)` / `(duration, frequency, amplitude)`.

## 7. Failure modes and fixes
| Symptom | Cause | Fix used in the wild |
|---|---|---|
| Object drops straight down / at feet | late release, velocity sampled after deceleration | sample before release (−11…−40 ms), peak-window, RANSAC dead-zone, candidate vectors from last 1 s (Meta) |
| Backwards/sideways throws | wind-up frames mixed into average; ω×r with long attach offset | window ≤ 0.25 s weighted to recent (XRI), peak-centred window (Valve), clamp lever-arm term, measure at controller CoM |
| Objects stick to hand for frames | debounce/occlusion (hands), late detach at end of frame | controllers: no debounce; detach at end-of-frame but use *backdated* pose; ISDK flips dynamic one physics tick after release |
| Under-throws / "underwater" feel | plain moving-average over whole buffer | scale 1.1–1.5× (Valve 1.1, XRI 1.5), peak window, drop-vs-throw curve |
| Wild spin | noisy ω | longer ω window (11 vs 5 frames), `maxAngularVelocity 50`, `MaxSpin`, align-to-velocity for blades |
| Teleport mid-throw adds energy | buffer in world space | rotate buffered samples by teleport delta (XRI `OnTeleported`) |
| Thrown through walls | hand inside geometry | reject release if object overlaps static geometry; spawn at last valid pose (Contractors bug report) |

---

## Recommendations for a hybrid physical throw + off-hand arc (Contractors-style)

Keep the existing core (analog-grip ease-25 % release with backdating, LSQ velocity over last 5 samples/150 ms, 1.5 m/s + 0.15 m deadzone, gaze+cone auto-aim). Add:

1. **Velocity estimator upgrade (both modes).** Keep the LSQ fit but feed it from a 30-sample history and take the fit over the window **centred on the peak-speed sample within the last 10 samples (Valve/Alyx), excluding the 2 newest samples (ISDK dead-zone)**. Use time-weighted deltas (Godot). Compute v at the object CoM: `v = v_hand + clamp(ω × r, 0.5·|v_hand|)`. Scale 1.15× (between Valve 1.1 and XRI 1.5) only when |v| > 2.5 m/s via an ease-in curve (Valve's drop/toss/throw curve: 0.1→1.0).
2. **Arc activation (explicit, no hold-to-aim on the throwing hand).** While a throwable is held: show the arc when the **free hand is raised above shoulder height within 35° of head-forward and held still (<0.3 m/s) for ≥120 ms**, *or* when the free hand's trigger is held. Hide 150 ms after the condition ends. Debounce avoids flicker during a wind-up (the free hand often rises naturally; the stillness test separates "aiming" from "throwing").
3. **Arc computation.** Launch origin = object CoM. Direction = holding hand's forward rotated **35° upward** about the hand's right axis (so a level hand yields a lob), smoothed with a 10 Hz one-euro/EMA on direction only. Speed = per-throwable constant (grenade/bomb ≈ 10–12 m/s giving ~12–15 m range; kunai ≈ 18 m/s, flat 12° tilt instead of 35°). Optional 2-band speed: if current hand speed > 3 m/s during the last 150 ms, use "hard" constant (×1.3). Simulate with the same gravity/drag the projectile uses, step 25 ms, stop on first hit (max 3 s), render 1 dot per step fading with distance, plus a 0.5 m landing disc tinted by validity (red if hit is a wall/enemy-blocked, green if ground). Snap the landing disc to the gaze/cone auto-aim target when the arc end is within 1.5 m of it (reuse the 45° gaze cone), and draw the solved arc through the target.
4. **Release while arc is shown.** Still require a physical throw: |v_phys| ≥ 1.5 m/s and travel ≥ 0.15 m (existing deadzone) **and** `dot(v_phys_dir, arcDir) > cos(60°)` (don't fire the arc on a backwards flick). If satisfied: **replace** the velocity with the arc launch velocity (direction and speed exactly as previewed — players judge "what I saw is what I got" harder than they judge speed), set spin = scripted tumble (grenade) or `KeepForwardToVelocity` (kunai). If the gate fails: fall back to the physical throw (with auto-aim) so a half-hearted flick becomes a short toss, not a snapped 15 m throw. Don't blend direction (a blended arc is visibly "wrong" in the FauxThrow sense); the only allowed blend is speed when 2-band mode is on.
5. **Release without arc.** Existing physical path; apply the XRI-style gaze assist math for *direction* up to your 20° cap, and allow speed assist only upward (≤ +25 %) toward the ballistic solution to the gazed target — never slower.
6. **Timing & latency.** Use the backdated release pose for both velocity and launch origin; detach at end of frame but place the object at the backdated pose + v·Δt so it doesn't "stick". Apply velocity on the next physics tick with interpolation disabled during the hold.
7. **Haptics.** Arc appears: 60 µs tick on the free hand; landing marker snaps to a target: 120 µs; release: 300 µs on throwing hand; pin pull/arm: 500 µs on both; impact/explosion: 1500→300 µs decay over 200 ms on both hands (Valve's arrow pattern).
8. **Options.** Arc mode: *Off / Free-hand gesture / Free-hand trigger / Always*; Throw assist strength 0–100 % (maps to direction cap 0–20° and speed assist 0–25 %); Release input: grip (default) / trigger. Balance like Showdown's critics asked: longer fuse and reduced blast when the arc is on is a cheap lever if testers find snapped throws too strong.

**Sources used (web):** Valve commentary ([Combine OverWiki](https://combineoverwiki.net/wiki/Developer_commentary/Half-Life:_Alyx)); Meta ISDK API refs ([RANSACVelocity](https://developers.meta.com/horizon/reference/interaction/v78/class_oculus_interaction_throw_r_a_n_s_a_c_velocity/), [RandomSampleConsensus](https://developers.meta.com/horizon/reference/interaction/v72/class_oculus_interaction_random_sample_consensus), [ThrowWhenUnselected](https://developers.meta.com/vr/reference/interaction/v207/class_oculus_interaction_throw_when_unselected), [StandardVelocityCalculator](https://developers.meta.com/horizon/reference/unity/v69/class_oculus_interaction_throw_standard_velocity_calculator), [ThrowTuner docs](https://developers.meta.com/horizon/documentation/unity/unity-isdk-throwing-objects/), [ISDK physics](https://prod.developers.meta.com/horizon/documentation/unity/unity-isdk-using-with-physics)); [Meta First Steps hand-tracking blog](https://developers.meta.com/horizon/blog/adding-hand-tracking-to-first-steps/); [Game Developer: Why throwing in VR sucks](https://www.gamedeveloper.com/design/why-throwing-in-vr-sucks-and-how-to-make-it-better); research ([FauxThrow](https://ar5iv.labs.arxiv.org/html/2208.02166), [GI'24](https://www.eecs.ucf.edu/~jjl/pubs/gi24-16final.pdf), [TVCG throw model](https://vvise.iat.sfu.ca/user/data/papers/throwmodel.pdf), [UCL release detection](https://discovery-pp.ucl.ac.uk/10129945/1/VR2021___Throw_Detection__Poster__IEEE_.pdf)); Contractors ([Showdown grenade thread](https://steamcommunity.com/app/2719160/discussions/0/594014716278392290/), [patch 0.93.0](https://steamdb.info/patchnotes/9433477), [Steam news ≤2020](https://store.steampowered.com/news/posts/?appids=963930&appgroupname=Contractors+VR&enddate=1592298091), [Steam news 2022–23](https://store.steampowered.com/news/posts/?feed=steam_community_announcements&appids=963930&appgroupname=Contractors+VR&enddate=1691072646), [wall exploit](https://steamcommunity.com/app/963930/discussions/0/3104641787516114873/)); RE4 VR ([seekingtech](https://seekingtech.com/how-to-change-the-throwing-controls-in-resident-evil-4-remake-vr), [guide](https://gamertagmythras.com/blog/resident-evil-4/resident-evil-4-remake-vr-mode-guide)); Hitman 3 VR ([guide](https://gameplay.tips/guides/hitman-3-vr-basics.html), [reddit](https://pol1.lr.ggtyler.dev/r/virtualreality/comments/s8m0vx/hitman_3_vr_good_and_bad)); Forefront ([BetaHub](https://app.betahub.io/projects/pr-7682550116/issues/133)); Pavlov ([Steam](https://steamcommunity.com/app/555160/discussions/0/3307213006845757086)); community threads ([r/virtualreality 1](https://lr.eu.psf.lt/r/virtualreality/comments/19e1m3q/throwing_in_vr/kjb2pzx/?context=3), [2](https://lr.eu.psf.lt/r/virtualreality/comments/19e1m3q/throwing_in_vr/kjgfc9f/?context=3), [r/VRGaming](https://lr.in.psf.lt/r/VRGaming/comments/wskp69/vr_throwing_is_a_key_part_of_our_game_but_it/il2aby4/?context=3)); Rec Room ([tips](https://www.briankoponen.com/rec-room-paintball-tips/)).

**Gaps to flag to the owner:** the exact Contractors arc trigger/launch-speed/snap rules are not documented anywhere I could reach (Steam patch notes, Steam/Reddit threads, press); confirming them needs an in-headset check or the Caveman Discord. H3VR "throw velocity multiplier", Blade & Sorcery throw assist, Boneworks/Bonelab, Walkabout, AC Nexus, Horizon COTM, Arkham Shadow and AW2 yielded no verifiable written detail on their throw internals and are therefore not asserted above.