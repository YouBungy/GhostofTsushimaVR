# Implementation brief: Ghost Stance in VR - third person, the game's own stance, no finisher animations

Written 2026-10-29 by the second Claude thread for the implementing thread. Sources: the game's string table
(`re/out/strings.tsv.gz`), BUGLOG 0.22.34 (downed = third person: `fpBlockReason` 5), 0.19.15-0.19.17 (mythic moves:
unblockable lethal blows, `mythI`), 0.19.82 / 0.22.45 (sending a blow through the game's hit path with a captured
record), 0.18.9 (arm ownership), `gotvr.cpp` (`ui::fpBlockReason`, `cbt::`), the flat mechanics online (§7). Tags as before.

**Owner's spec.** Ghost mode is third person; activated as on flat (fill the meter, when the game allows it press both
sticks); it calls the flat version and works exactly like it, except: no finisher animations - the free-flowing blade
combat continues and an enemy dies on the first hit.

---

## 0. What the game does, and what it calls it `[REF ghostfranchise.fandom.com; GAME strings]`

- Meter: 7 kills without taking damage (6 / 5 with Ghost Armor), or assassinate a leader; hits reset it. When the icon
  flashes, **L3 + R3** activates; with no enemies nearby the activation is not consumed.
- Active: black-and-white screen, music; enemies stop attacking, nearby ones freeze in fear and are disarmed; light /
  heavy attacks are unblockable and **a connecting attack executes the enemy regardless of health**; kills can terrify
  others. **No time limit**: ends after **three kills** (three strikes in a duel), or when a kill leaves no enemy nearby.
- Internally it is **"Brutal Stance"**: `ENTER_BRUTAL_STANCE`, `EXIT_BRUTAL_STANCE`, `IS_IN_BRUTAL_STANCE`,
  `BrutalStanceActionCount`, `HAS_REACHED_BRUTAL_STANCE_ACTION_LIMIT`, `UltimateBrutalStance`, `BrutalKill`, `BrutalExMove`,
  `KillWithBrutalStance` / `KillWithGhostStance` (the kill stat), `GhostStanceCombo`, `GhostStanceCostReduction`; the fear
  system: `TerrifyEnemies`, `KillTerrifyChance`, `TerrifyScale`, `CFearHelper`, `FEAR_LEADER` / `FEAR_NORMAL`, `FleeInFear`,
  `Fearful` / `FearfulBow` / `FearfulRegular` (the frozen-in-fear enemy states).
- So the "three kills" is an **action count**: each ghost kill is a `BrutalKill` action on Jin (the paired finisher) that
  bumps `BrutalStanceActionCount`; the script exits when `HAS_REACHED_BRUTAL_STANCE_ACTION_LIMIT`. That is the one thing
  a no-animation VR version has to supply by hand (§3).

## 1. Activation - exactly as flat, through the virtual pad

- Both stick clicks within `ghost_chord_ms` (150) -> send **L3 + R3** together for 120 ms; the two clicks' normal
  meanings (left = run, right = crouch) are swallowed for that chord (the mod already swallows chord halves for the
  draw chord and the mythic chords). The game decides whether the meter is full - no mod-side gate, so it can never
  be wrong about the rules (Ghost Armor, the NG+ charm).
- Availability cue (the flashing icon is on the HUD panel the player may not be looking at): research step R1 finds
  the "stance available" flag (the HUD icon's flash, or a script flag near `IS_IN_BRUTAL_STANCE` - try
  `IS_STANCE_AVAILABLE` with the brutal id); when it turns on, a double pulse in both hands and a short rim glow from
  the host's fx layer. Optional, not needed for correctness.
- State: `ghostOn` = `IS_IN_BRUTAL_STANCE` (poll the native each tick) or hooks on `ENTER_` / `EXIT_BRUTAL_STANCE`'s
  natives (xref the strings). Log `GHOST: entered (meter consumed) / exited (kills 3 / no enemies)`.

## 2. Third person while `ghostOn` - and still your katana

### 2.1 The view
- A new `fpBlockReason` **6** (as 5 = downed): first person yields to the game's camera with the HUD panel small
  `[CODE ui::fpBlockReason L10944]`. The existing third-person path already handles the UI, the pad context and the
  head shown.
