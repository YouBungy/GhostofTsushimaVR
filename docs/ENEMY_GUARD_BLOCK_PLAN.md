# Enemy guarding and block reactions in VR: the plan, revised before hand-off

Written 2026-10-31 by the second Claude thread. Replaces §5 of `docs/PARTICLES_RIGHT_EYE_HANDOFF.md` (2026-10-29, an evaluation frame written
before the implementing thread's idea arrived). Sources: BUGLOG 0.18.67-0.22.45 (the guard / parry / spark history), `docs/COMBAT_FINDINGS.md`
sessions 31-32 (the hit record is downstream of the block decision; the decision is made at the contact), 0.22.62-0.22.64 (stance specials and
Ghost Stance: the game's own attack actions launched with your arms), 0.22.59 (the kunai's script traced native by native). Tags: `[LOG]` recorded,
`[RE]` static reverse engineering in the findings, `[INF]` inference.

## 0. Where it stands (0.22.76)

- **Guard decision** is the mod's: a blow on an enemy whose game guard flag is up (`+0x14C bit 0`, never mid-attack) is guarded; `enemy_guard_bypass_pct`
  (40) slip through; a heavy breaks it `[LOG 0.22.44]`.
- **Block reaction**: the outside replay of the enemy's "Blocked" clip is **off** (`enemy_guard_replay 0`) - with a timing learned on another type it
  T-posed the dual swordsmen and made the spearmen hop back at every blow `[LOG 0.22.45]`. A guarded blow is sent as the game's own **BLOCKED record**
  when one has been captured (`cbt_rec_blocked`) - **none has been captured yet**; until then the guard is **the clang alone**.
- **Spark**: never found. Seven particle-start paths hooked in flat saw no start at any block `[LOG 0.20.0, 0.22.28-29]`; Jin's "spark" systems were his
  feet's dust. The engine's effects are expression / event driven: the contact spark is a persistent weapon system *told* "impact", not started.
- **Guard stance**: enemies decide defence when **Jin's attack animation starts** - which VR blows never do (0 of 38 attack starts in VR) `[LOG 0.22.42]`.
  So in VR enemies rarely raise guard against you; what guarding exists is the mod's own flag test.
- **Parry** (Jin defending) works through the game's own path and has had six revisions of polish (0.22.47-0.22.53) - not part of this plan.

## 1. What changed in my assessment, and why

1. **The BLOCKED-record route is weaker than §5 said.** Session 31 `[LOG 0.18.78]`: records composed as blocked (`+0x34 -1, +0x3C |= 1, +0x40 9`) at
   HitProc gave "no spark / clang / recoil, and the attack kept producing records - the attacker never learned it was blocked". Session 32 `[RE]`: the
   record is **downstream of the decision**; the decision is made at the contact: `Contact 0x870570(comp, attack, contact, ?, result)` ->
   `Outcomes 0x86EC80` -> the first outcome code the attack's reaction table supports (`AtkL 0x872120`, table at comp+0x5B0) -> `0xC7E2F0` writes the
   result, **`0x872350` adds the attacker's reaction, `0xC7D160` picks the spark / clang tables** (codes 10 / 11 against the player). Code **9 = block**
   when the victim carries the guard status (`0x589170(victim, 0x10, 0x25bd552ce3d14b)`) and `GuardEval 0x87A600` returns 0. A pre-composed BLOCKED
   record skips all of that: no enemy reaction action, no spark, no clang table. **Capturing a real BLOCKED record is still worth one flat session**
   (it is cheap and it tells us what a real block's record carries), but it should not be the plan's spine.
2. **The spine is the contact.** The enemy's own block reaction is an action the game launches from the outcome (`DefSet cb+0x10D0` `[LOG 0.22.28]`), and
   "sounds / particles authored in that action's clip fire by themselves" `[LOG 0.19.90-0.19.92]` - the spark and the clang come **with** the reaction when
   the game resolves code 9. So the robust design is: **give the game the VR blow as a contact, let `Outcomes` decide**, and the type-correct block
   animation, spark and clang are the game's. No per-type timing files, no replay, no spark RE.
3. **Guard stance needs a telegraph, not a flag.** The AI raises guard when it sees Jin's attack *start*. Setting `+0x14C bit 0` or the guard status
   ourselves gives an invisible guard (the status is the guard animation's window tag). The lever we now have and did not in October 29's frame: the
   stance / Ghost work launches **the game's own attack actions with your arms kept** (`fp::animUntil` not taken, the katana yours, the policy in
   `stance.h`) `[LOG 0.22.62-64]`. A VR swing can therefore **launch the game's light-attack action as a telegraph** so the AI defends as on flat.

## 2. The design: telegraph by the game's action, contact by your blade

```
swing starts (speed > threshold toward an enemy in range)
  -> launch Jin's light-attack action for that direction (as a stance special does), arms + katana yours   [telegraph: the AI decides guard / dodge / parry]
  -> suppress the ACTION's own hit (its contact records never reach HitSubmit; its root motion / lunge off as the stance kick's policy)
your blade meets the enemy (the mod's contact test, as today)
  -> Contact(JinMelee, attackObj, contact, ?, result) with the launched action's attack object and the real contact point / normal / direction
  -> Outcomes: 9 block (guard status up) / 10-11 (parry by the enemy, if its type can) / hit -> the game plays the enemy's own reaction, spark, clang,
     damage, stagger; a heavy's attack object breaks guard by the game's own table
```
- **No enemy parries (owner).** The game's outcome table can resolve a contact as 10 / 11 (the enemy parries Jin, with Jin's parried reaction
  `SetState(3)` and the enemy's counter window). The owner wants enemies to **dodge or block only**. Two layers, both cheap:
  1. **At the telegraph:** the AI's dodge is its reaction to the attack start (it moves, so no contact happens) - allowed as is. Nothing to do.
  2. **At the contact:** after `Outcomes` picks the code and before `0xC7E2F0` / `0x872350` apply it, a code of 10 or 11 with Jin as attacker and an
     enemy as victim is **rewritten to 9 (block)** when the enemy's guard status is up, else to the plain hit - so the enemy blocks with its own
     animation, spark and clang, and Jin never gets the parried stagger. Cleanest place: a hook on `Contact`'s result write (`0xC7E2F0`), or pick for the
     VR blow an attack object whose reaction table (`AtkL`, comp+0x5B0) lists 9 and hit but not 10 / 11 (R1 logs each light attack's table - if one
     such definition exists, no rewrite is needed). Log `GUARD/s: parries rewritten to block N`. Setting `enemy_parry_allowed` 0 (default) / 1.
- The mod stops deciding "guarded"; `enemy_guard_bypass_pct` goes (the game's AI already has its own guard-break and stamina rules).
- The attacker's reaction (`0x872350`: Jin's recoil / clash animation) is not played on your arms (policy: arms yours) - its *events* (clang on Jin's
  weapon sound object) still fire, as the stance specials showed.
- Fallback per step: if the action launch is refused (busy, standoff, no stance), contact without a telegraph (today's behaviour, the game's guard
  status whatever it is); if `Contact` cannot be fed (attack object missing), today's copied-record path.

## 3. Research (one flat session + one simulator session; the kunai's method)

- **R1 - the contact call.** Hook `Contact 0x870570` and `Outcomes 0x86EC80` in flat during 20 blows on a guarding swordsman: log comp / attack object
  (its definition pointer, `AtkL` table at comp+0x5B0) / contact struct fields (point, normal, direction, time, flags) / the chosen code / the result
  block. This gives the exact arguments to reproduce. Also log `0x872350` and `0xC7D160` to see the reaction and spark / clang selection per code.
- **R2 - the attack object for a VR blow.** The stance work has the light / heavy launch ids and `ACTLOG`; the kunai work read attack definitions from
  the script pool. Find Jin's light-attack *attack object* (the `attack` argument of Contact - most likely the launched action's interaction, `+0x580 /
  +0xEE8` definition `[RE]`) so a VR blow can present itself as that attack.
- **R3 - suppressing the telegraph's own hit.** The launched action produces contacts on its own hit frames; HitSubmit's wrappers `0x84CE60 /
  0x85A490` and their callers are known `[RE session 32]` - a hook that drops records whose attacker interaction is the telegraph action (and keeps
  ours). Test on flat with the pad script: launch a light attack with the drop on - no damage, the enemy still guards.
- **R4 - the BLOCKED record capture** (cheap, parallel): `cbt_rec_blocked` from one real block in flat, for the record's contents and as the last fallback.
- **R5 - the guard-state writer** (only if R1-R3 fail): data breakpoint on `+0x14C bit 0` / the status hash write when an enemy raises guard.

## 4. Implementation (`guard.h`, pure core + glue), after R1-R3
- Core: swing detection toward an enemy (the throw core's velocity window and the stance core's facing logic), the telegraph decision (not while a
  stance move / Ghost / parry window / standoff / riding), the contact hand-off (which attack object, heavy vs light by swing speed), the fallback
  ladder. Tests: telegraph only on a real swing (never on a sheathe / wipe / flame drag), one telegraph per swing, no telegraph during stance moves,
  the drop filter keeps our contact and drops the action's.
- Glue: `forcePress`-free launch (the action launch path the stance specials use), the HitSubmit drop filter (R3), `Contact` call on the game thread
  at our contact tick, logging `GUARD/s: telegraphs, contacts, outcomes 9 / 10 / 11 / hit, refused`.
- Settings: `enemy_guard_mode` 0 = today, 1 = contact only, 2 = telegraph + contact; keep `enemy_block_game_record` as the fallback.

## 5. Acceptance (flat first, then headset)
- Flat with the pad script: 20 blows on a swordsman -> the game logs code 9 on the guarded ones, the enemy's own block animation plays (no T-pose,
  no hop-back on spearmen), spark + clang present, damage 0 on blocked, chip where the game chips; a heavy breaks guard by the game's rule.
