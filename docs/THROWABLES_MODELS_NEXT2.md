# Held models, round 2: what 0.22.85's five tests mean, and the three leads they opened

Written 2026-10-31 by the second Claude thread. Read: BUGLOG 0.22.85 (tests 1-5), 0.22.82-84, the strings table (`HoldGadgetLeft / HoldGadgetRight`,
`GadgetPeek`, `PUSH_GADGET_ANIMATION_WINDOW / POP_GADGET_ANIMATION_WINDOW`, `SET_GADGET_HIDDEN`), the action tooling (ACTLOG launch ids, the stop hook
`0x8499C0`, the stance / flute arm-ownership policy). Tags as before.

## 0. Reading the results

| Test | Result | What it tells us |
|---|---|---|
| 1 frozen mode 24 | the lit sticky bomb drawn in Jin's hand **~6 s** (mode re-set each time the game ended it); every SetMode(24) launches **7 actions** on Jin; the drawing stops at 6.5-8.5 s although the mode is still set | **The draw is a track of one of Jin's actions**, with a lifetime of its own (~6-8 s) - almost certainly the gadget *hold* action, not the throw. That action is launchable on its own (lead A). |
| 2 `+0x650` | a counter | closed |
| 3 class-9 child | 0 dwords differ rest vs mid-throw | the mesh child is passive; the gate is the action (same as 1) - closed |
| 5 kunai prev transform | the drawn kunai changes (streak / smear / a stray handle piece ~25 cm under the hand) but **the blade points down out of the fist for all six axes** | the stand-in is framed by neither the rows nor cur - prev. "~25 cm under the hand" is **exactly where joint 639 sits in VR** (0.22.82: "the game's prop joint 639, ~25 cm behind the grip inside the forearm") -> the stand-in (and the gadgets' rest attachment) takes its frame from **Jin's prop joint 639**, which in VR follows the mod's idle arm, not your hand (lead B). |
| 4 own gear-template instance | **our class-53 tree survives (minutes) and follows the hand**; no mesh: the class-45's render indices are -1 (the page's F1 / A6 / 62) and the page's mesh block `+0x6D8..+0x7A8` is missing; "the gear script applies the item's mesh after the instantiate, and that call is not found yet" | one call away from a mesh we fully own (lead C) |

## Lead A - the hold action (the game's own way to show a quick-fire item in the hand; a session)

1. **Which of the 7 actions carries the draw.** ACTLOG already logs the 7 launch ids per SetMode(24); the stop hook (`0x8499C0`) logs their ends. Match the
   action whose stop coincides with the drawing ending (6.5-8.5 s) - that is the hold / visibility action. Name it: the strings table has
   `HoldGadgetRight`, `HoldGadgetLeft`, `GadgetPeek`; the mod's id-to-name matching (as the stance heavies were named) says which.
