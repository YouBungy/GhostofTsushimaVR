# Implementation brief: wiping the blade on the forearm (chiburi) and the IRL bow

Written 2026-10-29 by the second Claude thread for the implementing thread. Sources: the game's string table
(`re/out/strings.tsv.gz`), `sword.h` (the sheath rail - the template for the wipe), `fbik.h` / the wrist-HUD forearm estimate,
`vrinput.h` (head gestures, the touchpad-swipe emulation), BUGLOG (0.18.2 touchpad substitute, 0.18.25 pose snapshots, 0.22.29
`sword_stow_block`), the playbook (HAND-013/017, INPUT-012, ch02), and the flat mechanics online (§7). Tags: `[GAME]`,
`[CODE]`, `[LOG]`, `[REF]`, `[OPEN]`.

**Owner's spec.** (1) Raise the left arm, lay the blade in the crook between bicep and forearm, pull it through tip-first
along its own axis - on rails, like sheathing - and the blood wipes off as it passes; the rail lets go if the left arm
moves off or the blade is fully through. (2) Out of combat only: controllers at the sides + the headset bows -> the game's
bow and its reactions, with no animation on Jin's body.

---

## 0. What the game has `[GAME]`

| Need | Strings | Meaning |
|---|---|---|
| The inputs | `u_action_cleansword`, `u_action_bowgesture`, `u_action_guidingwind`, `u_action_playflute` | the four touchpad swipes are four distinct input actions. On PS: swipe **right** = clean the sword (and it sheathes it), swipe **down** = bow, up = guiding wind, left = flute `[REF gfinity]`. On the PC port a swipe is "hold D-pad right + move the right stick" `[REF gamepressure]` - the mod already emulates this for the guiding wind (BUGLOG 0.18.2) `[LOG]` |
| Blood on the blade | `IS_BLOODY`, `SET_BLOOD_LEVEL`, `ADD_BLOOD`, `TRIGGER_WEAPON_BLOOD` / `OnTriggerWeaponBlood`, `SET_WEAPON_BLOOD_PSYS`, `DynamicBlood`, `TexDynamicBloodMask`, `DYNAMIC_BLOOD_SOAK_MAX`, `DYNAMIC_BLOOD_DARKENING`, **`MASKED_WIPE` / `SET_MASKED_WIPE` / `MaskedWipe`**, `CleanSword`, `KatanaStabClean`, `TantoStabClean`, `PUSH/POP_DISABLE_CLEAN_GRIME` | the blade's blood is a scalar level plus a dynamic mask texture, and the cleaning flourish drives a **masked wipe** - a parameter the animation sweeps along the blade. That is exactly the handle a hand-driven wipe wants |
| The bow's reactions | `GreetHeroBow`, `RespectfulBow`, `AnimalReactToHeroBow` | NPC / animal reactions are their own actions, triggered by the hero's bow (through the arbiter / AI, not by Jin's pose) |

## 1. Part A - the blade wipe

### 1.1 The rail (reuse `sword.h`'s shape) `[CODE sword.h L1-40]`
The sheath rail is: a mouth point + an outward axis; the blade is slid along the axis by hand travel with a gain; a
tip near the mouth, lined up, enters the rail; pulling out past a threshold frees it; letting go slides it home. The
wipe is the same machine with the **crook of the left arm** as the mouth and the **blade's own axis** as the rail:

- **Crook point** C: the left elbow. The mod already estimates the forearm for the wrist HUD ("elbow from the headset
  - the wrist's own turns never move it", host 0.15.5) and the FBIK solves a real elbow (`fbik.h`, the elbow pole) -
  use the FBIK elbow of the LEFT arm, moved `wipe_crook_cm` (4) toward the hand along the forearm and `wipe_crook_in_cm`
  (3) toward the chest (the inside of the elbow). Log it, draw it in the simulator.
- **Arm pose gate:** the left forearm roughly level or upward (controller pointing within `wipe_arm_deg` (45) of
  horizontal), the elbow bent (hand-to-shoulder distance < 0.8 of the arm length), the hand above the hip. Not a fist
  requirement - the owner wants a "stick the blade in and pull" motion, the grip can be open or closed.
- **Entry (INPUT-012's state-at-acquisition term): the TIP first.** The rail engages only when the blade tip comes
  within `wipe_enter_cm` (6) of C **and** the blade axis crosses the forearm (angle between blade and forearm >
  `wipe_cross_deg` (50)) **and** the tip is on the far side of the crook from the guard, i.e. the blade has not been
  laid in from the middle. A blade already lying across the arm from the side never engages - the owner's "must begin
  with the tip sliding through".
- **On rails:** engaged, the katana's drawn pose is constrained so C stays on the blade axis: the blade's lateral
  offset from C is removed (position only, the blade's direction stays the hand's), and the progress `p` = distance
  from the tip to C along the blade, 0 at entry. The right hand drives `p` directly (no gain needed: the blade is 72 cm,
  `bladeCm` in `sword::Cfg`, a comfortable pull); clamp `p` to [0, bladeCm].
- **Release:** (a) `p >= bladeCm` = **fully through: the wipe is complete** (a soft thump, the blood gone); (b) the
  crook leaves the blade axis by more than `wipe_leave_cm` (10) or the arm-pose gate fails for 150 ms = **slipped off**
  (what has been wiped stays wiped, the rest stays bloody); (c) the right grip opens = the katana is dropped home as
  the sheath rail does today (let-go behaviour unchanged). Hysteresis on every threshold (enter 6 / leave 10 cm).
- **Rumble:** a scraping ripple proportional to pull speed in the right hand, a faint one in the left (the sheath draw
  already does "a slight rumble while the blade comes out").
- **No conflict with the sheath:** the sheath mouth is at the left HIP, the crook is at chest height with the elbow
  bent; both rails test the tip, the nearer mouth wins, logged when both are in range.

### 1.2 Wiping the blood (two routes; build the first, keep the second as the fallback)
1. **Drive the game's own masked wipe.** Xref `SET_MASKED_WIPE` / `MASKED_WIPE` and `SET_BLOOD_LEVEL` to their natives
   (script natives take the weapon / entity + a float - same shape as the stat and gadget natives the mod has called);
   during the rail set the wipe mask position = `p / bladeCm` each tick, and at completion `SET_BLOOD_LEVEL 0`. If the
   mask is the flourish's own progressive clean, the blood disappears along the blade in lockstep with your pull - the
   best possible result. Static RE first: who writes the mask (the clean-sword action's event executor, kind by
   `MaskedWipe`), its range (0..1 along the blade, or texels), and whether it persists outside the action.
2. **Fallback: trigger the game's clean-sword input at completion** (`u_action_cleansword`: hold D-pad right + right
   stick right on the virtual pad) with the arms yours (`mythic_game_arms`-style 0) and the body follow off for the
   action's length. **Caveat:** on flat this action also sheathes the game's sword `[REF gfinity: "the only way you can
   put away the weapon manually"]`; the mod keeps the game's sword drawn while the VR katana is out (`sword_stow_block`,
   0.22.29) and treats the game's own draw / sheathe as a toggle, so after the flourish the game's sword state must be
   re-drawn silently (the existing draw toggle, hidden, muted - the 0.19.91 rules) or the mod ends up with the game
   sheathed and the VR blade in hand. Route 1 avoids all of this.
- Either way: `IS_BLOODY` (or the blood level) gates the gesture's feedback - a clean blade still rides the rail (it is
  a nice motion) but gives no scrape and no "wiped" event.

