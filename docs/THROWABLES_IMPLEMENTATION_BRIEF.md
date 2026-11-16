# Implementation brief: VR kunai (right hip) and gadget throwing / dropping (left hip)

Written 2026-10-28 by the second Claude thread for the implementing thread. Built on: `mod/src/bow.h` / `bowprop.h` /
`vrinput.h` (the bow is the template - it already solves grab zones, the game's launch hook, in-flight speed and the
"the game shot by itself" case), `gotvr.cpp` `arrow::` / `bowaim::` (L9683-9831), `sword.h` (hip holster rules),
`fingers.h` (hand poses), `docs_extended/DESIGN_DOC.txt` [Gadgets], `docs/INPUT_OWNERSHIP.md`, the game's string table
(`re/out/strings.tsv.gz`), the VR modding playbook (ch02 throwing, HAND-013/017/019, INPUT-012) and the outside
references in §9. Tags: `[CODE]` read in the mod, `[GAME]` the game's own names/behaviour, `[REF]` outside source,
`[OPEN]` not known yet - a research step is given.

**Owner's spec, restated.** Right hand to the right hip + grip, with kunai in stock -> a kunai in that hand; throw it;
a "relatively okay" throw auto-targets the intended enemy (position relative to you + where you look). Left hand to the
left hip + grip -> the currently selected gadget (smoke bomb, sticky bomb, black powder bomb ...) in that hand; throw it
properly, or just drop it.

---

## 0. The design in one paragraph

Reuse the bow's architecture exactly: a **pure, self-tested decision core** (`throw::Sys`, like `bow::Sys`) fed hand poses
and grips, that owns the holster zones, the held state, the release detection and the throw-velocity estimate; and a
**thin game layer** that (a) presses the game's own buttons at the right moments (R1 quick-fire for the kunai; L2 aim +
R2 throw for gadgets; the game's drop/put-away where it exists) and (b) hooks the launch so the projectile starts from
your hand along your throw and homes on the enemy YOU chose - the same `AIM_AT_TARGET` hook the bow uses, with an
**entity** target instead of a point `[CODE bowaim::hAim L9770-9814]`. The game keeps ownership of ammo, cooldowns,
damage, stagger, multi-kunai upgrades, the smoke cloud, the stick, the explosion and all the sounds and particles. The mod
owns only the gesture and the aim.

---

## 1. What the game already has (leads from the string table) `[GAME]`

The exe's string table names the systems; these are the RE entry points (find each by the xref of its string, as the mod
did for the hero-upgrade task table):

