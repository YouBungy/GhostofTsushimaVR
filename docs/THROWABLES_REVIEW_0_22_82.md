# Throwables review: 0.22.80 - 0.22.82 (main `3e00a64`) - what works, what is stuck, where to go (and the kunai's rotation)

Written 2026-10-31 by the second Claude thread. Read: BUGLOG 0.22.80-0.22.82, `docs/research/ghost-weapons-r0-r1.md`, `gwr::` (gotvr.cpp
L11533-11619), the `throw.h` / `vrinput.h` / `rigidmv.h` diffs, and the earlier kunai history (0.22.60-0.22.72: the un-launched arrow is not drawn;
the launched kunai is drawn only by its class-258 spin-blur stand-in; `throw_kunai_frame` / `kturn` / `kvel` experiments). Tags as before.

## 0. Verdict

0.22.80 implements the brief faithfully and well: the pouch with the real inventory (items 11-17), X / Y cycling, the aimed class through the game's
own THROW weapon with the AIM_AT_TARGET target at our landing point ("aimed at your landing point, 32.7 m, 297 ms after release, along the arc
shown"), the quick class through the quick-fire slot with the kunai's proven steering (the sticky bomb "started at your hand ... turned onto your
throw at 24.4 m/s"), the free-hand arc drawn by the host, the estimator upgrade with 20 mutation-checked tests, and the enemy-list cost fixed
(1.3 ms -> 0.15 ms a tick). 0.22.82 found the held model for the aimed three (the game's THROW gadget, slot 12) and places it in the grip with a
per-weapon tunable offset, mirrored for the left hand. That is the right answer for those three and it is done.

**Where it is stuck - one problem, three faces:** the kunai, the smoke bomb and the sticky bomb have **no world mesh the mod can hold**. Their
projectile entity is not drawn until launched, and when launched it is drawn by a **velocity-driven particle stand-in** (class 258: a glow card for the
bombs, the spin-blur disc for the kunai) whose orientation the mod cannot set - which is also the whole kunai-rotation problem. The gear page draws
them as UI-scene mesh entities (class 53 with a class-45 mesh child). Two routes remain, §2; the stand-in route is a dead end, §3.

## 1. Smaller review items in 0.22.80-82 (do alongside)

1. **The game's own aim line follows the head, not the hand** (0.22.80 open) while `throw_aim_hold 1` keeps L2 down. Since the host draws our arc now,
   test `throw_aim_hold 0` (L2 only at the throw, R2 200 ms later) as the default - but check the slot-12 model still exists without L2 held (the BUGLOG
   says it is made "when THROW is selected", so it should; if it is made only while aiming, hold L2 and hide the game's line instead: it is a world-UI
   element the mod already cuts from the HUD, or `bowaim::hAim`'s ray override may already move it once the aim ray - not only the target - is replaced).
2. **The smoke bomb lands at your feet** (the game's target type 4) even when thrown. It is the same projectile class 32 with a kept speed and a `+0x670`
   target - steer it exactly like the sticky bomb (ammo index 19 added to `thrk::gsTick`, the type-4 target rewritten to a type-2 point at our landing
   point, velocity onto the throw). Test: does the smoke still trigger at the landing (the detonation is the projectile's own timeline, so it should).
3. **No arc for the quick class** (v1) - with the smoke bomb steerable and the sticky bomb snapped to the enemy, the host arc applies to them unchanged
   (same launch model, 25 m/s / the measured gravity) - one flag.
4. **Cycling into the aimed class selects THROW immediately (L2 + D-pad + face button)**: every cycle step re-sends the game's selection; fine, but make
   sure a fast X X X does not queue three selections (the bow switch had this: `tapSwitch` debounced to one in flight).
5. **`heldTick` searches Jin's gadget list every tick while waiting** (`nModelWait`) - cheap (20 entries) but cap the wait: if the slot-12 gadget has not
   appeared in 500 ms, log once and stop looking until the kind changes (a refused THROW selection - locked weapon - would otherwise spin forever).
6. **`gripPlace` writes the gadget's transform with `Tpl_SetXform` every tick**; the fuse particles follow ("moves it and its fuse together") - good. When
   the game's own aim animation also writes the gadget's joint pose each tick, the two writes race for a frame at the take (the gadget is first seen at
   639, 25 cm off): a one-frame flash of the bomb inside the forearm. Set it on the take tick *before* publishing the hand, or hide it (`setHidden`) until
   the first `gripPlace` has run.

## 2. The held model for the kunai, smoke bomb, sticky bomb - two routes, in order

### Route A (first, one simulator session): is the slot-2 gadget drawn during the game's own quick throw?
The quick-fire item (Jin's gadget of slot 2) is moved to the hand joint 639 for ~0.7 s during the game's own throw (GWR WATCH 10 -> 639 -> 10) and "draws
nothing when moved / re-jointed by us". The unanswered question is whether it draws **when the game moves it**. On flat, Jin visibly holds the sticky
bomb and the smoke bomb during the throw animation `[INF - confirm with one flat screenshot at RB + 300 ms]`. If it is visible then, the gadget has a
**draw gate the animation window toggles** (`PUSH / POP_GADGET_ANIMATION_WINDOW`, `SET_GADGET_HIDDEN`'s `+0x74` was ruled out; the holder's hide requests
only cover kinds 10 / 13; so it is another flag on the gadget or its template child). Find it the way the kunai's "lit" and the blade's state were found:
the **word diff** of the gadget entity and its template child (`gdump` at rest vs at 639 + 300 ms during the game's own throw - `hdiff` scoped to those
objects); the field that flips 0 -> 1 -> 0 across the window is the gate. Then: on the take, select the item as quick-fire (the mod writes `0x1CE2D44`
already), set the gate, `gripPlace` the slot-2 gadget as slot 12 is placed; clear the gate at the throw / put-back. **This gives the kunai, the sticky
and the smoke bomb a real mesh with full orientation control, through the same `gwr` code the aimed three use.** The kunai's quick-fire selection is 18,
so the slot-2 gadget would be the kunai model while the kunai is held (the game's kunai-in-hand during its own throw are small but drawn).
Test for "no": the flat screenshot shows nothing in Jin's hand during the throw, or the word diff finds no gate - then route B.

### Route B (if A fails; two sessions): clone the gear page's mesh into the world
The gear page's previews are a generic class-53 entity with a class-45 mesh child "whose mesh is set afterwards" (the class-45 records differ per item
only in their mesh resource pointers) `[LOG 0.22.82]`. The mod already logs the gear menu's instantiations (INST / NC SPAWNE, prefab `0x5A3950`, resource
`0x5A3600`). Instantiate the same generic template **in the world** (the kunai work spawns and parents entities already: `0xBAB580`, `Ent_SetParent`),
set the class-45 child's mesh resource pointers to the item's (copied from the gear-page record once, cached per item), hide / show it with the entity's
own flags, and `Tpl_SetXform` it in the grip frame every tick. It is the mod's own prop: no game animation window, no velocity stand-in, exact rotation.
Risks: the UI-scene template may expect the UI render layer (R: does a class-53 entity placed in the world draw in the world's passes? - the first
spawn tells), lighting / shadow flags on a UI mesh, and lifetime (free it on the put-back; the kunai work's weak handles `0x842330 / 0x842420` for safety).
Fallback inside B: if the class-53 template refuses the world, find the item's **mesh resource** (the class-45 pointers name it) and instance it through
whatever world entity class the arrows' flight visual uses minus the stand-in - the pointer is the key, the class is negotiable.

### What not to do any more
- No more time on the class-258 stand-in's rows (`throw_kunai_frame`, `kturn`, `kvel`, the sweep angle). §3 says why.
- No spawned projectile as the held model for the quick class (its flight visual is the glow card and it detonates at ~5 s).

## 3. The kunai's rotation - why it never oriented, and the conclusion

The drawn kunai is **the flight visual**: a class-258 particle system that renders the kunai "smeared from its previous transform to the current one"
with a sweep angle (35 = the full disc, 0 = the kunai at rest) `[LOG 0.22.61, 0.22.71]`. It is built for a thrown kunai: its frame comes from the
*motion* (previous -> current) and, at rest, from whatever default the shader uses - 0.22.70 found the blade "flat along the matrix's second row",
0.22.72 found it "out of the bottom of the fist, unchanged by any turn of the matrix" - the two disagree because the stand-in's frame is not the
entity's rows at all while it is still (and a crawling launch, the trick that makes it draw, gives it a *motion* frame along the crawl). So the kunai
cannot be oriented through that visual, and the right fix is a real mesh (§2 A or B), placed with the same `gripPlace` per-weapon offsets the bombs use
(`throw_gadget_grip_kunai`: forward / left / up, yaw / pitch / roll, mirrored for the left hand, hotkeys to tune once). Once the mesh is the game's
kunai model, the orientation question is a single tuning session, exactly as the black powder bomb's was (-1 0 1 / 0 -45 0).

One cheap decisive experiment before giving up on the stand-in for good (10 minutes on the simulator, only if the owner wants certainty): hold the
kunai still, set its entity matrix to three fixed **world** orientations 90 deg apart for 3 s each (near.txt), screenshot each: if the drawn blade does
not turn, the visual ignores the rows (abandon); if it turns, the mapping is three screenshots away.

## 4. Order
1. §1.1 `throw_aim_hold 0` test + §1.2 smoke steering (half a day). 2. §2 route A: the flat screenshot, then the word diff of the slot-2 gadget across the
game's own throw (a session) -> if the gate is found, the kunai / sticky / smoke models in `gwr` with per-weapon grips (a day). 3. Else route B (two
sessions). 4. §1.3-1.6 polish. 5. The kunai's grip tuned once the mesh is real.

## 5. For the owner - paste to the main thread
> Read `docs/THROWABLES_REVIEW_0_22_82.md`. 0.22.80-82 is good; the aimed three are done. The kunai, sticky and smoke share one problem: no world
> mesh - their projectile draws only as the velocity-driven class-258 stand-in, which is also why the kunai never oriented (its frame is the motion,
> not the entity's rows - stop tuning it). Route A first: is Jin's slot-2 gadget (the quick-fire item) drawn when the GAME moves it to joint 639 during
> its own throw (flat screenshot at RB + 300 ms)? If yes, word-diff the gadget and its template child at rest vs mid-throw to find the draw gate the
> animation window toggles, then hold it as slot 12 is held (select the item as quick-fire, set the gate, gripPlace, clear on throw) - real meshes
> for all three with the same per-weapon grip offsets. If no, route B: instantiate the gear page's generic class-53 / class-45 mesh entity in the
> world with the item's mesh resource pointers and hold that. Also: test `throw_aim_hold 0` (the game's head-following aim line), steer the smoke
> bomb like the sticky (ammo 19, type-4 target -> our landing point), and give the quick class the host arc.
