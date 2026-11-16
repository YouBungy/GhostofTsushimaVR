# Implementation brief: the stance "held heavy" specials in VR (Piercing Strike, Flurry, Typhoon Kick, Spinning Strike)

Written 2026-10-29 by the second Claude thread for the implementing thread. Sources: the game's string table
(`re/out/strings.tsv.gz`), BUGLOG 0.19.14-0.19.17 and 0.22.39-0.22.48 (the mythic moves: the closest precedent), `attack.h`
/ `gotvr.cpp` (the mod's own heavy charge, lunges, view hold), the Ghost Franchise wiki and samurai-gamers for the
flat mechanics (§8). Tags: `[GAME]` the game's own names / behaviour, `[CODE]` / `[LOG]` the mod, `[REF]` outside, `[OPEN]`.

**Owner's spec.** Hold the LEFT trigger while the katana is in the right hand only (not two-handed), press it again
soon after -> the stance's special plays (kick, spin, Water's rapid strikes, or the plain held heavy), with VR comfort.

---

## 0. What the game does on flat `[REF ghostfranchise.fandom.com]`

Every stance special is the same input shape: **hold Triangle (heavy)**, Jin winds up, releases on let-go - or by
himself after 2.5 s ("Holding Triangle delays the attack for up to 2.5 seconds before Jin starts it automatically") -
and the stance's upgrades extend it with **taps during / after the hold**:

| Stance (R2 + button) | Hold Triangle | Hold, then tap | What Jin's body does |
|---|---|---|---|
| Stone (R2+X) | Piercing Strike: readies, thrusts forward | Puncture (+1 tap): two thrusts; Full Puncture (+2): three | a step + thrust along the facing |
| Water (R2+Circle) | Flurry Strike needs hold + 2 taps: three rapid strikes | Flowing (+3): four; Surging (+4): five | in place, fast one-handed cuts |
| Wind (R2+Triangle) | Typhoon Kick: crouches, powerful staggering kick | (upgrades change knockback / knockdown, not the input) | a lunge forward of ~1-2 m, the whole body |
| Moon (R2+Square) | Spinning Strike: pulls the blade back, an unstoppable spin hitting all around | Whirlwind (+1 tap): two spins; Tornado (+2): three | a full 360 deg turn (x2-3) |

Switching: hold R2 + face button. On the PC port the mod already drives the pad (R2 = the right trigger it holds off
while the katana is out; Triangle = Y) `[CODE vrinput.h; INPUT_OWNERSHIP]`.

So the VR mapping the owner asked for is exactly the flat input, re-keyed: **left trigger held = Triangle held; a
quick re-press = a tap.** The game does the rest (stance, upgrades owned, hit detection, damage, stagger). This is the
mythic-move route (0.19.15: "Heavenly Strike = the game's Y+B ... pressed at the unsheathe ... the move's animation
shows") `[LOG]`, not the mod's own synthetic-blow route.

## 1. Knowing the current stance (three sources, use two)

`[GAME]` strings: `CURRENT_STANCE`, `PREFERRED_STANCE`, `IS_STANCE_AVAILABLE`, `TRY_SELECT_STANCE`, `SetStance`,
`HeroStanceChanged` (an event), `HeroStanceIcon` (the HUD), `StoneStance` / `WaterStance` / `WindStance` / `MoonStance`,
`u_action_selectstonestance` ... (the input actions), `StanceTrainer`, `RefreshAttackStance`, `ResetNextAttackOnStanceChange`,
`StaggerSwordWithStoneStance` (and Shield/Water, Spear/Wind, Heavy/Moon - the stagger bonuses).

1. **Primary - the hero's stance field, found through `HeroStanceChanged`.** Xref the string to its event dispatcher
   (the mod did this for `UpgradeCanPurchaseChanged`, event 0xF2, BUGLOG 0.22.40); hook it and keep the last value. Or
   xref `CURRENT_STANCE`'s script native and call it with the hero. Either gives an enum (expect 0 none / Stone / Water /
   Wind / Moon in the `SelectStoneStance`.. order; verify by switching in flat).
2. **Cross-check - the HUD stance icon** (`HeroStanceIcon`, `StoneStanceHud` ...): the mod already finds HUD elements by
   canvas rectangle (`world_ui_*_rect`); the icon's identity is a cheap sanity check in flat, not the runtime source.
3. **The mod can also SET it**: the game's own chord (hold RT + A/B/X/Y on the virtual pad, the same way the bow switch
   taps "left trigger + D-pad"). Expose it on the item wheel (four stance entries) or a gesture later; not needed for
   the specials themselves - they use whatever stance the game has.

Log `STANCE/s: current <name> (changed n, source event/native)`; self-test the enum mapping with a captured table.

## 2. Input: the left-trigger hold and tap

Add to `vrinput.h`'s gameplay context (pure rule in `attack.h`-style core, self-tested):