## 2. Part B - the bow

### 2.1 Detecting a real bow (not a crouch, not looking at the feet)
Inputs the mod already has: the headset pose, both controller poses, the body yaw, the physical-crouch rule (the
design doc's "past a certain height threshold ... considered crouching"), `in combat` (a living hostile within
`sword_combat_grab_m` 15 m - the fight-grab rule; or the game's threat state `COMBAT_THREAT_DISTANCE_ACTIVE`),
the katana state, flat-context flags.

A bow is a **pitch** of the head with a **forward** translation, hands **at the sides**, held, out of combat:
- **Hands at the sides:** both controllers below the head by > 0.45 m, within 0.25 m of the body's side planes
  (left/right of the body yaw), within 0.2 m of each other's height, and roughly still (< 0.3 m/s) for the whole dwell.
  (Hands at the sides = not holding anything: katana sheathed, no bow/gadget in hand.)
- **The head:** pitch down past `bow_pitch_deg` (25) **and** the headset moved forward along the body's forward by
  > `bow_fwd_cm` (10) relative to its standing position, **and** dropped by less than `crouch_cm` (the crouch rule's
  threshold) - a crouch drops without forward travel, looking at the feet pitches without travel, a bow does both.
- **Dwell and hysteresis:** the pose must hold for `bow_dwell_ms` (500); it releases when the pitch comes back under
  15 deg; one trigger per bow (no retrigger until the head is back up for 1 s). Standing position = a slow-tracked
  reference (the recentre / `fp_roomscale` head reference the mod keeps).
- **Gates:** out of combat, not riding, not in a standoff / cinematic / flat context, not crouched by the button, the
  katana sheathed, the bow/gadget not in hand, and the game not already in an animation window (climbing, flute).
- Log `BOW GESTURE: pitch 31 deg, forward 14 cm, hands at sides 620 ms -> sent` / `refused (in combat / crouched / ...)`.
  INPUT-012: a static pose that happens to satisfy the end state must not fire - the forward travel from the standing
  reference is the acquisition term.

### 2.2 Triggering the game's bow without Jin's animation
- Send `u_action_bowgesture` through the pad: hold D-pad right + right stick **down** for one swipe (the guiding wind
  does the same with "up" today `[LOG 0.18.2]`). The game plays its bow action: the NPC / animal reactions
  (`GreetHeroBow`, `AnimalReactToHeroBow`, `RespectfulBow`) come from that action's logic, not from Jin's joints.
- **Keep Jin's body still:** for the action's duration keep the mod's own pose authority - arms by the FBIK (as during
  mythic moves with `mythic_game_arms 0`), the torso/head by the headset as always; where the bow clip would bend the
  spine under the headset, put the pre-bow spine / hips back each frame (the 0.18.25 `snapTake` / `snapRestore`
  mechanism that restores the game's pose in frozen frames, applied to the spine chain only). Your real bow is the
  animation; Jin's hidden body just stays upright under your head.
- Verify in flat first (R2) that the reactions fire even when the bow clip's pose is overridden - they should: the
  reaction is an AI / arbiter response to the hero's action, and action events live on the clip's timeline, not its
  pose (the same reason the mod's particle/sound events fire from actions whose poses it overrides, BUGLOG 0.19.90).
- A short haptic nod (both hands, 0.2) when the bow is sent, so the owner knows it registered without a HUD.

## 3. Decision cores (pure, self-tested, as `sword.h` / `bow.h`)

```
namespace wipe { struct Cfg { float enterCm = 6, leaveCm = 10, crossDeg = 50, armDeg = 45, crookCm = 4, crookInCm = 3; int gateMs = 150; };
  struct In { float tip[3], guard[3], crook[3], foreDir[3]; bool armPose, rightGrip, bloody; float bladeCm, dt; };
  struct Out { bool onRail, entered, done, slipped; float p; float railPos[3]; float scrape; const char *ev; };
  struct Sys { int st; float p; u64 gateFail; void step(const In &, const Cfg &, Out &); }; }
namespace bowg { struct Cfg { float pitchDeg = 25, releaseDeg = 15, fwdCm = 10, sideM = 0.25f, belowM = 0.45f, stillMps = 0.3f; int dwellMs = 500, rearmMs = 1000; };
  struct In { float head[3], headQ[4], standRef[3], bodyYaw, hand[2][3], handV[2]; bool allowed /* out of combat, sheathed, gameplay */; u64 t; };
  struct Out { bool fire; bool held; const char *why; }; struct Sys { u64 t0, lastFire; bool armed; void step(const In &, const Cfg &, Out &); }; }
```
Tests (each fails with its rule removed): tip-first entry engages, a mid-blade lay-in does not; progress follows the
pull and clamps; leaving the axis past 10 cm slips, 8 cm does not; a full pull completes once; a crouch (down, no
forward) and a look-at-feet (pitch, no forward) never fire the bow; a bow with hands raised does not; a bow fires once
and re-arms only after the head is up; nothing fires in combat.

## 4. Glue
- `vrinput.h` gameplay context: run both cores each tick; the wipe writes the katana's constrained pose through the
  same path the sheath rail uses (sword::S_SHEATHING's positional constraint), the bow writes the pad swipe.
- The blood level / mask natives (§1.2 route 1) in a small `blood::` namespace with fail-closed signature checks, as
  every other game call in the mod.
- `WIPE/s` and `BOW/s` counters; INI keys listed above, `wipe_gesture` / `bow_gesture` master switches.

## 5. Research steps (flat, one session)
- **R1 - the blood state:** with a bloody blade, dump `IS_BLOODY` / blood level before and after the game's clean swipe
  (D-pad right + stick right); xref `SET_MASKED_WIPE` and watch the mask value during the flourish (0 -> 1 along the
  blade? which end is 0?). Decide route 1 vs 2.
- **R2 - the bow's reactions with the pose overridden:** stand near NPCs, send the swipe-down with the spine restore on
  (a near.txt switch), confirm `GreetHeroBow` / animal reactions still happen (log the launches as 0.22.48 does).
- **R3 - the crook:** in the simulator, log the FBIK elbow vs the controller and the wrist-HUD elbow estimate; pick the
  one that is stable when the arm is raised and bent.
- **R4 - the clean action's sheathe side-effect** (only if route 2): what the game's sword state does after the
  flourish with the VR katana still drawn.

## 6. Comfort notes
- The wipe constrains only the blade's lateral position; the hand's direction is never fought, so no "sticky" feel.
- The bow sends nothing visible to the headset; the only motion is yours. Do not play any camera dip.
- Both gestures are refused silently in flat contexts and cinematics; a refusal tick only for the wipe when the arm
  pose is right but the tip entered wrong (so the owner learns the motion), never for the bow.

## 7. Sources
- gfinity, "How to clean your sword" (touchpad swipe right cleans **and** sheathes; PC hotkey): https://www.gfinityesports.com/misc/ghost-of-tsushima-how-to-clean-sword-ps4
- gamepressure, PC sheath / swipe equivalents ("hold the right arrow on the D-pad and then move the right stick"): https://www.gamepressure.com/newsroom/ghost-of-tsushima-pc-sheath-sword-with-keyboard-and-xbox-controll/z06dcc
- Game Informer, the flourishes (bow and blade wipe as touchpad gestures): https://gameinformer.com/2020/07/15/five-little-flourishes-that-help-make-ghost-of-tsushima-great
- Push Square, putting the sword away: https://www.pushsquare.com/guides/ghost-of-tsushima-how-to-put-your-sword-away
- Mod: `sword.h` (rail machine, hysteresis, HAND-013/017), BUGLOG 0.18.2 (touchpad swipe = D-pad right + right stick), 0.18.25
  (pose snapshot / restore), 0.19.90-0.19.92 (action events fire independently of the pose), 0.22.29 (`sword_stow_block`), host 0.15.5
  (forearm / elbow estimate), DESIGN_DOC [GESTURES].
- Playbook: INPUT-012 (state at acquisition, caps, failure), HAND-013 (a holster is a pose, a hand and an accept-list), ch02 (hysteresis on
  grab thresholds, haptic tick on hover), ch01 (the head is the user's).