2. **Launch it alone** on the take (the stance / flute code launches Jin's actions by id and holds the arms policy; `fp::animUntil` not taken, arms yours).
   No SetMode(24): no throw wind-up, nothing thrown, nothing paid. If its clip ends at ~6-8 s, re-launch it 200 ms before the end (the flute's "arms stay
   the game's until the action stops" pattern knows the stop), or freeze its own clock as `gkeep` froze the mode's.
3. **Which item it shows** = the quick-fire selection (`0x1CE2D44` = 18 kunai / 19 smoke / 20 sticky), which the mod already writes; the model is slot 2's
   mesh with the lit fuse (the particle enable the diff saw).
4. **Where it draws** = the prop joint 639 - with lead B the joint is your grip, so no `gripPlace` of the gadget is needed; else `gripPlace` as slot 12.
5. Side effects to log: does the hold action block attacks / sheathing (ACTLOG refusals while held)? Does it change Jin's stance / HUD? If it does,
   `PUSH_GADGET_ANIMATION_WINDOW` (a window, not an action) may be the lighter switch - its native is in the strings; try it after 1-4.

## Lead B - Jin's prop joint 639 to your grip (half a day; helps everything held)

Everything the game puts "in Jin's hand" - the THROW gadget at rest, the quick-fire item during its throw, the kunai's stand-in orientation - attaches to
**joint 639**, and 0.22.82 measured it 25 cm off your grip in VR because it follows the game's arm animation while your hand is the mod's. The fbik /
`fp::` code already writes Jin's palette each tick for the arm bones; write **joint 639 = your controller's grip transform** (with a per-hand fixed offset
tuned once) every tick while a throwable is held (and while the bow / blowgun are held, where the same joint is the weapon socket - check `BOW PROPS`).
Then: (a) the kunai stand-in's frame follows your hand (test 5's "down out of the fist" was the joint's orientation); (b) the THROW gadget sits in the
hand without `gripPlace`; (c) lead A's hold action draws the item in your hand directly. Test: `gj`-style override of 639 to the grip for 8 s with a
kunai held: the blade must turn with the hand. If the palette is rebuilt by the animation after our write (skinning order), write it where the arm bones
are written (the same hook, same tick phase).

## Lead C - finish route B: the mesh setter (a session; the fully-owned prop)

Our class-53 instance lives and follows the hand; it needs the item's mesh applied the way the gear script does it after `0x5A3950`. Two ways to find the
call:
1. **Data breakpoint** on the page's class-45 `+0x138` (-1 -> 0xF1) during the item switch (RE-005: save / restore debug registers per thread). The writer is
   the setter (or its inline tail); its caller gives the item argument (an id / hash / resource pointer).
2. **Script trace** (the R5 method, VM call opcode `0x711FE0`) across the gear item switch: the native that receives the class-45 (or the root) and an
   item id within ~100 ms of the instantiate. The gear script is the one place that knows "item -> mesh".
Then call it on our instance with the item (kunai 15 / smoke 16 / sticky 17 / their quick-fire kinds), hold with `Tpl_SetXform` (or parent to joint 639
with lead B), free on the put-back through the engine's release. Cheap pre-test while hunting: copy only the three **indices** (`+0x138 / +0x298 / +0x2C0`)
from the page's class-45 to ours while the page's tree is alive - if they are indices into a global render registry, ours draws (maybe wrong material);
if they are per-tree, nothing draws and nothing is harmed (indices, not pointers - the 0.22.84 free-list lesson stands: never copy pointers).

## Order and what each buys
1. **Lead B** first (half a day): it may fix the kunai's orientation outright and it is a precondition for A's model to land in your hand.
2. **Lead A** (a session): the game's own lit model for kunai / sticky / smoke with no mesh plumbing - the best result if the hold action is clean.
3. **Lead C** in parallel when a flat session is free: the owned prop, the fallback that cannot be refused by the game's action system.
4. Still last: the host card.

## For the owner - paste to the main thread
> Read `docs/THROWABLES_MODELS_NEXT2.md`. 0.22.85 opened three leads. (A) The draw belongs to one of the 7 actions SetMode(24) launches and lives
> ~6-8 s - match the ACTLOG id whose stop ends the drawing (likely `HoldGadgetRight/Left`), launch THAT action alone on the take with arms yours,
> re-launch before it ends; the quick-fire selection picks kunai / smoke / sticky. (B) Test 5's "blade down, a handle piece 25 cm under the hand"
> is joint 639's frame (0.22.82: the prop joint is 25 cm off your grip in VR) - write Jin's joint 639 = your grip transform each tick while holding
> (where fbik writes the arm bones); the kunai stand-in, the THROW gadget and A's model then land in your hand. (C) Our class-53 instance survives
> - find the gear script's mesh setter (data breakpoint on the page's class-45 +0x138 -1 -> 0xF1, or the 0x711FE0 script trace across the item
> switch) and call it on ours; pre-test: copy only the three indices +0x138/+0x298/+0x2C0, never pointers. Order B, A, C.