- Headset: enemies raise guard against your wind-ups as on flat; blocked blows look and sound like flat; no double hits (telegraph suppressed);
  parries unchanged; GUARD/s shares logged.

## 6. For the owner - paste to the main thread
> Read `docs/ENEMY_GUARD_BLOCK_PLAN.md` - it replaces §5 of PARTICLES_RIGHT_EYE_HANDOFF.md. Two changes: (1) the BLOCKED-record route is downstream
> of the game's block decision (sessions 31-32: injected blocked records gave no spark / clang / reaction) - keep the capture as a cheap fallback,
> but build on the contact: feed the VR blow to `Contact 0x870570` with Jin's light / heavy attack object and let `Outcomes 0x86EC80` pick 9 / 10 / 11 /
> hit, so the enemy's own type-correct block animation, spark and clang come from the game; (2) enemies only guard when Jin's attack animation
> starts, so launch the game's light-attack action as a telegraph at the swing's start with your arms kept (the stance-special policy) and drop that
> action's own hit records (HitSubmit wrappers). Enemies must never parry Jin: at the contact rewrite outcome 10 / 11 to 9 (block) when the
> enemy's guard is up, else a plain hit (or pick an attack object whose reaction table has no 10 / 11); dodges at the telegraph stay the AI's.
> Do R1-R3 in flat first (§3): log Contact / Outcomes arguments and each attack's AtkL table on 20 real blows, find the attack object for a VR
> blow, prove the drop filter.

