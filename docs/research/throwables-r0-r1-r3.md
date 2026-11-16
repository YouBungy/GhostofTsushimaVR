# Throwables research: R0 (ammo reads), R1 (what R1 does), R3 (the drop), R4 (a kunai of our own, 0.22.58), R5 (the kunai counter and the whole throw, 0.22.59)

Flat research session for `THROWABLES_IMPLEMENTATION_BRIEF.md` §8, 2026-10-28, on the owner's PC (flat play, `debug_throw_research=1`,
test presses through the virtual pad from `GoTVR\thrr.cmd`). Logs: `thrr_run2..5` (flat), `thr_vr_run1..4` (VR, OpenXR Simulator with
scripted hands). Tags: `[DECOMP]` read in the exe, `[LIVE]` seen in a run, `[INFERENCE]` reasoning.

## How the script natives were found

The exe registers its script natives at static init (0x1400E7060 and the functions after it): a record with the name string at
`record+0x18` and the handler (a small thunk `(ctx, args, flags)`) or, for properties, a setter / getter pair beside it. A name's
record is found from the string's one xref; the handler is the `lea rax, [fn]` stored into the same record `[DECOMP]`.

| Native | Handler / body | What it does `[DECOMP]` |
|---|---|---|
| `CURRENT_QUICK_FIRE_AMMO` | getter 0x8E27A0, setter 0x8F67E0 | returns the global at **0x1CE2D44** in single player (0x1CE5034 in another mode) |
| `IS_QUICK_FIRE_AMMO_AVAILABLE` | getter 0x8E7200 | equipped kind 0x2B, a speed test, a cooldown at this+0x1680 |
| `PREFERRED_QUICK_FIRE_AMMO` | 0x8E7EF0(this, slot) | slot -> ammo kind table 0x1417F6620 |
| `GET_QUICK_FIRE_TARGET` | 0x8E8600 -> 0xA6A2D0 (the target manager at this+0x8D0) | only ammo kinds 0x12, 0x14, 0x19 |
| `CRAFT_ITEM_COUNT_CUR` | 0x8E37B0(this, item, mode) | `this+0x40D8[item]`, item < 0x13 (`this` = Jin, `[LIVE]`) |
| `RANGED_GADGET_EQUIPPED`, `EQUIPPED_GADGET_KINDS` | 0xB0DAA0, 0xB0DA30 | a character's gadget holder: list at +0x40, count +0x48 |
| `DROP_GADGET` | 0xB0BE80(holder, slot) | unparents the slot's item and flags it and its children |
| `GET_GADGET_IN_SLOT` | 0xB0BFA0(holder, slot) | unparents the slot's item and gives it a physics velocity (1-5 m/s from its offset) |
| `AIM_AT_TARGET` | 0x873070 (the bow's) | target descriptor types (0x884D60): 0/1/7-10 entity +0x38; 2 world point +0x50; 3 entity + local offset; 5/6 entity (or its joint +0x34) + offset +0x50 |

## R0 - ammo reads

- **The selected quick-fire item** is the global at 0x1CE2D44 `[DECOMP]`, and switching with the game's wheel (hold RT + D-pad) changes it
  `[LIVE]`: D-pad left = **18 (0x12, the kunai)**; D-pad right = 20 / 21 (a gadget with 5 in stock); D-pad up = an item with 0.
- **The kunai count is not found yet.** Throws with the HUD count known (4 -> 3, 3 -> 2, 2 -> 1; the firecracker 5 -> 4) were compared
  byte / short / int / float over Jin (32 KB), every object Jin points to (first 4 KB), Jin's 20 gear items (8 KB each) and what they point
  to, and the two quick-fire objects (32 KB each): no location fell with the count twice `[LIVE]`. `CRAFT_ITEM_COUNT` (Jin+0x40D8) did not move.
  The getters `IS_QUICK_FIRE_AMMO_AVAILABLE` / `CURRENT_QUICK_FIRE_AMMO` were never called in play (their hooks counted 0).
- So phase 1 runs with the count unknown (-1): the take is allowed and **the game's own throw decides** - with no kunai the game spawns
  nothing and the mod logs it (`THROW KUNAI: no kunai came from the game within 1.5 s ...`, seen `[LIVE]` once the tests used the last one).
  The bow's `bowArrows{99}` stub is unchanged for the same reason.
- Next step for R0: a hardware write watch on the kunai count once one candidate address exists, or follow the quick-fire's own decrement
  from the spawn's call chain (0xBAB580's caller 0x986910 <- native 0xD09F10 <- the script VM 0x711FE0).

## R1 - what the quick-fire (RB) does

- **Not AIM_AT_TARGET, not a CMissile.** No AIM_AT_TARGET call and no CMissile in any throw `[LIVE]`.
- **The kunai is the player arrow class** (vtable 0x1262760, class 33, built by 0xBA8A20), spawned ~515 ms after RB (the quick-fire
  animation), **one per kunai of the multi-kunai upgrade** (3 here: +515, +594, +672 ms) `[LIVE]`.
