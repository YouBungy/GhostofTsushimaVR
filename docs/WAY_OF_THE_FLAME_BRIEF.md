# Implementation brief: Way of the Flame ("divine fire") in VR - the left hand drags along the blade to light it

Written 2026-10-29 by the second Claude thread for the implementing thread. Sources: the game's string table, the
throwables brief (quick-fire ammo natives, `IS_QUICK_FIRE_AMMO_AVAILABLE` / `CURRENT_QUICK_FIRE_AMMO`), the blade-wipe brief
(the blade-rail gesture machine), `sword.h` (two-hand hold, rails), BUGLOG 0.19.90-0.19.92 (action events fire with the
pose overridden), the flat mechanics online (§7). Tags as before.

**Owner's spec.** If divine fire is available: grip the blade with the LEFT hand, drag the hand along the blade -> the
sword ignites; the left hand then detaches (it is never held to the blade afterwards).

---

## 0. What it is in the game `[REF; GAME strings]`

- The Iki Island mythic technique **Way of the Flame**: "sets your katana on fire that inflicts damage over time on your
  enemies" `[gamepressure]`; it **costs Incendiary Oil** (a consumable with upgradeable capacity) and on flat you equip it
  and "just press **R1** to ignite your blade" `[dbltap]` - i.e. it is a **quick-fire gadget**, the same slot as the
  kunai. Time-limited; the Charm of Steadfast Fire "greatly increases the length of time you can use the Way of the
  Flame" `[fextralife]`. Jin's flat animation is the gesture the owner describes: the left hand pours the oil along the
  blade.
