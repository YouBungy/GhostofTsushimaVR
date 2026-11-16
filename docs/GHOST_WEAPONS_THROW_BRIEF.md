# Implementation brief: ghost weapons in VR - grab behind the back, physical throw, the Contractors-style arc from the free hand

Written 2026-10-31 by the second Claude thread for the implementing thread. Sources: `throw.h` (the 0.22.57-0.22.60 core: pouch behind the
back, either hand, grip-easing release, regression velocity, gaze + throw-cone assist, `landing[]`), `vrinput.h` L637 ("phase 2: no gadget is ever
offered"), the throwables research (`claude/throwables-r0-r1-r3.md`: quick-fire natives, the selection global `0x1CE2D44`, the arrow class, the
ballistic solve `0x8726F0`, `GET_QUICK_FIRE_TARGET` kinds 0x12 / 0x14 / 0x19, gear holder, hazard with indices 5-7), `flame.h` / `gotvr.cpp` L9541
(the quick-fire slot written directly + RB), `bow.h` (L2 aim / R2 fire, the ranged switch, `bowaim::hAim` AIM_AT_TARGET override), the game's flat
controls (§0), and the VR throwing research in `docs/research/afw-refs/vr_throwing_research.md` (Valve / Alyx, Meta ISDK RANSAC, XRI, Contractors,
RE4 VR, Hitman 3 VR, FauxThrow, GI'24). Tags: `[CODE]` in the mod, `[GAME]` the game's flat behaviour, `[REF]` another game / SDK, `[INF]` inference.

**Owner's spec (final).** Either hand grabs behind the back -> the equipped throwable ghost weapon (kunai excluded; it stays at the right hip). While
held, X and Y do nothing but cycle the ghost weapons (not kunai). Throw = a real throw. **Raise the free hand -> a trajectory indicator appears; you
still throw physically, and the throwable follows the indicated trajectory** (Contractors VR). No trigger-to-throw.

---

## 0. The game's two throw classes `[GAME]` - the design follows this split

| Class | Weapons | Flat input | Aim indicator | What the game does |
|---|---|---|---|---|
| **Quick-throw** (the quick-fire slot, global `0x1CE2D44`) | kunai (18), **sticky bomb**, **smoke bomb** | R2 + D-pad to equip; **R1** throws | none | instant, auto-targeted at the current enemy (sticky "does not require manual aiming"); the smoke bomb lands **at your feet** |
| **Aimed throw** (the ranged weapon in the bow's slot) | **black powder bomb**, **wind chime**, **firecracker** (the chime's upgrade) | L2 + D-pad-left selects "Throw"; L2 + o / square / triangle picks the one; **L2 = aim with the grenade arc, R2 = throw** | **the game's own arc** | ballistic throw to the arc's end point |

So the arc the owner wants already exists in the game for three of the five, on the path the bow machine drives today (`L2` held, `R2` fired, the aim
ray replaced by the weapon's line through `AIM_AT_TARGET`, 0.19.66 / 0.19.69 `[CODE bow.h, bowaim::hAim]`). The two quick-throw gadgets have no
arc in the game; for them the mod draws its own (§4) or, in v1, relies on the core's auto-aim.

## 1. Grab, hold, cycle (core: `throw.h`, mostly there)

- **Grab:** the pouch behind the lower back (`pouchBackM 0.20`, `pouchDownM 0.55`, `pouchGrabM 0.15`) `[CODE]`, either hand that is free (not on the
  katana / sheath / hilt, not holding the bow). Today `ti.gadgetKind = 0` so nothing is offered - feed the **equipped** gadget (§6 R0: the selection
  state) and its stock from the inventory table (`ammo.h` learned the item indices from the game's payment for darts / arrows - do the same for the
  five gadgets; capacity `Jin+0x40D8[item]`). Nothing in stock = no take (the bow's rule). Haptic: the take tick as the kunai's.
- **Held prop:** the kunai taught that the game does not draw an un-launched projectile. Gadgets have **hand props** the game shows during its own
  wind-up (`RHandGadget` / `LHandGadget`, `HoldGadgetLeft` / `Right`, `SET_GADGET_HIDDEN`, `PUSH / POP_GADGET_ANIMATION_WINDOW` strings; the gear
  holder lists 20 items `[claude/throwables R3]`). R1 (§6) finds which gear item appears on which joint during a flat sticky-bomb throw; the mod then
  un-hides that item and poses its joint to the holding hand (the kunai's `throw_kunai_frame` lesson: find the drawn axis once, expose roll / pitch
  offsets with hotkeys). Fallback: no prop (the fingers close on a fist; the throw still works) - ship v1 that way if R1 takes long.
- **Cycle:** while a gadget is held, **X = previous, Y = next** through the unlocked, in-stock ghost weapons except the kunai (smoke -> sticky ->
  black powder -> wind chime / firecracker, wrapping); the bow's X / Y meanings (blowgun / bow switch) are **suppressed while a gadget is held** (they
  only apply with the bow up anyway). Cycling swaps the held prop and gives a short tick; the selection is pushed to the game only at the throw
  (§3), so cycling costs nothing. INI `throw_cycle_buttons` (xy default).
- **Put back:** the hand back in the pouch with the grip open, or a drop (no swing) = back in the pouch, nothing spent (the kunai's rule).

## 2. The physical throw (core; upgrade the estimator) `[REF]`

Keep the release on the grip easing (25 % under its peak, backdated to where the easing began) and the regression velocity - that is the family
Valve, Meta and the research converge on. Upgrades from the research, each small:
1. **Peak-centred window with a dead-zone:** fit the velocity over the samples around the **fastest sample of the last 10**, excluding the **2 newest**
   (Alyx: "the ten frames before release, average the three around the peak"; Meta ISDK RANSAC `samplesDeadZone 2`; Valve's default takes the
   runtime velocity 11 ms before the release). Today's "fastest step in the last 150 ms" fallback becomes the rule.
2. **Time-weighted** deltas (Godot XR Tools' `velocity_averager`), never per-sample means with uneven pose times.
3. **Lever arm:** `v = v_hand + clamp(w x r, 0.5 |v_hand|)` with r = the object's centre to the grip pose (Meta `TangentialVelocityInfluence`); w from
   an 11-sample window (noisier than v: Valve averages w over 11, v over 5).
4. **Scale:** 1.15 x above 2.5 m/s through an ease-in (Valve 1.1, XRI 1.5; Valve's drop / toss / throw curve 0.1 -> 1.0) - never below the measured speed
   (short throws are the universal complaint; FauxThrow: people see angular error, not speed error).
5. **Deadzone** as today (1.5 m/s, 0.15 m) - under it: a drop (put back).
6. **Assist without the arc:** the core's gaze + throw cones (25 / 45 deg, max 20 deg turn) stay; speed assist only **upward** (<= +25 %) toward the
   ballistic solution to the gazed target (XRI `XRGazeAssistance`: 30 deg, 0.25 m/s, 80 % lerp, low-arc preferred).
Tests (pure): the Alyx window picks the peak not the follow-through; dead-zone drops a late slow sample; lever arm clamped; scale curve; drop vs throw.

## 3. The arc from the free hand (the Contractors scheme), and what the throw does with it

**What Contractors verifiably does `[REF]`:** the arc is the default grenade aim in Showdown ("a janky throwing path to show you roughly where the
grenade will go"); free-hand throws still exist ("used mainly to throw around blind corners"); the complaint is that it is *too* reliable, never that
it is wrong. The exact trigger (off hand raised / near the grenade / a button) and whether the launch speed is fixed are **not documented** anywhere
reachable - we define ours:

- **Show the arc** while a gadget is held and the **free hand is raised**: its grip pose above shoulder height (head y - 0.15 m), within 35 deg of
  head-forward horizontally, moving slower than 0.3 m/s, for >= 120 ms; **hide** 150 ms after the condition ends. The stillness test keeps a wind-up
  of the throwing arm (the free hand often rises with it) from flashing the arc; the delay makes it a deliberate gesture. INI `throw_arc_mode`:
  0 off / **1 free hand raised** / 2 free hand's trigger / 3 always.
- **The arc's launch:** origin = the held object's centre; direction = the **holding hand's forward tilted 35 deg up** about the hand's right axis (a
  level hand lobs; point down to shorten), smoothed 10 Hz on direction only; speed = **the gadget's own game speed** (so the preview is what the game
  will fly - the arc class's solve speed and gravity from R0; for the quick class a constant, ~11 m/s / g = 9.81 -> ~12 m). Simulate 25 ms steps, stop at
  the first hit (the room floor / the game's ground height from `landing[]`'s floor; a wall needs the game's depth - v2), max 3 s.
- **Snap to a target:** if the arc's end lands within 1.5 m of the core's assist target (an enemy in the 45 deg gaze cone), the landing marker snaps
  to the enemy and the arc is re-solved through it (the sticky bomb's "stick to an enemy", the black powder's blast on the group).
- **Release while the arc is shown:** a real throw is still required - the core's deadzone (>= 1.5 m/s, >= 0.15 m) **and** the physical direction within
  60 deg of the arc's direction (a backwards flick never fires the arc). Then the throw **takes the arc's launch exactly** (direction and speed as
  previewed - "what I saw is what I got" is judged harder than speed; FauxThrow: blended directions read as wrong). If the gate fails: the physical
  throw with its assist (a half-hearted flick is a short toss, never a snapped 15 m throw). INI `throw_arc_snap` 1.
- **Drawing it:** for the arc class the **game's own indicator** (L2 held while the free hand is up - §4a) - free, correct, and exactly flat's look. For
  the quick class: the host's world-space elements (the `wui` quads: one 0.5 m landing disc plus 12-16 dots along the arc, green on ground / red on a
  wall, published per frame like the health bars; new `GV_WUI` kind "arc") - v2; v1 ships the quick class with auto-aim only.
- **Haptics `[REF Valve]`:** arc appears 60 us tick on the free hand; marker snaps to an enemy 120 us; release 300 us on the throwing hand; impact
  / detonation 1500 -> 300 us over 200 ms on both.

## 4. Game-side execution per class (glue; the kunai's lessons apply)

### 4a. Aimed class (black powder bomb, wind chime, firecracker) - the game's own L2 / R2 path first
- **Select:** on the take, the bow machine's `rangedKind` becomes **THROW** with the chosen gadget (the game's L2 + D-pad-left then L2 + the face
  button - the switch pattern `bow.h` already uses for half / long / blowgun; R0 finds the ranged-selection variable so the mod can set it directly
  and put the bow back when the gadget is put away / thrown). While THROW is selected the bow machine must not draw the bow (no arrow grab, no string).
- **Arc shown (free hand raised):** hold the game's **L2** -> the game draws its arc; override the aim like the bow does (`bowaim::hAim`: the
  camera's ray replaced by the holding hand's launch line; the target descriptor type 2 placed at **our arc's landing point**, so the game's indicator
  and the game's throw agree with what the hand shows). Jin's aim animation: arms yours (`fp::animUntil` not taken; the bow's `bow_hand_hold` pattern
  keeps the prop on your hand).
- **Release (arc or not):** our landing point is final (arc: the arc's end; no arc: `thr::Out::landing` from the physical velocity + assist) -> the
  target descriptor at that point, then **R2** (40 ms) -> the game throws its bomb on the solve to that point, pays, arms the fuse, triggers the AI
  reactions. The game's wind-up delay from R2 to the spawn is R0's number; expect ~0.3-0.5 s as the kunai's. Jin's throw animation: arms yours,
  the game's hand prop hidden at our release (the thrown entity appears from the socket; if it visibly starts away from the hand, the kunai's
  direct-mode spawn-at-hand trick in 4c).
- **Smoke bomb (quick class) thrown by hand:** the game only drops it at your feet (R1). v1: R1 at your release (lands at the feet - still useful: the
  owner's "drop" case). v2: 4c.

### 4b. Quick class (sticky bomb, smoke bomb) - the quick-fire slot + R1
- **Select:** write the kind into `0x1CE2D44` (as `flame.h` does: `*sel = kind; forcePress(RB); restore after`) - the sticky bomb's and the smoke
  bomb's kinds are R0 (R0 saw D-pad right = 20 / 21 "a gadget with 5 in stock", `GET_QUICK_FIRE_TARGET` knows kinds 0x12 / **0x14 (20)** / 0x19 (25);
  21 is the flame). Restore the previous selection after (the kunai gesture must still throw kunai).
- **Target:** the quick-throw auto-targets through `CQuickFireTargetManager` (`this+0x8D0`, `GET_QUICK_FIRE_TARGET 0x8E8600 -> 0xA6A2D0`). Hook the
  manager's target for the duration of our throw: **the enemy the core chose** (sticky), or a world point (black powder has its own path; smoke has
  none). For the sticky bomb thrown at an enemy inside the cones this gives the flat game's behaviour with your aim; thrown at nobody, the game's
  own pick or a refusal (R0: what the quick-throw does with no target - probably throws forward).
- **Release:** R1 (40 ms); the game's wind-up (~0.5 s, the kunai's) then the throw. Arms yours.

### 4c. Direct mode (v2, removes the wind-up; the kunai's 0.22.59 recipe)
Trace each gadget's quick-fire / throw script native by native (the VM call opcode `0x711FE0`, as R5 did for the kunai): its spawn (which template
index - **R4's hazard: indices 5-7 "set off fire and stalled the skinning job" when spawned above Jin** - those are the bombs; spawn only at the hand, at
the release, never in research above Jin), its launch (the arrow path was `AIM_AT_TARGET`'s tail: solve `0x8726F0` + vtable +0x178), the fuse / stick /
smoke natives, and the payment (`Inv_Change 0x8E2250`, item index). Then at your release: spawn at the hand, launch with **our** velocity (the arc's
or the physical one), call the script's own after-launch natives, pay once. Fail closed: any signature mismatch -> 4a / 4b.

## 5. Decision core additions (`throw.h`, pure, self-tested)
```
struct Cfg { ... float arcTiltDeg = 35, arcRaiseM = 0.15, arcConeDeg = 35, arcStillMps = 0.3; int arcOnMs = 120, arcOffMs = 150; float arcGateDeg = 60, snapM = 1.5;
             float peakWindowN = 10, deadZoneN = 2, leverClamp = 0.5, scaleAbove = 2.5, scaleMax = 1.15; int cycleMode = 1; };
struct In  { ... float freeHand[3], freeHandVel; int gadgetList[6], gadgetN, gadgetSel; bool btnX, btnY; float gadgetSpeed, gadgetGravity; };
struct Out { ... bool arcShown; float arcDir[3], arcSpeed, arcEnd[3]; bool arcSnapped; int cycled; bool usedArc; };
```
Tests: the raise gesture (height / cone / stillness / 120 ms on / 150 ms off; a wind-up of the throwing arm does not show it); the arc's end for a level
hand (~12 m) and a dropped hand; the snap within 1.5 m of a cone enemy; the release gate (60 deg; a backwards flick -> physical); the arc's launch
taken exactly; cycling wraps and skips the kunai and empty stocks; X / Y suppressed for the bow while held. Mutations for each.

## 6. Research first (flat + simulator, one session each)
- **R0 - selection and kinds:** the quick-fire kinds of the sticky and smoke bombs (`THRR R0` logs with the wheel); the ranged "Throw" selection variable
  (Jin+0x2618 was "the ranged weapon last aimed" for the blowgun work - the setter the L2 + D-pad-left path writes); the item indices of the five
  gadgets from their payment (`ammo.h`'s learner); the aimed throw's solve speed / gravity (the arc class's template: R4's table had index 6 = 20 m/s,
  gravity 9.8 "lobbed" - likely a bomb); the wind-up time R2 -> spawn and R1 -> spawn; whether `bowaim::hAim`'s AIM_AT_TARGET override fires for the
  thrown bomb (the arc's target).
- **R1 - the hand prop:** during a flat sticky-bomb / black-powder throw, which gear item becomes visible on which joint (`KIDS` + `Ent_SetParent`
  logging, the kunai's method) and the hide / show natives.
- **R2 - the quick-throw target:** hook `GET_QUICK_FIRE_TARGET` / the manager during a sticky throw: what it returns, and whether a written target is
  honoured (the kunai steered its own projectile instead - the sticky bomb's class is different).
- **R3 (v2) - the scripts** for direct mode (4c).

## 7. Order
1. R0 + R1 (a flat session). 2. Core additions + tests (§2, §3, §5; a day). 3. Glue 4a (aimed class with the game's arc, L2 / R2, target override) +
cycling + the pouch wired (a day) - headset test: black powder at a camp, wind chime past a guard. 4. Glue 4b (sticky / smoke via the quick-fire
slot + target hook). 5. The host arc for the quick class (`wui` dots). 6. Direct mode (4c) per gadget after R3.

## 8. For the owner - paste to the main thread
> Read `docs/GHOST_WEAPONS_THROW_BRIEF.md` (research in `docs/research/afw-refs/vr_throwing_research.md`). The game has two throw classes: black
> powder / wind chime / firecracker are the bow-slot "Throw" ranged weapon with the game's own L2 arc and R2 throw - drive them exactly as the bow
> machine drives L2 / R2 with the AIM_AT_TARGET target at our landing point; sticky / smoke are quick-fire (write `0x1CE2D44` + R1, hook the quick-fire
> target to the enemy the core chose). Wire the pouch (gadgetKind / stock from the inventory), X / Y cycle while held (bow switches suppressed), the
> arc shown while the free hand is raised (above the shoulder, within 35 deg of forward, still 120 ms), launch = holding hand's forward tilted 35 deg
> up at the gadget's own speed, release still physical (>= 1.5 m/s, within 60 deg of the arc) and then the arc's launch taken exactly. Upgrade the
> estimator per §2 (peak-centred window, 2-sample dead-zone, lever arm clamp, 1.15x above 2.5 m/s). R0 / R1 first (§6).