- The spawn is a script native (handler 0xD09F10 -> 0x986910 -> **0xBAB580(ammo index, transform)**): the projectile is instanced at a
  socket entity's world matrix, then `Ent_SetParent(kunai, none, 0xF)` lets it go `[DECOMP + LIVE chain]`.
- In flight (60 ms after the let-go): target descriptor at **+0x670, type 2 (a world point)**, one per kunai; kept launch speed **+0x650 =
  25 m/s**; velocity **+0x1E0** (25 m/s) `[LIVE]`. ~25 m/s average over the first 0.4 s, ~0.4 m of drop. They stop on impact
  (~1.3 s, `Ent_SetParent(none, 0x1E)` and two class-258 entities).
- No prop was attached to Jin's hand during the throw (KIDS, Ent_SetParent) - the kunai exists only once it is launched `[LIVE]`.
- A gadget (the D-pad-right item) thrown with RB: no arrow class, no AIM_AT_TARGET; its own path (not followed further - phase 2).

## R3 - the drop

- `DROP_GADGET` / `GET_GADGET_IN_SLOT` act on a character's **gear** (Jin's holder lists 20 items: the katana on joint 10, the bow on 5 /
  639, the quiver, the weapon in the right hand on 637 ...). The game itself called `DROP_GADGET` only on enemies' holders (slot 54 - most
  likely their weapon when they die) `[LIVE]`. Neither makes a live smoke bomb at your feet. Calling them on Jin's holder would drop his
  gear, so they were not called.
- **Conclusion:** the gadget "drop" (phase 2) is the game's own throw aimed at your feet, as the brief's fallback says.
- LT (L2) with a gadget selected aims the **bow** (slot 10 moved from joint 5 to the left hand, 639) - L2 is the bow's aim, not a gadget aim.

## What this changed in the design

- The kunai is steered **after** the game launches it (gotvr.cpp `thrk::`), not through AIM_AT_TARGET: for the first 4 game ticks its
  velocity (+0x1E0) is turned onto your throw (a multi-kunai's fan kept), its speed and kept speed (+0x650) scaled by your throw, and its
  target point (+0x670, type 2, written in place - no new descriptor, no reference counting) moved onto your line 30 m out or onto the chest
  of the enemy you meant (followed for 1.2 s through the strike registry's weak handle). VR test (simulator, scripted throw): the three kunai
  were turned 5-26 deg onto the throw, 25 -> 15-20 m/s `[LIVE]`.
- The ~0.5 s from your release to the kunai is the game's quick-fire animation. The kunai starts at the game's socket (logged: 76-165 cm from
  your hand), not at your hand.
- The gadget grab moved behind the lower back (owner, 2026-10-28), so the brief's left-hip sheath conflict is gone.

## R4 - a kunai of our own (0.22.58, for throw_kunai_mode = direct)

Flat research session 2026-10-29 (logs `rs1`-`rs4`): `thrr.cmd` commands `spawn`, `launch`, `scanfn`; the script VM's call opcode traced.

- **Spawning is not launching.** `0xBAB580(index, matrix)` returns the arrow entity (class 33, or 30 / 32 for some indices, none for 21, 22, 24,
  25, 27) let go at the matrix's position - and it stays there: a velocity written at +0x1E0 is kept but never moves it (1.6 s, 0 cm) `[LIVE]`.
  The template's kept speed +0x650 by index: 0-4 and 11-14 50 m/s, 6 20 m/s (gravity 9.8), 5 10 m/s (class 30), 7, 15, 16, 18, 28, 29 none
  (gravity +0x378 -1200 = 12 m/s2) `[LIVE]`.
- **The launch is AIM_AT_TARGET's tail** (0x873070, the bow's) `[DECOMP]`: owner (0xBAC050 -> +0x5A0, a registered handle), the solve 0x8726F0
  (kept speed, gravity, position, target descriptor -> 64 bytes: the launch velocity, a gravity word, ...), vtable +0x178 (0x591DF0: moves the
  entity into the active update list - this is what makes it fly), vtable +0x220 (the target), 0xBAC130 (+0x730 / +0x720 from the solve),
  0xBA9750 (vtable +0x228 when the entity is valid). Done by us on the game thread with a type-2 target descriptor (bowaim::makeTarget):
  index 0 flew straight at 50 m/s (61 m in 1.2 s), at 15 m/s when its kept speed was set to 15 first; index 6 lobbed (20 m/s, gravity 9.8);
  index 18 at 25 m/s rose onto the solve's arc and landed 26 m out after 1.1 s; a velocity written right after the launch is kept (the flight is
  ballistic - no homing seen) `[LIVE]`.
- **The quick-fire kunai's index.** Not observed (the save has no kunai left: RB runs the quick-fire's script but nothing spawns). Taken as 18
  `[INFERENCE]`: the kunai's selected quick-fire kind is 18 (R0), 18 is the player arrow class with no speed of its own (the quick-fire's kunai fly
  at 25 m/s), and a bytecode scan for the spawn native's address (the VM embeds handlers: aligned(vm+0x10)+8) found one script loading 0x12 just
  before the call. To confirm with kunai in stock: debug_throw_research=1, RB once - the `THRR SPAWN: 0xBAB580(ammo index N)` line.