| Need | Strings to chase | What they are, most likely |
|---|---|---|
| Quick-fire (kunai) | `CQuickFireTargetManager`, `GET_QUICK_FIRE_TARGET`, `IS_QUICK_FIRE_HIT_POSSIBLE`, `PressQuickFire` / `HoldQuickFire` / `ReleaseQuickFire`, `QuickFireUseTop/Left/Right/Bottom`, `u_action_quickfire`, `FireKunai`, `KunaiMulti`, `KunaiStaggerAmount`, `KunaiCooldown`, `ChainAssassinationKunaiTargets/Range` | the game's quick-fire has its OWN target manager (the auto-aim you get on R1) and a "hit possible" test. Hook `GET_QUICK_FIRE_TARGET`'s native to substitute your chosen enemy, or let the launch hook (§5) override the target |
| Ammo / stock | `CURRENT_QUICK_FIRE_AMMO`, `IS_QUICK_FIRE_AMMO_AVAILABLE`, `PREFERRED_QUICK_FIRE_AMMO`, `HeroQuickFireAmmoChanged`, `KunaiClipSize`, `SmokeBombClipSize`, `SmokeAmmo`, `AmmoSmokeBomb`, `AmmoStickyBomb`, `HeroQuickFireIcon` | script-visible ammo state. `IS_QUICK_FIRE_AMMO_AVAILABLE` is the cleanest "can I grab a kunai" predicate; `HeroQuickFireAmmoChanged` is an event to hook for a count |
| Gadget selection / hands | `CGadgetManager`, `GADGET_FROM_SLOT`, `GET_GADGET_IN_SLOT`, `EQUIPPED_GADGET_KINDS`, `RANGED_GADGET_EQUIPPED`, `SelectKunai` / `SelectSmokeBomb` / `SelectStickyBomb`, `u_action_selectsmokebomb`, `TouchQuickSelectedGadget`, **`RHandGadget` / `LHandGadget`, `HoldGadgetLeft` / `HoldGadgetRight`, `GadgetPeek`** | the gadget manager knows the equipped ranged gadget and has per-hand gadget sockets / hold animations - the in-hand model for the held gadget likely comes from `HoldGadget*` (the game's own "peek" holds the bomb in hand during L2 aim) |
| Throw | `START_THROW`, `SET_THROW`, `THROW_ANIMATION`, `THROW_SOUND`, `ThrowAimArc` / `ThrowAimArcNew`, `REGISTER_THROW_AIM_SPLASH`, `RangedThrow`, `SmokeThrow`, `ThrowToolAimed`, `ToolThrow` | the L2/R2 throw path and its arc preview; `REGISTER_THROW_AIM_SPLASH` is the landing marker |
| Drop | `DROP_GADGET`, `DroppedGadget`, `OnGadgetDropped`, `DROP_GADGETS_IN_GROUP` | a real drop verb exists in the engine (used when Jin is knocked down?) - candidate for the owner's "just drop it" |
| Animation window | `IS_IN_GADGET_ANIMATION_WINDOW`, `PUSH/POP_GADGET_ANIMATION_WINDOW`, `FIND_GADGET_FROM_ANIMATION` | the game gates gadget use on animation windows; VR has no attack animation, so expect to bypass or satisfy this (same class of problem as the enemy-guard check that only runs when Jin's attack ANIMATION starts, BUGLOG 0.22.42) |

Pad semantics on the PC port `[REF HyperX / Fextralife]`: **R1 = quick-fire ghost weapon** (kunai: "left stick to aim +
R1 to throw"), **hold R2 + D-pad = select ghost weapon**, **L2 = aim**, **R2 = throw / fire**. The mod's virtual pad
already drives all of these (`vrinput.h`: the bow holds L2 for aim and R2 for the draw) `[CODE]`.

---

## 2. Holsters: where the hands grab

Follow `sword.h`'s rules (HAND-013: a holster is a pose, a hand and an accept-list; hysteresis on grab/leave x1.75;
haptic tick on hover) `[CODE sword.h L12-17, L24]`.

- **Right hip (kunai, right hand).** Mirror the sheath's hip anchor to the right side: a point on the body frame (the
  mod's body / hip yaw, not the headset - the sheath already lives there), ~12 cm radius, grab with the right grip. The
  design doc said "kunai on the wrist / inner forearm" `[CODE DESIGN_DOC L84, mod/README L970]`; the owner now says right
  hip. Keep the anchor a config (`kunai_holster = hip|forearm`) so both are one INI line.
- **Left hip (gadgets, left hand). CONFLICT to resolve first:** the left grip at the left hip is already **the sheath
  hold** (`Left grip: hold the sheath`, README controls; `sword::Cfg` grab zone at the sheath mouth). Resolution that
  keeps both: the sheath hold is only *meaningful* while the right hand is on the hilt (draw / sheathe) or the blade is
  drawn; so **left grip at the left hip with the katana sheathed and the right hand NOT on the hilt = gadget grab**, and
  put the gadget pouch 10-12 cm *behind* the sheath mouth so the two zones do not overlap. Log which zone won every time
  both are in range (the sword's "steadies the draw" use is rare enough that the owner can confirm nothing broke).
- Nothing in stock = no state, no rumble, no event (the bow's 0.22.27 rule) `[CODE bow.h L77-79]`. Not allowed in flat
  contexts, cutscenes, on the horse unless the owner wants it (`in.allowed`, as the bow).
- Grab hysteresis: `gripOn 0.6 / gripOff 0.35` as the bow; discoverability tick 0.3 for 20 ms when the hand enters the
  zone with stock available.

---

## 3. Holding: what is in the hand

- **Pose.** `fingers.h` poses fingers per grip kind from the bind pose `[CODE L1-15]`; add two grip kinds: `pinch_blade`
  (kunai: thumb + index/middle pinched, ring/little curled) and `palm_ball` (bomb: all fingers half-curled around a
  6-7 cm sphere). Numbers are a tuning pass, as the katana fist was.
- **Model, phase 1 (ship first):** no mesh - the hand pose alone plus the HUD ammo icon beside the hand (the bow already
  cuts the arrow icon/count out of the HUD and places it beside the bow hand, `world_ui_ammo_rect`, `bow_ammo_side_m`
  `[CODE L13359-13369]`): put the quick-fire icon (`HeroQuickFireIcon` panel) beside the kunai hand, the gadget icon
  beside the gadget hand. This is enough to play-test the throw.
- **Model, phase 2:** the game's own held gadget. Two candidates: (a) **`GadgetPeek` / `HoldGadgetLeft|Right`** - when the
  game aims (L2) it puts the bomb in Jin's hand on the `RHandGadget` / `LHandGadget` socket; pressing and HOLDING L2 while
  the player holds a gadget should make the game spawn/attach the model, and the mod's FBIK already moves the hand
  joint so the socket follows your controller (the katana prop rides the same way). (b) For the kunai, the quick-fire
  animation attaches a `ThrowingDagger` prop for its duration; the mod's `KIDS` child-entity logger `[CODE BUGLOG
  0.19.79/0.19.80]` is the tool to see what appears on which joint during a flat R1 throw. Research step R1 in §8.
- Haptics: 0.45 / 30 ms on take (the arrow's), tension-less; a 0.9 / 60 ms pulse on release in the throwing hand.

---

## 4. Throwing: release detection and velocity (the part the references settle)

All four rules below are established practice; implement them in the decision core and unit-test them with synthetic
hand tracks (a wind-up + flick, a slow carry, a jiggle).

1. **Release on the analog grip EASING, not on the boolean.** Release when the grip value falls **20-30 % below its peak
   since the grab** (Game Developer: "a drop when pressure falls 20 % below that peak ... set experimentally"; playbook
   ch02 / Quake VR UNLEASHED: "release when the analog grip falls 30 % from its peak" because the runtime's boolean
   squeeze "fires late, near full release") `[REF]`. Keep the grab threshold high enough above the release threshold
   that there is headroom (the article's grab-drop jitter warning).
2. **Velocity = a windowed estimate of the hand's recent motion, frozen at the release edge.**
   - Keep a ring of (time, position, orientation) of the controller for the last ~150 ms (the mod already keeps 150 ms
     rings for the blade `[CODE attack / parry]`).
   - Estimate: **linear regression over the last 4-6 samples** (Game Developer: "a simple linear regression through the
     measurements gave us a significantly more reliable result" - better than peak, which inherits noisy direction, and
     better than a moving average, which "feels underwater") `[REF]`; fall back to the **150 ms windowed peak** if the
     regression is degenerate (playbook: "hold the peak ~150 ms so a thrown object inherits the arm's flick";
     FAIL-HAND-055) `[PLAYBOOK]`.
   - Measure the velocity at the **controller's centre of mass / grip pose**, not at the tip of a virtual object held at
     an offset - an offset turns a wrist flick into a catapult (the article's 3 in vs 12 in example) `[REF]`.
   - Compute once at the release edge and freeze it; **backdate** the release to the sample where the easing started,
     and launch from the hand position *at that sample*, not where the follow-through carried it 40-100 ms later
     (playbook ch02 / Quake VR) `[PLAYBOOK]`. The host's pose samples are *predicted* poses - timestamp the ring with
     the sample's display time, not wall time (the same trap Quake VR hit).
3. **A throw needs speed and travel; otherwise it is a drop.** Release speed below `throw_min_mps` (1.5 m/s) OR net travel
   over the last 100 ms below `throw_min_travel_cm` (15) = **drop** (INPUT-012: "add a deadzone so a slow release is just a
   release"; the katana's own jiggle rule `sound_swing_min_travel_cm` is the same idea) `[PLAYBOOK, CODE 0.22.28]`. This
   gives the owner's "option to just drop it" for free: open the hand without a swing.
4. **Caps.** Clamp the launch speed into the game's own envelope for that projectile (read the game's launch speed the
   first time, as `bowaim` learned the arrow's +0x650) so a flick can never out-range the game's throw; angle the
   direction no more than `throw_assist_max_deg` toward the target (§5). INPUT-012: "cap the new verb inside the
   envelope of the existing one".

Spin / angular velocity is irrelevant: the game's projectiles are not rigid bodies you steer; direction + speed +
target are the whole contract.

---

## 5. Auto-targeting ("if it's a relatively okay throw, it goes to the intended enemy")

### 5.1 Who is the intended enemy

Score every hostile within range at the release edge (the enemy list / attitude query the silver flash already uses
`[CODE 0.22.28 fx_attack_flash]`, 15 m like `sword_combat_grab_m`):

```
score = w_throw * angle(throwDir, toEnemy)      // the hand says where you threw
      + w_gaze  * angle(headFwd,  toEnemy)      // people look at what they throw at (Ancient Dungeon's assist, below)
      + w_dist  * dist                           // nearer wins ties
      + w_state * (attacking ? -bonus : 0)       // an enemy mid wind-up is the one you meant (silver-flash data)
```
Accept the best only if `angle(throwDir, toEnemy) <= throw_assist_cone_deg` (start 25) AND `angle(headFwd, toEnemy) <=
gaze_cone_deg` (start 45); else **no assist**, the kunai flies where you threw it (an honest miss, as Budget Cuts).
The gaze term is the one that makes loose throws feel right: Ancient Dungeon's throwing knife - called "the best
experience I've had with throwing anything in VR" - corrects direction and speed from the headset because "part of
human instinct is to look directly at the thing we're throwing at", which lets release timing stay loose `[REF]`.
Keep the two cones and the weights in the INI; they are the whole feel.

### 5.2 How the game is told

Exactly the bow's mechanism `[CODE bowaim::hAim L9770-9814]`: the launch handler `AIM_AT_TARGET 0x873070` receives a
**target descriptor** (`+0x30` type: 2 = world point at `+0x50`; otherwise an entity at `+0x38`) and the solve `0x8726F0`
arcs the projectile onto it; the projectile keeps it at `+0x670` and **homes on it in flight** (0.19.69). For the bow the
mod builds a type-2 point on the bow's line. For the kunai:
- **chosen enemy** -> pass a descriptor with the enemy entity at `+0x38` (type: copy the type the game itself uses for
  quick-fire - log the original `target` type in a flat R1 throw first; the hook already logs `oty`). The game's own
  homing then does the rest, including the multi-kunai fan (`KunaiMulti`) if the upgrade is owned.
- **no target** -> a type-2 point `throw_dir * 30 m` from the hand, as the bow does for a free shot.
- Launch ray = your hand position + throw direction (the CAM-A ray swap the bow does, L9789-9792).
- Speed: scale the found velocity and the kept speed (+0x650-style) by `releaseSpeed / gameSpeed` within `[0.5, 1.0]`
  and hold it in flight (`bowaim::flyTick`) so a soft throw is a slower kunai, never a longer one.

Alternative if quick-fire does not go through `AIM_AT_TARGET`: hook `GET_QUICK_FIRE_TARGET`'s native (via
`CQuickFireTargetManager`) and return the chosen entity; the game's quick-fire then aims itself. Decide by research
step R2.

### 5.3 Gadgets (smoke / sticky / black powder)

- The game's throw is L2 (aim, arc preview `ThrowAimArc`) + R2 (throw); the arc lands where the camera aims. For VR:
  on release, compute the **ballistic landing point** of your throw (hand position, release velocity, the game's
  gravity - read it once from a flat throw by fitting the smoke bomb's path) and pass it as a **type-2 point** target;
  press L2 and R2 together for one tick (or hold L2 from the grab, so the game's `GadgetPeek` puts the bomb in hand -
  §3 phase 2 - then tap R2 on release). If the game's throw solve takes a landing point (the sticky bomb and smoke
  bomb are lobbed, `ThrowAimArc`), the point is the whole contract and no velocity override is needed.
- **Sticky bomb auto-target:** the same enemy scoring as the kunai, but only within `sticky_assist_cone_deg` (15) -
  sticking to an enemy is the game's own behaviour once the target is an entity.
- **Drop:** release with no swing (§4 rule 3) -> target point at your feet (hand position projected to the ground - the
  smoke bomb bursts where it lands) via L2+R2; or the engine's `DROP_GADGET` if it does what its name says (research
  R3). A dropped smoke bomb at your feet is the classic escape and should be the easy case.
- **Selection:** the game's hold-R2 + D-pad. Keep the existing "B cycles the item while a throwable is held"
  `[CODE CONTROL_SCHEME L14]`; show the gadget icon beside the hand (§3).

---

## 6. The decision core (`throw.h`, pure, self-tested) - interface sketch

```
namespace thr {
enum Hand { LEFT = 0, RIGHT = 1 };
enum Kind { NONE, KUNAI, GADGET };
struct Cfg { float grabM = 0.12f, leaveMul = 1.75f, gripOn = 0.6f, gripOff = 0.35f, releaseDrop = 0.25f /* 25 % under the peak */,
             minMps = 1.5f, minTravelM = 0.15f, ringMs = 150, regressN = 5, assistConeDeg = 25, gazeConeDeg = 45, stickyConeDeg = 15,
             maxAssistDeg = 20, hipSideM = 0.17f, hipDownM = 0.55f, hipBackM = 0.05f, pouchBackM = 0.10f; };
struct In { float head[3], headQ[4]; float hand[2][3], handQ[2][4]; bool valid[2]; float grip[2]; float bodyYaw;
            bool allowed, katanaSheathed, rightOnHilt; int kunai /* -1 unknown */; int gadgetKind; int gadgetCount; float t /* sample display time, s */; };
struct Enemy { float p[3]; bool attacking; int id; };
struct Out { Kind took = NONE; int tookHand = -1; bool threw = false, dropped = false; int hand = -1; float dir[3], speed, from[3];
             int targetId = -1; float landing[3]; bool pulse[2]; float pulseAmp[2]; int pulseMs[2]; const char *ev = nullptr; };
struct Sys { /* per hand: held kind, grip peak since grab, ring of samples */ void step(const In &, const Cfg &, const Enemy *, int n, Out &); };
}
```
Game-layer glue (in `vrinput.h`, where the bow's is): fill `In` from the shared block + `fp::` body yaw + the ammo reads;
on `Out.took` set the finger grip kind; on `threw` arm the launch hook with (from, dir, speed, targetId / landing) for
600 ms and press R1 (kunai) or L2+R2 (gadget); on `dropped` press L2+R2 with the feet point. Log one line per event as
the bow does (`BOW:` -> `THROW:`), plus `THROW/10s` counts: takes, throws, assisted, free, drops, refused (no ammo).

Unit tests (each must fail with its rule removed, the repo's standard): a flick releases at the easing frame with the
regression velocity and backdated origin; a slow carry + open = drop; a jiggle under min travel = drop; an enemy 10 deg
off the throw and 20 deg off the gaze is chosen, one 40 deg off the throw is not; the gadget zone never wins while the
right hand is on the hilt; no stock = no take.

---

## 7. Phasing

1. **Core + glue, kunai only, no mesh** (phase 1): zones, pose, release, R1 press, `AIM_AT_TARGET` entity target, speed
   hold. Flat test first (F10/F11-style synthetic throw), then VR.
2. **Gadgets**: left pouch, L2 (hold) + R2, landing-point target, drop, selection icon.
3. **In-hand models** (`HoldGadget*` / `GadgetPeek` for bombs, the quick-fire prop for the kunai).
4. **Feel pass**: cones, weights, min speed, haptics; then the owner's INI.

## 8. Research steps (flat, one session)

- **R0 - ammo reads.** `bowUnlocked{1}` / `bowArrows{99}` are still hard-coded `TEST BUILD ONLY` `[CODE vrinput.h L52]`,
  so the stock read does not exist yet for the bow either. Find `IS_QUICK_FIRE_AMMO_AVAILABLE` / `CURRENT_QUICK_FIRE_AMMO`
  natives by their string xrefs; call or hook them. Fallback: hook `HeroQuickFireAmmoChanged`'s dispatcher and keep the
  last value. The same path gives arrows (`SmokeAmmo`, `AmmoStickyBomb`, the bow's quiver) - fix the bow's stub too.
- **R1 - what the quick-fire does.** In flat, throw kunai with R1 while `KIDS` (child entities), `MISSILE` (0xC49FF0
  constructor log, `arrow::hCt`) and `BOW AIM` (hAim's "left to the game" line with `oty`) are on. You learn: does R1 go
  through `AIM_AT_TARGET` (then §5.2 is a 30-line change), what target type it passes (entity vs point), which prop
  appears on which joint, and the launch speed (for the cap).
- **R2 - target manager.** Xref `CQuickFireTargetManager` / `GET_QUICK_FIRE_TARGET`; log the chosen enemy per R1 to
  compare with your scorer. If the game's manager is good enough, feed it your gaze/hand ray instead of the camera's
  (the CAM-A ray swap again) and skip the scorer.
- **R3 - drop.** Xref `DROP_GADGET`; try it from a hotkey in flat with a smoke bomb selected. If it drops the live gadget
  at Jin's feet, that is the drop verb; else L2+R2 at the feet.
- **R4 - animation window.** With VR blows the guard check never ran because Jin's attack animation never starts
  (0.22.42). Check whether `IS_IN_GADGET_ANIMATION_WINDOW` gates R1 the same way (R1 refused with the katana drawn?). If
  so, `PUSH_GADGET_ANIMATION_WINDOW` around the press, or launch via the handler directly.

## 9. Sources

- Game Developer, "Why throwing in VR sucks and how to make it better" (controller-COM velocity, release at 20 % under peak pressure, linear regression over the last frames): https://www.gamedeveloper.com/design/why-throwing-in-vr-sucks-and-how-to-make-it-better
- r/virtualreality, "Throwing in VR" (Ancient Dungeon's gaze-based assist, binary grip problem): https://lr.eu.psf.lt/r/virtualreality/comments/19e1m3q/throwing_in_vr/kjgfc9f/?context=3
- VVISE / SFU, VR throwing accuracy model (Quest 3, Interaction SDK; success 34 % at an 18 cm target vs 92 % at 120 cm - why assist is needed at all): https://vvise.iat.sfu.ca/user/data/papers/throwmodel.pdf
- Meta Interaction SDK throw velocity calculator (the "release velocity information" API as a reference shape): https://developers.meta.com/horizon/reference/interaction/v201/interface_oculus_interaction_throw_i_throw_velocity_calculator
- Budget Cuts (Neat Corp) - hands-on / review: honest misses, knives as the core verb: https://www.roadtovr.com/budget-cuts-review , https://roadtovr.com/?p=167519
- Ghost of Tsushima controls: HyperX controls guide (R1 quick-fire, L2 aim, R2 fire, hold R2 + D-pad select): https://blog.hyperx.com/article/10583/ghost-of-tsushima-controls-guide ; Fextralife Kunai page ("left analog stick to aim + R1 to throw"): https://ghostoftsushima.wiki.fextralife.com/Kunai ; Sticky Bomb: https://ghostoftsushima.wiki.fextralife.com/Sticky+Bomb ; samurai-gamers controls: https://samurai-gamers.com/?p=188694 ; Kotaku on multi-kill kunai: https://kotaku.com/ridiculous-ghost-of-tsushima-triple-kill-requires-one-h-1844471289
- VR modding playbook: ch02 "Throwing, knocking, and physical melee" (windowed peak, release from analog grip, backdate, spawn at the release pose; Quake VR UNLEASHED THROWING.md), HAND-013 (holsters), HAND-017 (one hand owns), HAND-019 / FAIL-HAND-055 (velocity sampling axis), INPUT-012 (caps, deadzone, state-at-acquisition).
- Mod code: `bow.h` (zones, hysteresis, "no stock = nothing"), `gotvr.cpp` `bowaim::hAim` / `arrow::` (launch hook, target descriptor, speed hold), `sword.h` (hip holster rules), `fingers.h` (grip kinds), `vrinput.h` L52 (the ammo stub).
