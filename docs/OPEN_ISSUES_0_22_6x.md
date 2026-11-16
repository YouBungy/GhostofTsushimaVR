# Four open issues after 0.22.60-0.22.64: causes and fixes

Written 2026-10-30 by the second Claude thread from GitHub main `78435aa` (0.22.60 - the newest pushed; the stance / flame /
blowgun / ghost code of 0.22.61-0.22.64 is NOT on GitHub, so those are read from the research notes
`claude/stance-r0-r2.md`, `claude/throwables-r0-r1-r3.md`, `claude/ghost-stance-r1-r2.md` and the briefs) and the game's string
table. **Push 0.22.64 first** - two of the four cannot be verified against code I can see. Tags as before.

---

## 1. A stance cancel released under 250 ms gives a plain heavy

**Why.** R2 measured it: "Letting Y go always plays an attack" - Y held < ~250 ms = the plain heavy `9600081C23BEC5CA`,
held longer = the special at ~580-625 ms `[stance-r0-r2 R1/R2]`. The VR "cancel" (the left hand closing on the hilt
during a hold) is implemented as *release Y early*, so the game answers with whichever attack the hold length maps to.
The game has no silent let-go of a held heavy on this path; `stance_min_hold_ms` (450) only guarantees the *special*
for short pulls, it cannot make a release do nothing.

**Fix: cancel by the game's own cancel, not by releasing Y.** Flat test with the pad script (5 minutes), Y down and at
+150 ms one of:
1. **a stance change to the SAME stance** (RT + the current stance's face button): the string `ResetNextAttackOnStanceChange`
   says a stance change resets the pending attack - the most likely silent cancel, and it leaves the stance as it was;
2. **L1 (block / parry)** - GoT lets attacks be cancelled into a guard;
3. **B (dodge)** - works on flat but moves Jin (a step), last resort;
4. the heavy-start action's own cancel event: the kunai script polled `CF92F0(0x12)` during its tag as the CANCEL
   `[throwables R5]`; the heavy start (`32A96DD3...`) likely polls the same event while tag 25 is on - sending event
   0x12 to the hero's action would be the cleanest, if the stop hook route (0.19.90 `0x8499C0` on the heavy-start
   action) does not already end it with no attack.
   Log `ACTLOG` for each: the winner is the one where **no attack launches** after Y is let go.
Then in `stance.h`: `cancel` -> keep Y down, send the cancel (1 / 2 / 4), release Y 100 ms later; a cancel that still
launches an attack is logged `STANCE: cancel played <id>` so the choice is checked in the headset.

Second part of the same bug: a hold that never reaches `stance_min_hold_ms` because the player *released the trigger*
(not a cancel) should also not give the plain heavy - the core already keeps Y down to 450 ms; make sure a release at
100 ms does not clear the pending hold before the 450 ms timer fires (test: a 100 ms pull -> the special, never the heavy).

## 2. The flame's "lit" window is a fixed 2.8 s, so a long burn is misjudged

**Why.** The lit state is a timer started at the ignite (the research did not find the game's flag), so after 2.8 s the
mod thinks the blade is out: a second drag is accepted (another oil spent on a burning blade) or, if the gate is the
other way round, refused while the blade is actually lit. The real duration depends on the Charm of Steadfast Fire
`[fextralife]` and is seconds longer.

**Fix: read the lit state from the blade's own fire, not a clock.** Two sources, use the first that works:
1. **The burning particle system on the sword.** The ignite starts `FireSwordSpray` (the pour) and `BurningBlade` (the
   loop) on the sword joint; the pooled psys start `0x7431A0` is already hooked (SPARK2) - record the system started on
   the sword's joint (591 / 637) within 1 s of the ignite whose definition name hashes to `BurningBlade`, and watch its
   lifetime: `lit = that psys is alive` (its stop / free: the psys free path the R6 FX ring logs, or its +0x38 parent
   going null). This also gives `FLAME/s: lit 6.4 s left` for free (its remaining lifetime if the system exposes one).
2. **The hero's timer.** The ignite script sets it through a native (trace the script's natives after R1, as the kunai
   script was traced with the VM call opcode `0x711FE0`); the one that takes a float of seconds is the duration; its
   target field on the hero counts down - a data breakpoint there once.
Then: `flame_relight` (0 default): while lit, the gesture is refused with the tick (no oil spent); if the owner wants
the game's own re-light rule, 1 lets it through.

## 3. The blowgun's dart count is not wired

**Why.** `darts` comes from the same stub as the bow's `bowArrows{99}`; the game refuses the shot by itself, so the mod
lets the player breathe and "fire" into nothing.

**Fix: the inventory table found for the kunai.** `Inv_Data 0x523D00(0x141CE05C8)` -> the mode's table (normal mode
`+0xC28`), `count[item] = *(int *)(table + 8 + item * 4)`; the kunai is item **15**, capacity `Jin+0x40D8[item]`
`[throwables R5, LIVE]`. The darts (and the arrows) are other items of the same table:
1. In flat, with the HUD showing the dart count, scan the table for the entries that fall by one per shot - poison
   dart, hallucination dart (and the arrows, the bomb, the firecracker while at it); write the indices into
   `inv::item` (`INV_KUNAI 15`, `INV_DART_POISON`, `INV_DART_HALLU`, `INV_ARROW_*`, ...).
