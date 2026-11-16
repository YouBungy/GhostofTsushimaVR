# Held models for the kunai / sticky / smoke bomb: what 0.22.83-84 proved, what it did not, five tests in order

Written 2026-10-31 by the second Claude thread. Read: BUGLOG 0.22.83 (route A: the quick-fire gadget draws only inside mode 24's animation; `gkeep`
stopped the drawing; the word diff: `+0x650 -1 -> 4`, the fuse particle's enable `+0x148`, mode / state pointers; slot 12's model "is its own", slot 2 has a
**class-9 child**), 0.22.84 (route B: the gear page's class-53 tree is torn down within 2 s, the page keeps a rendered image; `vtc` census; the mode is
driven by Jin's action every tick), 0.22.61 / 0.22.71 (the kunai's class-258 stand-in: sweep angle 0 = the kunai mesh at rest; "the second transform
behind vis+0x140, equal while still"), and `gwr::` (gotvr.cpp L11533-11619). Tags as before.

## 0. What the two sessions actually established

| Claim | Status |
|---|---|
| The quick-fire gadget (slot 2) has a mesh and the game draws it in Jin's hand during its throw | **Proven** (u0283-u0291 captures, mode 24 drawn lit in the hand) |
| Its draw is gated by the gadget's **mode** (`Gadget_SetMode 0x87AE00`, mode 24 for ~0.83 s), not a flag | **Proven** |
| Freezing the mode's clock stops the drawing | **Shown for one way of freezing** - `gkeep` held `+0x5F0` so the mode's time stood still *from the start*. If the mesh is switched on by a track **key** inside the animation (on at t1, off at t2), a clock that never advances past t1 never shows it. Not yet tried: let mode 24 run to ~300 ms (the bomb visible), **then** hold the clock there |
| `+0x650` goes `-1 -> 4` on the gadget during the throw | **Seen, not tested in isolation** (`gset 2 0x650 4` with mode 0 was not tried) |
| The gear page's preview entity cannot be held | **Proven for the game's own instance** (torn down in 2 s regardless of our reference). **Not tried:** instantiating **our own** class-53 tree from the same generic template (INST / `0x5A3950`) - the teardown is the UI page's, acting on the entity it made |
| The kunai's stand-in cannot be oriented | **Not proven**: `kturn` turned the entity's rows, `kvel` its velocity; nobody wrote the visual's **previous transform** (the second matrix "behind vis+0x140"), which is what a motion-blur stand-in orients by |

## 1. Test 1 (10 min, flat, existing tools): freeze mode 24 AFTER the show key

`gmode 2 24` (the bomb appears lit in the hand, Jin's throw plays) and at **+300 ms** (the capture frame where the bomb is in the raised hand) start
`gkeep` so `+0x5F0` holds the mode's time at 300 ms (bit 0 kept). Expected if the mesh is track-keyed: the bomb stays drawn, Jin's throw stands frozen,
the game never reaches the 0.83 s end (the end is the mode's duration against its clock). Then sweep x = 150 / 300 / 450 / 600 ms to find the window
in which it is drawn. If it stays drawn: **the hold is a frozen mode 24** - on the take: select the item as quick-fire, `SetMode(24)`, let it run x ms, hold
the clock; `gripPlace` the gadget every tick as slot 12 is placed (the mode's animation moves the gadget to joint 639, our transform write wins the frame -
confirm with GWR GRIP); on the throw: release the clock (the throw animation finishes by itself and the game puts mode 0 back - or set mode 0 and let
direct mode fly the real projectile as now); on the put-back: mode 0. Jin's arms are yours (the stance-special policy already overrides the action's
arm pose), so the frozen throw pose is never seen. Side effects to check: does a frozen mode 24 block Jin's other actions (attacks / dodge)? The
0.22.84 line "the mode follows Jin's action" cuts the other way here - the frozen *action* is what we want; log ACTLOG while held to see what is
refused. If something is, test 2.

## 2. Test 2 (5 min): the `+0x650` word alone

With mode 0: `gset 2 0x650 4 5000` while the gadget is placed at the grip (`gshow 2`). If the mesh appears, `+0x650` is the draw / attachment-state index
the animation sets (and clears to -1) - the cheapest hold of all: write 4 while held, -1 at the throw. Also try the fuse particle's `+0x148` (0xFF00 ->
0x100) for the lit fuse, which the owner will want on the sticky bomb.

## 3. Test 3 (an hour): the class-9 child is the mesh - make IT draw

Slot 12's model "is its own" and draws whenever THROW is selected; slot 2's model is a **class-9 child**. The difference is the child's own state, not
the gadget's: word-diff the **class-9 child** (not only the gadget) between rest and mid-throw - 0.22.83 says "unchanged", but that was a diff of the
listed fields; dump the whole object (`edump`) at both moments and diff every dword. A class-9 child that is a mesh instance has a visibility / enable /
parent-joint / LOD word somewhere in its first 0x200 bytes; whatever flips is the gate. If truly nothing flips in the child, the draw is decided in the
animation's evaluation (the holder's playback record), and test 1 is the hold.

