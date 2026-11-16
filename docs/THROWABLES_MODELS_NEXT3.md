# Held models, round 3: what 0.22.86-87 closed, the one gate that is left, and a time box

Written 2026-11-01 by the second Claude thread. Read: BUGLOG 0.22.86 (lead B: joint 639 does not frame the kunai stand-in; lead A: SetMode(24)'s five
actions all end at 828 ms, the draw ends with the fuse - no hold action), 0.22.87 / 0.22.87b (lead C: the "mesh setter" is the entity start 0x6F7C80;
our class-53 tree starts, stays started once parented, has its render indices, is parented to Jin's joint 639 - and is still not drawn: the class-253
has no evaluated pose; the page's class-45 sits in its preview scene's member list, ours is "in no drawn set"). Tags as before.

## 0. What is now settled

- The kunai stand-in (class 258) is framed by neither the entity's rows, nor cur - prev, nor joint 639. Three independent tests. **Stop.**
- There is no "hold gadget" action: the quick-fire item is drawn only while its throw actions run (0-828 ms), and the lit fuse's own timeline ends the
  drawing after ~7 s. A re-set loop is not a hold. **Stop.**
- The gear page's entity tree is a **UI-scene** structure (class 53 -> 45 -> 253): it starts and registers in the world, but its model is posed and drawn
  by the page's preview scene (the member block at class-45 `+0x800`, the local position `+0x560`), not by the world. Parenting it to Jin does not change
  who evaluates it. Making the world draw a UI-scene tree means finding the world's drawn-set insertion for class 253 - the thread named the two
  candidates (`0x97AA70`, `0x6F5810`).

## 1. The one gate left: who shows the quick-fire gadget's mesh during the throw

Everything points to a single fact: **the slot-2 gadget's mesh (its class-9 child) is in the world, posed by Jin's palette, correct in every way - and
something outside the gadget and outside the child turns its drawing on at the throw's start and off at its end.** Test 3 proved the gate is not a
word in the gadget (0x900 bytes) or in the child (0x900 bytes). What was **not** diffed:
1. **The child's render component** - the object at `child + 0x130` that the show virtual registers ("that is what fills +0x138"). Visibility bits live
   in render components, not entities. Diff *that object* (and the gadget's own `+0x130`) rest vs mid-throw - one `edump`-style copy each, 0x200 bytes.
2. **The drawn set itself** - the list the world renders from (what `0x97AA70` / `0x6F5810` add to). Hook both during a `gfreeze 2 24 300` window and
   log every call: object, class, caller rva, and whether the object is slot 2's class-9 child. The call that fires at t ~ 0-100 ms with the child (or
   its render component) is the show; the one at 828 ms the hide. Its **caller** is the real answer: most likely the **action event executor
   `0x9E8830`** running a "show gadget" event kind from the throw action's clip (kinds 0x10 particle and 0x36 sound are known; a visibility kind is the
   obvious third), or `PUSH_GADGET_ANIMATION_WINDOW`'s native. Log every event kind the executor runs in the window with its payload: the kind that appears
   once near 0 ms and once near 828 ms is it.
3. Then: on the take, select the item as quick-fire (done), call **the show** (the executor with the recorded payload, or the drawn-set insertion
   directly) on slot 2's child, `gripPlace` the gadget as slot 12 is placed; on the throw / put-back call the hide. No action, no mode, no wind-up, no
   fuse timeline (the fuse particle's enable `+0x148` can be set separately for the sticky bomb's look).
This is one flat session with tools that exist (`gfreeze`, `edump`, the ESTOP-style hooks). If the show is found, all three quick-fire items are solved
by the same `gwr` code as the aimed three, with the game's own meshes and poses.

## 2. Lead C, the last mile (only if §1 finds nothing)

The same hooks answer C: whatever inserts slot 2's class-9 child into the drawn set is what our class-45 / class-253 is missing. Call it on ours. If the
world's set rejects a class-253 without an evaluated pose (its matrices are the preview scene's job), parent our tree to **slot 12's THROW gadget**
instead of Jin - a CGadget whose model "is its own" is posed by the world - and compare how the THROW gadget's model component (is it a class 253 too?)
got into the set; diff ours against *it*, not against the page's.

## 3. A different donor: the THROW gadget's creator (a session, in parallel if two sessions are affordable)

Slot 12's gadget is created by the game when THROW is selected, from a template per throwable, and its model is drawn at rest with no action. Find the
creator (hook the CGadget construction - vtable `0x11F6C90` - during a THROW selection; `gwatch` already sees the entity appear) and log its template
argument for the black powder bomb / wind chime / firecracker. Then call it with the **quick-fire item's gadget template** (`[slot-2 gadget + 0x28]`,
the one with 75 modes) into a free slot. If the created gadget draws its model at rest the way slot 12 does, the quick-fire items get a THROW-style held
model for free; if it comes out with a hidden class-9 child like slot 2, the gating is in the template's structure and §1's show is the only way.

## 4. Time box

This has been three days of research on one visual. Set the box: **§1 one session, §3 one session.** If neither yields a drawn mesh, ship the **host card**
(two crossed textured quads at the grip, published as world UI like the arc's dots; a kunai sprite and a bomb sprite, 10 x 4 cm, lit-fuse variant for the
sticky) as the v1 held model for the quick-fire items, keep the game's models for the aimed three, and move on to the native-stereo P0. The card is
visible in both eyes at the hand's depth and oriented exactly by the grip - the owner can judge it in the headset, and §1 / §3 can resume later
behind research switches without blocking anything.

## 5. For the owner - paste to the main thread
> Read `docs/THROWABLES_MODELS_NEXT3.md`. Stop on the stand-in and on a hold action (both closed). One gate is left: during `gfreeze 2 24 300`,
> (1) diff slot 2's class-9 child's RENDER COMPONENT (`child + 0x130`, and the gadget's) rest vs mid-throw - visibility lives there, not in the
> entity; (2) hook `0x97AA70` / `0x6F5810` (the drawn-set path) and log object / class / caller for the window - the insert near 0 ms and the removal at
> 828 ms name the show / hide, and the caller is probably the action event executor `0x9E8830` with a visibility kind (log every kind + payload in the
> window). Then call the show on slot 2's child at the take and the hide at the throw, gripPlace as slot 12. Same hooks finish lead C if needed. In
> parallel: find the THROW gadget's creator at THROW selection and call it with the quick-fire item's template. Time box: one session each; if no
> mesh draws, ship the host-drawn crossed-quad card for the quick-fire items and move to native-stereo P0.