- **Eligibility:** first person, gameplay, the katana **drawn and in the right hand only** (`sword::S_DRAWN`, left
  hand NOT on the hilt - the two-hand hold is the mod's own heavy charge, `sword_heavy_charge_ms`, which stays as is),
  not riding, not in a standoff / cinematic, the stance != none, the game's sword drawn (`sword_stow_block` keeps it).
- **Hold:** left trigger past `trigOn` (0.6) -> press and HOLD the virtual pad's **Y** (Triangle). Jin winds up.
  Release of the trigger -> release Y (the game fires the special on release, as on flat). If the trigger is held past
  2.5 s the game fires by itself; mirror that (release Y at 2.6 s) so the pad never sticks.
- **Taps:** after the hold began, each trigger re-press within `stance_tap_window_ms` (700 - the game's own extension
  window is generous; tune in flat) = one **Y tap** (40 ms). Count them; the game decides what it has unlocked.
- **No two-hand conflict:** the left grip closing on the hilt during a hold cancels the special (release Y, no tap) -
  the owner's rule "BUT NOT THE LEFT".
- **Rumble:** a rising hum during the hold (the mod's heavy-charge feel, `attack.h` tension) and a thump on release;
  the real move's launch (§4) gives the final thump so a refused move (no stance, enemy out of reach) feels different.
- Hotkey-free; INI: `stance_special` (1), `stance_tap_window_ms`, `stance_hold_auto_ms` (2600).

Playbook INPUT-012: write the verb's caps and failure first - a hold that never reaches `trigOn`, a trigger pulled
while the left hand is on the hilt, and a hold during a flat context must all do nothing, audibly (a refusal tick).

## 3. Aiming the move: where does Jin face?

On flat the special goes along the stick / the lock-on target. The mythic moves already solved this: "the stick pushed
300 ms toward the enemy in front (15 m / 60 deg) or where the head looks" `[LOG 0.19.17]`. Reuse it: at the hold's start,
pick the target enemy by (gaze angle, distance, attacking) exactly as the throwables brief §5.1, and push the virtual
left stick toward it for the hold's first 300 ms; no enemy -> toward the headset's forward. Jin then turns and the
kick / thrust / spin land where you look.

## 4. Knowing the move really happened (and when it ends)

The game launches the special as an action on Jin through the input path the mythic research traced
(`0xB0D45E <- 0x87BC17 <- 0xB2114C <- 0xB1226F`); `MYTHIC LAUNCHES` logs every launch with its definition's **stable id**
(`+0x18`, e.g. `0x2370580330E7BB16` for the put-away) `[LOG 0.22.48]`. Research step R1 (§7): capture the ids of the
four specials (and their tap extensions) once in flat; then in VR the launch of a known id = "the move is on", and the
action's end (the stop hook from the R6 work, or the launch's clip length) = "the move is over". Use that for:
- the final rumble (not the button press), as the owner asked for the mythic moves;
- the arms / view policy below (§5) - hand control to the game exactly for the move, hand it back at the end;
- holding off the mod's own blade cuts, parries and lunges while the move plays (the mythic code does this:
  "katana cuts and the draw chord wait" for `heavenly_strike_anim_ms`) - here the window comes from the action, not
  a fixed ms.

## 5. Animation and comfort, per move

The game animates Jin's whole body; the mod's FBIK normally owns the arms and the head is the headset. The existing
knobs: `mythic_game_arms` (0 = your arms stay yours during a game-animated move) `[CODE L8947]`, "the game owns the
arms" state with eased hand-over (`ARMS/s`, climbing / flute / takedowns) `[CODE L2928, L4671]`, `view_hold_moving`
(the view does not turn with Jin) `[LOG 0.22.9]`, the lunge steps (`sword_lunge_mode 1`: Jin steps to the enemy, view
follows the body position) `[LOG 0.22.42]`, the host's head-locked vignette (`fx::`, the red damage vignette) `[CODE host]`.

| Move | Body motion | Arms | View (comfort) |
|---|---|---|---|
| Stone - Piercing Strike / Puncture | a short step + thrust | **game's** for the action (the thrust IS the arm) - your hands rejoin with the eased hand-over at the end; option `stance_arms_yours` to keep them (then the thrust is invisible, damage still the game's) | position follows Jin's step like a lunge; yaw held (`view_hold_moving`) |
| Water - Flurry / Flowing / Surging | in place | **game's** (fast one-handed cuts your hand cannot match at tap cadence) | nothing moves; no comfort cost |
| Wind - Typhoon Kick | crouch + 1-2 m lunge | **yours** (the kick is legs; the katana stays in your hand - the mythic default) | the lunge is a translation: ease the view position over the move with the lunge's own curve, never a snap; cap the per-frame step as the existing lunges do |
| Moon - Spinning Strike / Whirlwind / Tornado | 1-3 full turns | **game's** for the spin (the blade sweeps) | **the view's yaw must NOT spin.** Hold the yaw (as during a snap turn's settle); Jin's body turns under you; the host shows a short neutral vignette (the fx rim at 30-40 %, 300 ms) during each turn to mask the body's rotation at the edges. If the owner finds the body spinning under a still head uncomfortable, option 2: fade to the vignette, snap the view by 360 deg = no change, i.e. just the vignette. Never rotate the headset view with the animation (playbook ch01: the head is the user's) |