- Strings: `SelectWayOfTheFlame` / `u_action_selectwayoftheflame` (the selection input), `AmmoFireBlade` (the oil),
  `FireBlade`, `BurningBlade`, `FireSwordSpray` (the blade's fire effects), `FireBladeKill`, `KillWithFireSword`,
  `KillWhileBurning`, `BurningEnemyFearChance`, `Ignite`, `InvestIgniteEnemies`, `StokingTheFlame` (a related charm).
- So "divine fire available" = **Way of the Flame unlocked (equippable) AND Incendiary Oil > 0**, and lighting the
  blade = **select Way of the Flame as the quick-fire gadget, press R1**. The game spends the oil, lights the blade for
  its duration, and applies the burn through its own hit path.

## 1. Availability (reuse the throwables brief's R0 - the same natives)

- Oil count: `CURRENT_QUICK_FIRE_AMMO` / `IS_QUICK_FIRE_AMMO_AVAILABLE` with the Way-of-the-Flame kind (or the
  `AmmoFireBlade` ammo entry; the `HeroQuickFireAmmoChanged` event keeps a cached count).
- Unlocked: the quick-fire selection list contains it (`EQUIPPED_GADGET_KINDS` / `GADGET_KINDS_FROM_SLOT`), or the
  hero-upgrade task for the technique (the task-state table walk, 0.22.46) - whichever R0 finds first.
- Not available = the gesture does nothing: no rail, no rumble, no event (the bow's "no arrows" rule). Log once per
  session why (`FLAME: not available - no oil / not unlocked`).

## 2. The gesture (a blade rail, as the wipe - but the LEFT hand is the thing on the rail)

- **Grab the blade:** blade drawn and in the right hand; the left grip closes within `flame_grab_cm` (6) of the blade's
  line **beyond the guard** (between guard + 8 cm and tip - 5 cm). This is distinct from the two-hand hold, which is the
  left hand at the **hilt** (`sword.h` two hands: "bring the left hand to the hilt and squeeze its grip") - the guard
  is the boundary, with 3 cm of hysteresis either side so a hand sliding from hilt to blade does not flicker between
  the two.
- **On the rail:** while gripped, the left hand's drawn position is constrained onto the blade line (lateral offset
  removed, as the wipe does for the crook); progress `p` = the hand's travel along the blade from where it gripped,
  signed (either direction counts - Jin pours base-to-tip, but the owner should not have to remember).
- **Ignite:** |p| >= `flame_drag_cm` (25) within `flame_drag_ms` (1500) of the grip, hand still within `flame_leave_cm`
  (10) of the line -> **fire** (§3), and the rail releases: the left hand is free at once (the "detaches"), a strong
  pulse in the left hand (0.8 / 60 ms) and a lighter one in the right (the blade "catches"), then a faint continuous
  crackle in the right hand while the blade burns (optional, `flame_haptic_crackle`).
- **Slip / give up:** the hand leaves the line by > 10 cm, the grip opens, or 1500 ms pass with |p| < 25 cm -> the
  rail releases with no fire (a refusal tick only if oil was available).
- **Never while:** sheathed, the blade on the sheath rail, the wipe rail engaged, the two-hand hold active, riding,
  flat contexts; and not while the blade is already burning (R2 tells the duration; re-lighting mid-burn is the game's
  rule - if R1 during a burn re-spends oil on flat, mirror that only if the owner wants it).
- INI: `flame_gesture` (1), `flame_grab_cm`, `flame_drag_cm`, `flame_drag_ms`, `flame_leave_cm`. Playbook INPUT-012: the
  acquisition term is the grip ON the blade (not at the hilt), the cap is the 1.5 s window, the failure is a silent
  release.

## 3. Lighting it - the game's own R1, with the quick-fire slot handled

1. Remember the current quick-fire selection (`CURRENT_QUICK_FIRE_AMMO` / the selected gadget kind).
2. Select Way of the Flame: `u_action_selectwayoftheflame` - on the pad, hold R2 + the D-pad direction the game assigns
   it (R1 / R2-hold + D-pad is the ghost-weapon selector `[REF HyperX, throwables brief]`; R0 confirms the direction),
   or the native behind `SelectWayOfTheFlame` if the pad chord is awkward mid-fight.
3. Press **R1** (quick-fire) for 40 ms. The game spends the oil and lights the blade: `FireSwordSpray` / `BurningBlade`
   are the sword's own effects, parented to the sword joint - and the VR katana IS the game's sword object moved by the
   mod (joint 591), so the fire rides your blade with no extra work. Verify once (R1).
4. **Jin's ignite animation:** the arms stay yours (`mythic_game_arms`-style 0) - your drag was the animation. The
   action's events (the spray VFX, the sound) still fire with the pose overridden (BUGLOG 0.19.90-0.19.92: particles and
   sounds authored in an action's clip fire by themselves). If the ignite action also has a short "no attack" window,
   it is the game's and short.
5. Restore the previous quick-fire selection (so the kunai gesture's R1 still throws a kunai). If the game refuses the
   selection or R1 (no oil after all, locked), log `FLAME: refused (<why>)` and give the refusal tick.
6. **The burn on VR blows:** the mod's blows go through the game's hit path with a copied record; whether the record
   carries the "fire blade" property that sets `Burning` on the enemy is R3's question. If a VR blow does not ignite
   the enemy while the blade burns, add the ignite at the blow: the native behind `Ignite` / `InvestIgniteEnemies`
   with the game's `BurningEnemyFearChance`, or copy the fire-blade dword from a flat hit record taken while burning
   (the `BLOCKREC DIFF` tooling) into the VR record while the blade is lit.
- Lit state for the mod (haptics, "not while burning", HUD): `BurningBlade` psys alive on the sword, or a hero flag
  found at R2; expose `flame::lit()`.

## 4. Decision core (`flame.h`, pure, self-tested)
```
namespace flm { struct Cfg { float grabCm = 6, leaveCm = 10, dragCm = 25, guardCm = 8, tipCm = 5, hystCm = 3; int dragMs = 1500; };
  struct In { float hand[3]; bool grip; float guard[3], tip[3]; bool drawnInRight, twoHand, onSheathRail, onWipeRail, lit, available; u64 t; };
  struct Out { bool onRail, ignite, released; float p; float railPos[3]; float pulseL, pulseR; const char *ev; };
  struct Sys { int st; float p0, p; u64 t0; void step(const In &, const Cfg &, Out &); }; }
```
Tests: a grip at the hilt never engages; a grip 20 cm up the blade does; 25 cm of travel in 1 s ignites once and
releases; 20 cm in 2 s releases without fire; leaving the line 12 cm releases; not available = nothing; lit = nothing.

## 5. Glue
- `vrinput.h` gameplay context: run the core with the katana's guard / tip points (the sword rail already has the
  blade's tip and direction, `sword.h` "while drawn, the blade's tip and direction in world units"); the left hand's
  constrained position goes through the same path the two-hand hold uses for the left fist.
- The selection + R1 + restore sequence as one `flame::ignite()` on the game thread, fail-closed on every native.
- `FLAME/s`: gestures, ignites, refused (why), lit seconds, VR blows that ignited enemies.

## 6. Research (flat + simulator, one session)
- **R0 - availability + selection:** the oil count and the unlock through the quick-fire natives (shared with the
  throwables R0); the D-pad direction for Way of the Flame in the owner's loadout; whether selection persists.
- **R1 - the fire on the VR blade:** light it on flat with R1 and watch which object the `FireSwordSpray` /
  `BurningBlade` systems attach to (the SPARK2 hooks + KIDS show the parent / joint); then in VR with the gesture.
- **R2 - lit state and duration:** find the flag / timer (hero field written at ignite, cleared at the end; the charm
  scales it); log it as `FLAME/s: lit 9.2 s left`.
- **R3 - the burn on VR blows:** hit an enemy with the lit blade through the mod's blow path; does `Burning` start on
  the enemy, does `KillWithFireSword` count? If not, §3.6.
- **R4 - sheathing while lit:** what the game does (extinguish? keep burning in the sheath?) and mirror it in the mod's
  sheathe (no fire effect inside the sheath).

## 7. Sources
- dbltap, Way of the Flame location / how to use ("press R1 to ignite your blade", costs Incendiary Oil, capacity upgradeable):
  https://dbltap.com/posts/way-of-the-flame-ghost-of-tsushima-location-how-to-get-the-flaming-sword-ability-01eedyw8fbwm
- gamepressure, mythic techniques (katana on fire, damage over time): https://gamepressure.com/ghost-of-tsushima/mythical-techniques/z2d752
- Fextralife, Charm of Steadfast Fire (extends the flame's duration): https://ghostoftsushima.wiki.fextralife.com/Charm+of+Steadfast+Fire
- Sportskeeda, unlocking Way of the Flame (The Undying Flame mythic tale, Iki): https://sportskeeda.com/esports/how-unlock-way-flame-mythic-technique-ghost-tsushima
- gamerguides, The Undying Flame walkthrough: https://www.gamerguides.com/ghost-of-tsushima-directors-cut/guide/mythic-tales/kamiagata-region/the-undying-flame
- Mod: THROWABLES_IMPLEMENTATION_BRIEF.md §1 (quick-fire natives), BLADE_WIPE_AND_BOW_BRIEF.md §1 (blade rail), `sword.h` (two-hand hold at the hilt,
  blade tip / direction), BUGLOG 0.19.90-0.19.92 (action events fire with the pose overridden), 0.19.91 (the VR katana is the game's sword object).
- Playbook: INPUT-012, HAND-013 / HAND-017, ch02 hysteresis.