- **Comfort rules for the camera (the one place this differs from "downed"):** the game's chase camera translates with
  lag and rotates on its own in combat. Take **only its position** (smoothed, `ghost_cam_lag_ms` 150) and never its
  rotation: the view's yaw/pitch are the headset's, the orbit is the snap turn. Keep the horizon level. If the game's
  camera position jumps (a cut, an obstruction pull-in), ease it over 200 ms or fade (the host rim at 60 % for 150 ms).
  Playbook ch01 / 18: the head is the user's; "third-person games: default to first person, keep third person" - this is
  the kept third person, made safe.
- Enter / exit transitions: a 150 ms fade through the host's vignette, `g_flatCut = 2` for the temporal histories (the
  camera moves 2-3 m), the body-follow / torso-under-head / idle-hold off for the whole stance.
- The game's own black-and-white post keeps working (a full-screen colour op, stereo-safe); if it turns out to be a
  per-eye temporal effect, add it to the per-eye bank list like the fog - check once in the headset.

### 2.2 The arms and the katana in third person (the new piece)
Today third person = the controllers drive the pad; the FBIK arms, the fingers and the katana prop are first-person
only. For the owner's spec the blade combat must keep working while Jin is seen from behind:
- **Hands re-anchored to Jin:** take each controller's pose **relative to the headset** (position and rotation in the
  head frame), and apply it at **Jin's head joint with Jin's body yaw** (the game moves and turns Jin with the stick
  now, the headset no longer does). The FBIK then solves exactly as in first person, just from a different anchor;
  `fp::` already separates "where the view is" from "where the body is" (`fp_body_under_max_cm`, the eye anchor vs the
  drawn body), so this is a second anchor source, not a rewrite. Jin's head is **shown** (no hide set) - it is his.
- **The katana rides the right hand** as it does now; blade contact (`cbt::`) is in world space and does not care where
  the camera is. The sheath rail, the two-hand hold, the heavy charge and the guard all keep working relative to Jin.
- **Hand reach:** because the view is 2-3 m behind Jin, the player's hands near their own body map to Jin's hands near
  Jin's body - correct by construction; the player sees Jin's arms swing where theirs do. A reach line (the parry
  reach `guard_reach_cm`) is unchanged.
- **Stick:** the left stick moves Jin as the game does in third person; body follow off. Snap turn turns the view
  (orbit) only; Jin faces where he attacks (the game's own facing + the mod's lunge-home).
- Fallback if the re-anchored arms are not ready for the first test: ghost mode in third person **with the pad combat**
  (as downed) - the game's own ghost attacks with their finishers. Ship behind `ghost_tracked_arms` (1).

## 3. The kills - no finisher, one hit, the count and the terror still the game's

Every mod blow on an enemy while `ghostOn`:
1. **Lethal, unblockable:** the mythic-move blow path (`cbt::tick` `mythI`: "an unblockable blow ... kill by default")
   `[LOG 0.19.15]`; no enemy guard, no anti-stun-lock, no roll (`guardApplies` false while `ghostOn`). The enemy dies
   with its **ordinary** death (ragdoll / death reaction), not the paired `BrutalKill` finisher - exactly the owner's
   "enemies just die in one hit".
2. **Count it as a ghost action:** bump `BrutalStanceActionCount` the way the finisher does - xref
   `HAS_REACHED_BRUTAL_STANCE_ACTION_LIMIT` / `BrutalStanceActionCount` to the counter field (hero or stance object) and
   increment it, or call the native the `BrutalKill` action's event calls. After the third the game's own script exits
   the stance (`EXIT_BRUTAL_STANCE`) and the view returns to first person through §2.1's transition.
3. **Terror and the stat:** call `TerrifyEnemies` (the native, xref) at the kill with the game's `KillTerrifyChance`, and
   record the kill as `KillWithGhostStance` (the stat/achievement counter), so trophies, the "no enemies nearby" exit
   and the fear states behave as on flat.
4. **Alternative, if the counter / terror natives are awkward:** capture a ghost-kill **hit record** in flat (the
   `BLOCKREC` / `cbt_rec_blocked` tooling: judge a blow as BRUTAL when the target died at full health during the stance,
   diff the record dwords) and send the VR blow through the game's whole hit path with that record (0.22.45's
   `enemy_block_game_record` mechanism). The game then executes, counts and terrifies by itself. **Risk:** the record
   may launch the paired finisher on the enemy's side without Jin (a T-pose / hop-back class bug, 0.22.44) - test in
   flat first; if the enemy plays a partner-less execution, fall back to 1-3.