- **The quick-fire's own spawn** comes through QF_Spawn 0x986910 (its call returns to 0x98698C); returning none there is what 0xBAB580 itself does
  when its template lookup fails, and the native 0xD09F10 hands the script a null handle then `[DECOMP]`. Not yet seen live (no kunai).
- **Hazard:** spawning indices 5-7 above Jin set off fire and stalled the game thread's skinning job for ~5.6 s at a time (hang_break recovered
  each); never used outside research.
- **Natives in the quick-fire window** (RB with no kunai): 0xCEAFA0 (kind 18 and the quick-fire object -> the target manager this+0x8D0, i.e.
  GET_QUICK_FIRE_TARGET), 0xD121A0 (a 2D length), 0xD0AD40 - none of them reads a count. The kunai count is still not found.

## R5 - the kunai counter and the whole throw (0.22.59, with kunai)

Flat research 2026-10-29 with MANUAL_0004 (6 kunai) and the simulator (logs `rs7`-`rs11d`, `d59a`-`d59d`). The quick-fire's script traced native
by native (the VM call opcode 0x711FE0), the natives themselves hooked for their argument blocks and the VM's flags `[LIVE]`.

- **Ammo index 18** is the kunai (`THRR SPAWN: 0xBAB580(ammo index 18)`, player arrow class 33) `[LIVE]` - R4's inference confirmed.
- **The counter: inventory item 15.** `Inv_Data 0x523D00(0x141CE05C8)` returns the mode's table (normal mode: +0xC28 -> exe+0x1CE11F0);
  `count[item] = *(int *)(table + 8 + item * 4)`; the kunai 6 -> 5 -> 4 with the HUD `[LIVE]`. Capacity Jin+0x40D8[15] (6). The decrement:
  native 0xCF8000(Jin, {15, -1, hash 0x11282A44B75EB6BB}, flags 7) -> `Inv_Change 0x8E2250(Jin, 15, -1, hash, 0, 1)` - once per throw, from a
  second script (not the one that spawns) `[LIVE]` (the hash the same in four sessions).
- **Jin's stats:** a float array at Jin+0x43A8 (`F_8EADB0(Jin, i)`); ability flags at Jin+0x4288[id] (`F_8E8330`, id <= 0x116). **[0x69] is
  the kunai per throw** (3 in this save; written 4 for one throw: the game threw 4 and its spread remap D15EC0 got 4) `[LIVE]` - so Hidden Blade
  (+1, wiki) and the Charm of Hidden Blades (+2) raise it; base 2, the script remaps 2..5 -> a 0.10..0.25 s volley. **[0x6C] is the damage**
  (100), read per kunai by the script (0xCEACB0).
- **Per kunai** (the spawning script, 0.075-0.08 s apart): D0D270(18), D09F10 (-> QF_Spawn 0x986910 -> 0xBAB580(18, the hand prop's matrix)),
  CE5860 (+0x640 = the launch point), CF85A0(0xC9) and CF85A0(0xDB) (ability flags; both off here - their effect unknown), CEACB0(0x6C) (the
  damage stat), **CE57E0** (block {&handle, damage, -}, flags 3 -> `0xBABF10(kunai+0x5A8, {definition, variant}, damage, 0)`; the handle
  {definition, 0x0002, 0x0002}), **CE57D0** ({5.0, 5.0} -> +0x740 / +0x744 and a component), CF30B0 (-> 0xBA9640: the launch at the script's
  target, from the entity's own position) `[LIVE]` / `[DECOMP]`.
- **After each kunai lands:** CF3AA0 -> 0x956D60 (an AI hearing event: Jin, the kunai, the point twice, radius 800, kind 4, ...) `[DECOMP]`
  `[LIVE]`. Not reproduced by direct mode yet (one argument looked like leftover data).
- **The wind-up** is two waits: while animation tag 25 is on (~0.25 s: `CEBD70(25)` polled with `CF92F0(0x12)` - event 0x12 during the
  tag is the CANCEL: answered early, the script cancels, nothing spawned, nothing paid); then ~0.25 s inside the VM with no native call. Neither
  can be cut short from outside `[LIVE]`.
- **The attack definition** is a constant of the script in the script pool (a large private allocation): at pool + 0x226B200 in all three
  sessions, its bytes the same each time - id 0x07311A72, name hash 0xAC840237A29E5968 at +8, {0x12, 0x14} at +0x10, and 0x18 bytes before it
  the script's own pointer to the native 0xCE57D0 (the next call). The exe holds pointers into the pool in a table at exe+0x1ED1FD8.. (exe+0x1ED2098
  among them) `[LIVE]`. The script's handle slot for it (the handle table of the loaded script) is referenced only by the script's bytecode.
- **What direct mode (0.22.59) does with this:** at your release it spawns stat [0x69] kunai at your hand and gives each exactly the script's
  CE57E0 / CE57D0 calls, launches them, and pays once through CF8000 - the quick-fire is never pressed. Simulator: three throws, 3 kunai each,
  0-16 ms after the release, 4 -> 1 in stock; each kunai's attack block laid out as the game's own `[LIVE]`. The hit on an enemy is not tested yet.