2. The selected dart: the ranged-ammo selection (`u_action_rangedammo1-4` is the input; the current kind is what the
   HUD icon shows - or take `darts = max(count[dart items])` and let the game's own refusal cover a 0 on the selected
   one, logging it).
3. Wire `blow::In.darts` (and fix `bowArrows` the same way - the bow's refusal "no arrows" then works too, and the arrow
   icon beside the hand can show the real number).
Read it once per game tick as the kunai stock is (`thrKStock`, 0.22.59).

## 4. The kunai: the grip, and the "vanishing" kunai

### 4a. The grip
- The held kunai sits `throw_held_fwd_cm` along the grip's forward (`heldM`: the controller's grip matrix, rows
  forward / left / up) `[CODE L10489]`. A kunai is held blade-forward in a fist with the ring at the little-finger end;
  the Touch grip pose's forward is the controller's pointing line, which is ~60 deg off the fist's "stab" line, so the
  entity points up-and-out of the fist. Make the held transform a full per-item grip (as the arrow's: `bow_arrow_*`
  offsets with Ctrl+Alt hotkeys): `throw_kunai_pitch_deg` (about the grip's left axis), `throw_kunai_roll_deg`,
  `throw_kunai_fwd_cm`, `throw_kunai_up_cm`, tuned once in the headset, and a `pinch_blade` finger pose instead of the
  fist (the fingers currently close on nothing).

### 4b. Why it "vanishes" (two mechanisms - tell them apart with the log)
1. **A held kunai is not drawn at all.** 0.22.60: "the game does not draw a kunai that has not been launched" - the
   arrow class only renders once vtable +0x178 (the launch) moves it into the active list `[throwables R4; BUGLOG
   0.22.60]`. So Jin never visibly holds one; what the owner sees appear is the *launched* kunai ~0.5 s later (game
   mode) or at once (direct). That reads as "it vanishes / appears from nowhere".
   **Fix - the game's own hand prop, not a spawned arrow.** The quick-fire spawns its kunai "at the hand prop's matrix"
   `[R5]`, i.e. the game already has a kunai model in Jin's hand during the wind-up: a **gear item on the hand socket**
   (Jin's holder lists 20 items, "the weapon in the right hand on 637"), hidden / shown by the gadget animation window
   (`SET_GADGET_HIDDEN`, `IS_GADGET_HIDDEN`, `RESET_HIDDEN_GADGETS`, `PUSH/POP_GADGET_ANIMATION_WINDOW`, `RHandGadget` /
   `LHandGadget`). Find it: `KIDS` + `Ent_SetParent` logging during one flat RB wind-up (which entity becomes visible on
   which joint, ~0-500 ms after RB), then while a hand holds a kunai in VR: un-hide that gear item (`SET_GADGET_HIDDEN`
   false / the flag the window sets) and pose its joint to the grip transform of 4a; hide it again on the throw
   (the launched kunai takes over) or the put-back. No spawned held entity at all - `held[]` / `park()` go away.
   **Fallback if the prop is a model swap rather than a hidden item:** launch the held entity with kept speed 0 and
   gravity 0 (`+0x650 = 0`, `+0x378 = 0`, the solve then gives velocity 0), which puts it in the active (drawn) list, and
   keep pinning it to the hand each tick as now; on the throw write the velocity and restore gravity. Watch for the
   active-list entity hitting things (a hit test on a 0-velocity kunai should be nothing, but log `HitByDart`-style
   events near the hand).
2. **A flying or held entity is reclaimed.** The player-arrow class comes from a pool; a new spawn can recycle the
   oldest entity. `kunaiEnt()` drops a `held[]` / `parked[]` pointer whose entity is no longer a kunai `[CODE L10495]`,
   but a kunai *in flight* that the pool recycles for the next take simply disappears mid-air, and a held one that is
   recycled by a later throw's spawn vanishes from the hand. Tell it from 1: `THROW KUNAI/10s` already counts
   "kunai from your throws" - add "entities reclaimed while held / in flight" (the entity's vtable or +0x18 changing
   under a pointer the mod still holds). If it fires: never spawn per take - with 4b.1 the held one is the gear prop,
   and the thrown ones are spawned only at the release (as the quick-fire does), at most `multi` per throw; park
   nothing.
3. **The direct kunai starts from the floor / far away** (owner's "they keep throwing from the floor"): 0.22.59's
   direct mode spawns at your hand; if it still happens, `THROW KUNAI DIRECT` logs the spawn matrix - check it is the
   grip, not the parked position (`park()` moves the entity 1 m under Jin; a reuse that fails the 50 cm check spawns
   fresh, but a reuse that *passes* while the parked entity was moved by physics would start low).

## 5. Order
1. Push 0.22.64. 2. Blowgun darts + bow arrows from the inventory table (§3, an hour). 3. Flame lit from the psys (§2).
4. The stance cancel test matrix (§1, flat, 5 min) and the fix. 5. The kunai hand prop (§4b.1) - the one that changes
what the owner sees; the grip offsets (§4a) once it is visible.

## 6. For the owner
> Read `docs/OPEN_ISSUES_0_22_6x.md`: §1 cancel via the game's own cancel (same-stance switch / L1 / event 0x12), not an early
> Y release; §2 lit = the BurningBlade psys alive, not a 2.8 s clock; §3 darts and arrows from the kunai's inventory table
> (`Inv_Data`, item index per ammo); §4 the held kunai is never drawn (un-launched arrows don't render) - show the game's
> own hand-socket gear item instead, and count pool reclaims. Push 0.22.64 to GitHub.