- Duels: "three strikes" - the same counter; nothing special.
- The game's own unblockable rule covers the player's attacks; the mod's blows never reach the game's attack
  animation, so there is nothing to suppress on Jin's side - that is the point of the route.

## 4. Decision core (`ghost.h`, pure, self-tested)
```
namespace gho { struct Cfg { int chordMs = 150, pressMs = 120, camLagMs = 150, fadeMs = 150; int killsMax = 3; };
  struct In { bool l3, r3; bool gameOn /* IS_IN_BRUTAL_STANCE */; int gameCount; bool blowLanded; u64 t; };
  struct Out { bool sendChord, swallowL3, swallowR3; bool enter, exit; int blockReason /* 6 or 0 */; bool lethal; bool countKill; const char *ev; };
  struct Sys { u64 l3At = 0, r3At = 0; bool on = false; void step(const In &, const Cfg &, Out &); }; }
```
Tests: two clicks 100 ms apart -> one chord, both swallowed; 400 ms apart -> run then crouch, no chord; `gameOn`
rising -> enter (reason 6, lethal on), falling -> exit; a blow while on -> lethal + countKill once per enemy; a blow
while off -> normal. The third-person re-anchor gets its own test in `fbik`'s suite: a controller 30 cm right of the
headset lands 30 cm right of Jin's head joint in Jin's yaw.

## 5. Research (flat, one session)
- **R1 - the stance flags:** xref `IS_IN_BRUTAL_STANCE`, `ENTER_` / `EXIT_BRUTAL_STANCE`, `HAS_REACHED_BRUTAL_STANCE_ACTION_LIMIT`,
  `BrutalStanceActionCount`; fill the meter (7 kills), activate with L3+R3 on the pad, log the flags per tick and the
  counter per kill; find the "available" flag for the cue.
- **R2 - the counter's writer:** data breakpoint on the counter during a ghost finisher - the writer is what step 3.2
  calls (or the field to increment).
- **R3 - terror:** does a plain health-0 kill during the stance terrify neighbours and count the stat? (watch
  `Fearful*` states on nearby enemies and `KillWithGhostStance`); if not, xref `TerrifyEnemies`.
- **R4 - the camera:** log the game camera's position / rotation per tick during a flat Ghost Stance fight to size the
  smoothing and see what the game's camera does on a kill (a pull-in / cut to the finisher? it must not reach the view).
- **R5 - the B&W post:** confirm it is a colour op on the final image, not a temporal pass.

## 6. Order of work
1. Activation chord + state + third person with the pad combat (one day: reuses "downed").
2. Lethal blows + the action count + terror (the no-animation kills).
3. Tracked arms in third person (`ghost_tracked_arms`) - the real work; it also gives the mod a third-person mode for
   anything else later (riding, downed).
4. Comfort pass: camera smoothing, fades, the B&W post per eye if needed.

## 7. Sources
- Ghost Franchise wiki, Ghost Stance (7 kills / Ghost Armor 6 / 5; L3+R3; unblockable, a connecting attack executes;
  no time limit, ends after three kills or no enemies nearby; kills terrify): https://ghostfranchise.fandom.com/wiki/Ghost_Stance
- Fextralife, Ghost Stance (leader assassination, 3 deadly strikes, L3+R3): https://ghostoftsushima.wiki.fextralife.com/Ghost+Stance
- Shacknews, how to get Ghost Stance: https://www.shacknews.com/article/119302/how-to-get-ghost-stance-ghost-of-tsushima
- Twinfinite, Ghost Stance guide: https://twinfinite.net/guides/ghost-of-tsushima-ghost-stance/
- Mod: BUGLOG 0.22.34 (downed -> third person, `fpBlockReason` 5, `downtp` test), 0.19.15 (mythic lethal unblockable blow `mythI`), 0.19.82 /
  0.22.45 (hit records through the game's path), 0.22.44 (partner-less reactions T-pose), 0.18.16 (drawn body vs view anchor), DESIGN_DOC
  [COMBAT DESIGN] ("no finisher animations UNLESS the enemy is crawling away").
- Playbook: ch01 (the head is the user's), ch18 (third-person games: keep third person), INPUT-011 (chords: resolve what a press means per hand,
  in one table), HAND-017 (one hand owns).
