# Implementation brief: the blowgun in VR - raised to the mouth, a breath, the right trigger

Written 2026-10-29 by the second Claude thread for the implementing thread. Sources: `bow.h` / `bowprop.h` / `vrinput.h`
(the bow is the template: holster grab, the game's L2 aim + R2 fire, the switch via L2 + D-pad, the arrow line, the
launch hook, the weight), `gotvr.cpp` `bowaim::` / `arrow::` (the AIM_AT_TARGET override and the projectile speed), the
game's string table, the throwables brief (ammo natives), the flat controls online (§8). Tags as before.

**Owner's spec.** Once equipped, bring the blowgun to the mouth and shoot by holding then pressing the right trigger;
switch darts like arrows; a little weight like the bow; the current grip is right but the hand looks backwards - check.

---

## 0. The game's blowgun `[GAME strings; REF]`
- A **ranged weapon in the bow's slot**: `RangedBlowgun`, `Blowdart` / `BlowdartAimed` / `RangedDart`; darts `DartNormal`
  (poison), `HallucinationDarts`, `WeakeningDart`, `DartInstantPoison`, `LethalDarts` (the upgrade), `HitByDart`,
  `KillWithPoisonDart`. On flat: hold **L2** to aim, **R2** fires; holding L2, the **D-pad cycles ranged weapons**
  (half bow / long bow / blowgun) and the **face buttons switch the ammo** `[REF HyperX controls]` - exactly what
  `bow.h` already drives for the bows (`tapSwitch` = L2 + a D-pad direction, `bowHalfDir` / `bowLongDir` in vrinput.h L512).
- Jin's flat animation holds the tube to his mouth with one hand and the dart flies from the far end, straight, fast
  (no arc worth modelling); poison does its work over time.

## 1. Equip and switch - what is already there (owner, 17:34)
- Owner: **X (with the ranged weapon held) switches bow <-> blowgun and works well; Y switches half bow <-> long bow**
  (to double-check - in the 0.22.54 source Y is the only switch, `tapSwitch` = L2 + `bowHalfDir` / `bowLongDir`,
  vrinput.h L512; the X switch must be in 0.22.57-59, which is not on GitHub yet - push it). Keep both as they are.
- So equipping is solved: the over-the-left-shoulder grab takes the selected ranged weapon into the LEFT hand; the mod
  only needs a reliable **`rangedKind`** (half / long / blowgun) to switch its own behaviour (bow machine vs blowgun
  machine). Derive it from the X / Y toggles as today, and cross-check it against the game (R0: the hero's ranged
  weapon kind native, or the HUD bow-type panel `world_ui_bowtype_rect` the mod already crops), because a refused
  switch (a locked weapon) would otherwise desync the mod's idea from the game's.
- Fired by the **right** trigger, the right hand otherwise free (the katana sheathed while a ranged weapon is up - the
  bow's `allowed` rule).

## 2. Holding it - the backwards hand
- Today the blowgun prop rides the bow hand through the bow's hold (`bow_hand_hold`: every joint under the hand in the
  bow's frame, taken while nocked / kept until the next nock, 0.22.34) and the bow's anchor rule (0.22.27: the bow
  anchored to the drawing hand with weight). For the blowgun the game's own hold pose is different (a tube held near the
  mouth end, thumb toward the mouth), so the bow's hand-in-weapon frame puts the hand on the tube the bow's way: **the
  hand reads backwards (rolled 180 deg about the tube, or mirrored fore / aft)** `[INFERENCE - confirm in VR]`.
- **Check (simulator / headset, no build):** with the blowgun up, read `BOW PROPS` (each prop joint at the hands, per
  state) and `ARMS/s` forearm twist; take one screenshot of the hand on the tube; note which way the thumb and the
  fingers' curl point relative to the mouthpiece.