## 7. Revision after R1-R3 (2026-11-03, 0.22.117-0.22.119) - supersedes §2's contact spine
- **R1 (flat, 0.22.118):** Jin's blows never reach `Contact 0x870570` / `Outcomes 0x86EC80` - 3416 contacts logged, all enemies on Jin, none of
  Jin's (also 0.19.86: "EOUTC never fired"). That path is the NPC melee contact. `[LOG]`
- **Where Jin's outcome is decided** `[RE]`: when his attack STARTS. `0xB150C0(attacker combat object, ..., result = param 9, ...)` matches the attack
  step's reaction table against the victim's defence state (`+0x10B0`, `0x8808A0` at the victim's `+0x3E0`) and writes the code with
  `0xC7E2F0 ResultSetOutcome(result, code)` from `0xB154DD` (return `0xB154E2`); the enemy's reaction is a paired animation timed to Jin's clip.
  The only `0xC7E2F0` callers: Contact (`0x870AB6/AC9/B00`), the contact wrapper (`0x87AC71/AD70`), `0xB128CA`, `0xB154DD`.
- **R3 (flat, owner 11:29):** Jin's hit records on enemies zeroed at HitProc (Ctrl+Shift+Y) - "Ctrl shift y still had blocks, and with no damage";
  4 of 4 healths kept. The block reaction does not depend on the record. `[LOG]`
- **R2 is therefore moot:** no attack object to forge; the telegraph IS the attack the game plans.
- **Design as built (0.22.119, `guard.h` + `gdw` in gotvr.cpp, `enemy_guard_mode` 0 default / 1 on):** at a recognised swing toward an enemy within
  `enemy_guard_range_cm` (350) / `_deg` (60) that is not attacking and that the game may judge, press the game's light attack (X, `enemy_guard_press_ms`);
  zero the hits of that attack (Jin the attacker, an enemy the target, not ours, within `enemy_guard_window_ms` 900 and no later action launch);
  read the plan (`0xB150C0` -> `0xC7E2F0` at its call site, Jin's own attack only); at your blade's contact on that enemy: 9 / 5 = blocked (no
  damage, the game's reaction, block rumble; a heavy breaks it), 7 / 8 = dodged, 10 / 11 = a block if its guard is up else a hit (never Jin's
  parried stagger), 0-4 / 6 = your blow lands; no plan yet = held up to `enemy_guard_wait_ms` (250), then today's guard.
- **The owner's policy (10:36 / 11:34):** the game decides only while the enemy is not attacking and not between your block / parry of its attack
  and our dodge (the anti-stun-lock roll) - `gdg::Gate`, `enemy_guard_post_parry_ms` (4000) if no dodge comes; in that phase no guard of any kind
  (your open blows, then our dodge). The light attack is pressed only with an enemy around you in those conditions.
- **Open:** whether the press's root motion moves Jin; whether a zeroed hit's flinch doubles with your blade's on a planned hit; the plan's victim is
  not read (the telegraph's target is assumed); a source rewrite of 10 / 11 is not done (the reaction animation is matched before the write).