Common: during the move the body follow / chest turn / torso-under-head are paused (the mythic rule), the draw mask
is off, the sheath and hilt grabs are ignored, the parry/guard logic runs (the game's own guard still applies to enemies).
Hand-over at the end: the eased blend the climbing path uses (not a snap of the arms back to the controllers).

## 6. Decision core sketch (`stance.h`, pure, self-tested)

```
namespace stn {
enum Stance { NONE, STONE, WATER, WIND, MOON };
struct Cfg { float trigOn = 0.6f, trigOff = 0.4f; int tapWindowMs = 700, autoFireMs = 2600, tapMs = 40, aimMs = 300; };
struct In { float lTrig; bool allowed /* drawn, right hand only, gameplay */; bool leftOnHilt; Stance stance; u64 t; bool moveOn /* a known launch is playing */; };
struct Out { bool yDown = false; int yTaps = 0; bool aimPush = false; bool cancel = false; bool pulse = false; float pulseAmp = 0; const char *ev = nullptr; };
struct Sys { int st = 0 /* 0 idle, 1 holding, 2 released: tap window */; u64 t0 = 0, tRel = 0; bool was = false; int taps = 0; void step(const In &, const Cfg &, Out &); };
}
```
Rules to test: hold -> yDown until release or autoFire; re-press in the window -> yTaps++ (not a new hold); left hand on
the hilt -> cancel; stance NONE or !allowed -> nothing, a refusal tick; a hold started while a move is on -> queued tap
only (the game's own buffering), never a second hold.

Glue in `vrinput.h`: feed `In` (the stance from §1, `moveOn` from §4), apply `Out` to the virtual pad (Y, the left
stick push), and raise the per-move policy flags of §5 for the launched id's duration. Log `STANCE SPECIAL: <stance>
hold 820 ms, 2 taps -> launched <id> (<name>) / refused (<why>)`, and `STANCE/s` counts.

## 7. Research (flat, one session)

- **R0 - the stance read:** xref `HeroStanceChanged` / `CURRENT_STANCE`; switch stances with R2 + face buttons and log
  the value; confirm the enum order.
- **R1 - the launch ids:** in flat, with `MYTHIC LAUNCHES`-style logging on (ACTLOG), perform each special and each
  tap extension in each stance; record the definition ids and clip lengths into `gotvr_stance_moves.txt` (as
  `gotvr_block_reactions.txt`). Also note whether the taps are separate launches or one action with a counter.
- **R2 - the hold timing:** measure the game's real tap-extension window and the 2.5 s auto-fire on the pad
  (press/release times vs the launch), so `stance_tap_window_ms` is the game's, not a guess.
- **R3 - arms hand-over:** with `mythic_game_arms`-style ownership on for a Piercing Strike in VR, check the hand-over
  at the end does not snap (ARMS/s "game owns the arms" ramps), and that the katana prop follows the game's hand during
  the move (it rides the hand joint; the mod's sword rail must not fight it - the rail is off while the blade is drawn
  and in hand, confirm).
- **R4 - the kick's displacement:** log Jin's root motion during a Typhoon Kick (cm, duration) to size the view's ease.

## 8. Sources
- Ghost Franchise wiki, Stances (inputs, hold delay 2.5 s, upgrades): https://ghostfranchise.fandom.com/wiki/Stances
- samurai-gamers, stance list (technique names): https://samurai-gamers.com/ghost-of-tsushima/stances-list-and-guide/
- TheSixthAxis combat stance guide: https://www.thesixthaxis.com/2020/07/16/ghost-of-tsushima-combat-stance-guide/
- Fextralife stances: https://ghostoftsushima.wiki.fextralife.com/stances
- GamingBolt, all stances and techniques: https://gamingbolt.com/ghost-of-tsushima-guide-all-stances-and-techniques
- Mod: BUGLOG 0.19.14-0.19.17 (mythic moves through the game's own inputs, arms policy, stick push toward the enemy), 0.22.39-0.22.48
  (launch ids, resolve confirm), `attack.h` (heavy charge feel), 0.22.9 (view hold while moving), 0.22.42 (lunges home on the enemy).
- Playbook: INPUT-012 (verb caps / failure), ch01 (the head is the user's; never rotate the view with an animation), ch02 (eased hand-over).