- **Fix:** a per-weapon grip transform in the hold: `blowgun_grip_roll_deg` (0 / 180), `blowgun_grip_flip` (0 / 1,
  mirror along the tube), `blowgun_grip_along_cm` (where on the tube the hand sits), `blowgun_grip_up_cm`; live hotkeys
  as the arrow's (Ctrl+Alt+T/G/F/H family) so the owner tunes it in the headset once; saved to the INI; logged. The
  fingers: a `tube` grip kind in `fingers.h` (a round grip, index on top).

## 3. Aiming: the tube at the mouth
- **Mouth point** M: the headset position + `blowgun_mouth_fwd_cm` (9) along the head's forward, `blowgun_mouth_down_cm`
  (7) down (the mouth sits below the eyes; tune once). **Mouthpiece** = the tube's near end (the hand end; R1 finds
  which prop joint is the muzzle and which the mouthpiece).
- **At the mouth:** mouthpiece within `blowgun_mouth_cm` (8) of M **and** the tube's axis within `blowgun_mouth_deg` (35)
  of the head's forward (you cannot blow sideways) -> the game's **L2 (aim) is held** (as the bow holds L2 while up) and
  the aim line is the tube's axis from the muzzle. Leaving the zone (hysteresis x1.5) releases L2. A soft tick on entry.
- **The shot's line:** reuse `bowaim::hAim` (AIM_AT_TARGET: the camera's world ray replaced by the weapon's line, a type-2
  target on it at the original target's distance, 0.19.66 / 0.19.69): `bowHeld || blowgunHeld`, and the line = the
  tube's axis (learned from the game's own dart like `bow_arrow_line`, 0.19.92, if the tube's joint axis is not the
  bore). The dart projectile may be a different class from the arrow (`RangedDart`): `arrow::hCt` logs every missile's
  class and the "turned to your line" result, so R2 tells whether the hook already catches it.
- **No reticle** by default (the bow's world reticle is optional): the tube IS the sight. `blowgun_reticle` (0).

## 4. The breath and the shot - the owner's "hold, then press", with weight
- **Breath (the hold):** with the tube at the mouth, the right trigger past `trigOn` starts the breath: a rising hum in
  the right hand over `blowgun_breath_ms` (350) - the "little weight like the bow" is this: a shot is not instant; the
  longer draw-like hold is the bow's `drawStep`, re-used as a breath that fills over time (`blowgun_breath_speed`, full
  breaths per second). Under `blowgun_breath_min` (0.6 of a full breath) a release does nothing (the breath is let
  go, a soft exhale tick).
- **Shot:** the breath full enough **and** the tube still at the mouth -> the game's **R2** tapped (40 ms); the hook of §3
  puts the dart on the tube's line; both hands pulse (right 0.7 / 40 ms, left 0.4). Then a short cooldown
  (`blowgun_reload_ms`, the game's own reload is the limit - as the bow waits for the game's reload, 0.22.35).
  "Holding then pressing": the owner's phrasing fits a hold that fills and a release that fires (as the bow: draw, let
  go); if he prefers hold-then-second-press, `blowgun_fire_on` = release | press, one switch.
- **Tube weight:** the bow's weight filter (`bowWeight` 0.03 / `bowWeightLong` 0.08 - the pose lag that makes the bow
  feel heavy) with its own `blowgun_weight` (0.04) and the breath's resistance (`resist`, as the bow's draw slows
  toward full draw) so a full breath takes a moment.