## 4. Test 4 (a session): route B done properly - our own instance of the gear template

The game tore down **its** preview. Instantiate **ours**: the generic class-53 template's handle is in the INST log (`0x5A3950 prefab instantiate` /
`0x5A3600 resource instantiate` with the template the page used); call it from the game thread with a world transform at the grip; the children come
with it (class 45 mesh, class 253, two class 359). Then set the class-45 child's mesh resource pointers to the item's (take them from the page's class-45
record **while it exists** - the first 2 s - and cache per item; or from the heap census: the 804 live class-45 objects include ones whose mesh pointers
name the kunai / bomb meshes). Hold with `Tpl_SetXform`; free on the put-back through the engine's own release (the weak-handle helpers `0x842330 / 0x842420`
- the 0.22.84 free-list incident is exactly why: never touch a dead entity). Check: does a class-53 entity placed in the world render in the world's passes
(the UI scene may render through its own layer / camera)? One spawn answers it; if it renders only in the UI layer, test 5.

## 5. Test 5 (kunai only, 30 min): orient the stand-in by its PREVIOUS transform

The class-258 visual draws the kunai "smeared from its previous transform to the current one"; at sweep 0 it is the kunai mesh; the frame of a
motion-blur stand-in is **cur - prev**. While held, prev == cur (0.22.71 even forced that to kill the streak), so the frame is degenerate and the
shader's fallback orientation shows ("out of the bottom of the fist, whatever the hand does"). Write the **previous** transform each tick to
`cur - epsilon * bladeDir` (epsilon ~1 cm along the blade's desired world axis, position only, rows equal) with sweep 0: the stand-in's frame becomes
the blade axis, with no visible smear at 1 cm. Roll about the blade is the open degree of freedom (a disc-shaped stand-in may not have one). Cheap,
uses the 0.22.71 pointer, and if it works the kunai is oriented today while tests 1-4 find a real mesh for all three.

## 6. If all five fail: the mod's own card
The host already draws world-space quads (the arc's dots, the health bars). Two crossed textured quads (a kunai / bomb sprite, 10 x 4 cm) at the grip's
transform, published per frame like the world UI, give a visible held object in both eyes at the hand's depth. Not the game's model, but visible and
oriented exactly; a stopgap the owner can judge.

## 7. Order
1 (10 min) -> 2 (5 min) -> 5 (30 min, kunai) -> 3 (an hour) -> 4 (a session) -> 6. Report after each: one capture and the log line.

## 8. For the owner - paste to the main thread
> Read `docs/THROWABLES_MODELS_NEXT.md`. Neither route is closed: (1) `gkeep` froze mode 24's clock from the START, so a track key that shows the mesh
> at ~t1 was never crossed - run `gmode 2 24`, let it reach +300 ms (bomb visible), THEN hold `+0x5F0` there; if it stays drawn, the hold is a frozen
> mode 24 with gripPlace every tick and arms yours (check ACTLOG for refused actions). (2) `gset 2 0x650 4` alone with mode 0 (the word that went
> -1 -> 4 mid-throw). (3) dump the whole class-9 child (the mesh) rest vs mid-throw, not the gadget. (4) route B properly: instantiate OUR OWN class-53
> tree from the gear template (INST handle, 0x5A3950) in the world and set the class-45 mesh pointers - the game only tore down its own instance.
> (5) kunai: write the stand-in's PREVIOUS transform to cur - 1 cm along the blade each tick with sweep 0 - a motion-blur visual orients by cur - prev,
> which is why rows and velocity did nothing. Order 1, 2, 5, 3, 4; last resort a host-drawn crossed-quad card at the grip.