- **Ammo:** at the mouth, the right stick's four directions tap the game's face buttons exactly as the bow does ("With
  the bow up the right stick does not turn: up / down / left / right press the game's Y / A / X / B", README) - the
  game's ammo switch (`u_action_rangedammo1-4`). The dart icon / count beside the left hand from the HUD
  (`world_ui_ammo_rect`, as the arrows). No darts = no breath, no rumble (the bow's `arrows` rule; the count from the
  quick-fire / ranged ammo natives of the throwables R0, or the HUD count until then).
- **Concentration:** the left trigger with a ranged weapon up taps the game's Concentration (R3) today; keep it.

## 5. Decision core: extend `bow::Sys` or a sibling `blow::Sys` (pure, self-tested)
```
namespace blow { struct Cfg { float mouthCm = 8, mouthDeg = 35, leaveMul = 1.5f, breathSpeed = 2.8f, breathMin = 0.6f, resist = 0.4f, trigOn = 0.6f, trigOff = 0.4f; int reloadMs = 600; bool fireOnRelease = true; };
  struct In { float mouth[3], headFwd[3], mouthpiece[3], tubeAxis[3]; float rTrig; float rStick[2]; int darts; bool held, allowed, gameReloading; float dt; u64 t; };
  struct Out { bool aimHold, fire, tapAmmo[4]; float breath, hum; bool pulseL, pulseR; const char *ev; };
  struct Sys { bool atMouth; float breath; bool trigWas; u64 firedAt; void step(const In &, const Cfg &, Out &); }; }
```
Tests: at-mouth engages at 8 cm / 30 deg, releases at 12 cm or 40 deg; a breath fills at the speed and slows with
resist; a release under breathMin fires nothing; a full breath + release fires once and starts the reload; no darts =
nothing; a trigger pulled away from the mouth never fires; the ammo taps go to the right buttons.

## 6. Glue
- `vrinput.h` bow block (L500-520): `rangedKind`; feed `blow::In` (mouth point from the head pose, the mouthpiece /
  muzzle from the prop joints, `held` = the bow machine's B_HELD with the blowgun kind); apply `Out` to the pad (L2
  hold, R2 tap, face taps); `bowaim::hAim`'s predicate gains `blowgunHeld`; the hold transform of §2; `BLOW/s` log.
- Keep every bow behaviour that does not apply off while the blowgun is up: no arrow grab over the right shoulder,
  no string, no nock zone, no draw; the X / Y switches stay exactly as the owner has them.

## 7. Research (simulator first, then headset)
- **R0 - selection:** confirm X = bow <-> blowgun and Y = half <-> long in the current build; whether a switch is
  refused when locked; a native / HUD read of the hero's current ranged weapon kind for `rangedKind`.
- **R1 - the prop:** `BOW PROPS` with the blowgun: which joints exist (tube, dart, mouthpiece), where the bore axis
  is; the screenshot of the hand for §2.
- **R2 - the dart in flight:** fire on flat with `arrow::hCt` / `BOW AIM` logging: the dart's class, whether
  AIM_AT_TARGET fires for it, its speed (for `bowaim`'s speed hold, if a breath-scaled speed is wanted - probably not).
- **R3 - the game's own aim pose:** does the game need L2 held for a minimum time before R2 fires (as the bow needs
  the draw)? The breath's minimum covers it if so.

## 8. Sources
- HyperX, Ghost of Tsushima controls (L2 aim; holding L2 the D-pad cycles ranged weapons and the face buttons switch ammo; R2 fires):
  https://blog.hyperx.com/article/10583/ghost-of-tsushima-controls-guide
- Fextralife, weapons (blowgun and darts): https://ghostoftsushima.wiki.fextralife.com/Weapons
- gamerant, best tools and techniques (blowgun / darts context): https://gamerant.com/ghost-of-tsushima-best-tools-techniques/
- Mod: `bow.h` (grab zones, `drawStep` / `tension` as the breath model, the switch, `allowed`, no-arrows rule), `vrinput.h` L512 (switch directions),
  BUGLOG 0.19.66 / 0.19.69 (AIM_AT_TARGET line + target), 0.19.92 (`bow_arrow_line` learned from the game's own projectile), 0.22.27 (bow anchored with
  weight), 0.22.34 (`bow_hand_hold`), 0.22.35 (wait for the game's reload), 0.22.47 (arrow hotkeys - the pattern for the grip hotkeys).
- Playbook: HAND-013 (holster = pose + hand + accept-list), HAND-016 (derive the anchor from the art, then re-place it against the wield - the backwards
  hand is exactly this), INPUT-012 (verb caps / failure), ch02 hysteresis.
