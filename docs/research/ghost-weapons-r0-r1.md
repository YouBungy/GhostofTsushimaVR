# Ghost weapons research: R0 (selection, kinds, items, speed, wind-up) and R1 (hand prop)

Flat research session for `GHOST_WEAPONS_THROW_BRIEF.md` §6, 2026-10-31, on the owner's PC (flat play, `debug_throw_research=1`, presses through
the virtual pad from `GoTVR\thrr.cmd`, HUD read from screenshots). Log: `r0_gotvr.log` (kept outside the repo). Tags: `[LIVE]` seen in the run,
`[DECOMP]` read in the exe, `[INFERENCE]` reasoning.

## The two classes, as the game has them `[LIVE]`

| Gadget | Class | How the game selects it | Inventory item (count / capacity) | Spawn after the press | Flight |
|---|---|---|---|---|---|
| Wind chime | aimed (the bow's slot, "THROW") | L2 held + **X** (square) | **12** (10 / 10) | R2 + 282-297 ms | lobbed, ~20 m/s, 16 m in 1 s |
| Firecracker | aimed | L2 held + **Y** (triangle) | **11** (5 / 5) | R2 + 282 ms | the same |
| Black powder bomb | aimed | L2 held + **B** (circle) | **13** (5 / 5) | R2 + 297 ms | the same |
| Sticky bomb | quick-fire | hold R2 + **D-pad up** -> `0x1CE2D44` = **20** | **17** (5 / 5) | R1 + 703 ms | ammo index 20, 25 m/s, target +0x670 type 2; stuck on a wall at 15 m |
| Smoke bomb | quick-fire | hold R2 + **D-pad down** -> `0x1CE2D44` = **19** | **16** (4 / 4) | R1 + 641 ms | ammo index 19, thrown at the feet (target +0x670 type 4) |
| (kunai, flame) | quick-fire | D-pad left = 18, D-pad right = 21 | 15, oil 18 | | |

- **The THROW ranged weapon:** L2 held + D-pad left from another ranged weapon selects THROW with the last throwable; D-pad left while THROW is
  already selected cycles to another throwable. L2 + the face button then picks one exactly (the HUD's three slots). So "L2, D-pad left, face
  button" always ends on THROW with the wanted gadget. With the bow selected, L2 + a face button picks the bow's arrow type instead - the D-pad
  comes first. `RANGED_GADGET_EQUIPPED(holder, 2)` reads 1 while L2 is held, a pointer otherwise; Jin+0x2618 reads 0 with THROW (and with a bow) -
  no clean selection variable was found (WSCAN wind chime vs firecracker: 80 candidates, none a small kind); the mod does not need one.
- **The payment** of every gadget: native `0xCF8000(Jin, {item, -1, hash})` at the spawn (aimed class hash 0xFA181DEDE574DC2B, quick class
  0x11282A44B75EB6BB = the kunai's). One per throw.
- **The aimed class goes through AIM_AT_TARGET** (0x873070, the bow's - so `bowaim::hAim` sees it): projectile CAmmo class 32 (vtable rva
  0x12630B0), target type 5 (an entity 83.5 m out: the game's aim point), from 1.5 m in front of Jin. The bow's target replacement (a type-2 world
  point) therefore applies to the bombs: the game's solve arcs them onto the point we give.
- **The sticky / smoke bombs do not call AIM_AT_TARGET**: spawned by `0xBAB580(ammo index 20 / 19)` like the kunai, same projectile class 32, kept
  speed +0x650 25 m/s, target +0x670. `GET_QUICK_FIRE_TARGET` (0x8E8600 -> 0xA6A2D0) is only a yes / no query (kinds 0x12 / 0x14 / 0x19, returns a
  bool, hands no target to the throw) `[DECOMP]` - so "the enemy the core chose" is given to the sticky bomb the way the kunai gets it: its
  velocity, kept speed and +0x670 point set in its first game ticks (`thrk::` steering, extended to ammo index 20).
- **Flight of the aimed class** (three throws, no target near): 20-21 m/s average in the first 62 ms, climb 0.57 m; 16.2 m and 3.2 m up after 1 s.
  A gravity of ~12.6 m/s2 fits (R4: the template's -1200 cm/s2), launch ~18.5 m/s at ~31 deg. The preview / the landing use 20 m/s and 12 m/s2.

## R1 - the hand prop `[LIVE]`

- No entity is born and no gear item of Jin's holder moves to a hand joint while L2 is held with a throwable or at the throw (holder list before /
  during the aim identical; KIDS: the six gear items within 60 cm are the usual sheath / bow / quiver pieces). The projectile exists only from the
  spawn on. The glowing object in Jin's hand in the flat aim pose is not found by these two scans.
- **v1 ships without a held prop** (the brief's fallback): the fingers close on a fist; the throw works.
- **0.22.82 (simulator, VR):** the aimed three DO have a model - the game's THROW gadget (Jin's CGadget of slot 12, made when THROW is selected,
  attached to prop joint 639; the black powder bomb's fuse is two particle children). R1's scans missed it because it is made at the THROW
  selection, before the window. The mod holds it in your controller's grip (BUGLOG 0.22.82). The sticky / smoke bombs have none: slot 2 (the
  quick-fire item) only rides joint 639 during the game's own throw and draws nothing; their projectiles' flight visual is a glow / detonation
  particle; the gear page's previews are UI-scene entities. `[LIVE]`

## Side effects of the session (put right)

- The research command `invdump` fell through to the gadget let-go of holder slot 0 (a missing `return`, research code only) - fixed in 0.22.80.
  Jin's holder is rebuilt at the next load.
- Six gadgets were thrown; the counts were put back with the research `inv` command (11 -> 5, 12 -> 10, 13 -> 5, 16 -> 4, 17 -> 5) `[LIVE]`.

## 0.22.83 - route A (docs/THROWABLES_REVIEW_0_22_82.md 2): the quick-fire gadget's draw is its mode's animation
- Flat, RB + ~300 ms: Jin's slot-2 gadget (the quick-fire item) **is drawn** during the game's own throw (lit sticky bomb in the raised hand).
- The gate is the gadget's **mode**: `0x87AE00` Gadget_SetMode(gadget, mode, params). Modes: template `[gadget + 0x28]` + 0x350 (0xE0 each, count
  + 0x358, 75 on slot 2; the 64-bit tags after the name hash are action ids). Current mode + 0x5E8, its state object (class 567) + 0x5F8, its start
  + 0x5F0 (clock 0x141489DF4 in 1/1440 s, bit 0 a flag), elapsed read at 0xB0F019. Rest = mode 0; the sticky quick throw = mode 24 (~0.83 s).
- Setting mode 24 ourselves draws the bomb lit **and plays Jin's throw animation**; the game returns it to 0 after ~0.83 s. Freezing the start stops the
  animation and the drawing together. No flag on the gadget, its class-9 / class-221 children or its template changes between rest and mid-throw
  (word diffs). The quick-fire selection does not change the slot-2 gadget's mesh pointers. The THROW gadget (slot 12) has no class-9 child.
- Conclusion: route A cannot give a still model in the hand without the game's throw animation. Next: route B (the gear page's class-53 / class-45
  entity in the world with the item's mesh resource), research tools in BUGLOG 0.22.83.

## 0.22.84 - route B (the gear page's preview in the world): not holdable as found
- The class-53 preview tree (generic template, class-45 / 253 / 359 children) born at each quick-fire item switch is torn down by the game within
  2 s (children unlinked, + 0xE0 0x..24.. -> 0x..39.., the game's reference released) while the item stays on screen. A heap census of classes 53 / 45 /
  253 with and without the kunai shown differs only in UI widgets: no live world entity draws the preview afterwards. `[LIVE]`
- The quick-fire gadget's (slot 2) mode is re-set to 0 by the game every tick outside its own quick throw (254 re-sets in 6 s for `gmode 2 7`):
  the mode follows the holder's playback records, so a still "held" mode would need those records, not the gadget. `[LIVE]`
- Left for a held mesh: (1) find the item's mesh resource from the item definition (the gear script sets it on the class-45 child after the generic
  instantiate) and instance it under a world entity of our own; (2) a stand-in: the THROW gadget's black powder bomb model for the sticky / smoke
  bombs (round bombs); no stand-in exists for the kunai.

## 0.22.85 - docs/THROWABLES_MODELS_NEXT.md tests 1-5
- Test 1: holding mode 24's clock alone does not keep it (the game ends it at ~0.85 s). Re-setting it as the game ends it keeps the lit sticky bomb
  drawn ~6 s, with Jin frozen in the wind-up, then it stops drawing with mode 24 still set: the draw is Jin's throw action (7 actions launched per
  SetMode(24) from 0x87BC17), not the gadget mode. `[LIVE]`
- Test 2: +0x650 is a counter; writing it draws nothing. `[LIVE]`
- Test 3: the class-9 child (0x900 bytes) and the class-221 child do not change between rest and mid-throw. `[LIVE]`
- Test 5: the kunai stand-in's previous transform 1.5 cm behind along any of six axes changes the smear, not the blade's direction (always down
  out of the fist). `[LIVE]`
- Test 4: our own class-53 tree from the gear template (0x5A3950(t, 0), t = the template whose call built the page's root) survives and follows the
  hand, but is generic (no mesh): the page applies the item's mesh to the class-45 afterwards (render indices +0x138 / +0x298 / +0x2C0 set, mesh data
  at +0x6D8..+0x7A8). Next: find that call (the native trace at the item switch, the page's context after CED440) and call it on ours. `[LIVE]`

## 0.22.86 - THROWABLES_MODELS_NEXT2 leads B and A
- Lead B: joint 639 = the holding hand (+ turns of 90 deg) changes the kunai stand-in's look (solid -> streak) but not its blade direction: 639
  does not frame it. `[LIVE]`
- Lead A: SetMode(24) launches b12ea56325461955 / 049b8c61fab4c3d3 / 72da3c9f3f93d054 / 484077580f12a457 / ef6441c2d2f0cf3e on Jin, all
  stopped together at 828 ms (then a1d1380189127fd2 + 75ad39729d9f6a78). No 6-8 s action exists; the drawing ends at ~7-8 s even with the loop
  running (the lit bomb's fuse is the likely clock). `[LIVE]`

## 0.22.87 - lead C: the mesh setter is the entity start
- CF2080 (called by the gear script right after the instantiate) = `jmp 0x6F7C80`, the start shared by class 53 / class 45; its show virtual
  registers the render component (+0x130 -> +0x138). CF2070 = the stop. `[STATIC]`
- `estart` on our tree starts root and class-45 (render index filled); a parentless root is stopped in the same tick by the activation update
  0x6ED6B0 (virtual +0x240: +0x849 flag / activation distance; parented = keep). Parented to Jin, the start holds and +0x298 / +0x2C0 fill. `[LIVE]`
- Nothing drawn in the world, also when parented to Jin's joint 639 through the entity's set-parent virtual (+0x1A8; Ent_SetParent itself takes
  no joint). The page's class-45 sits in its preview scene's member list (+0x800..+0x8A0, siblings + a class 377); ours is in no drawn set.
  Next: what adds an entity to the world's drawn set, or a world template for the item's model; else the host card. `[LIVE]`

## 0.22.88 - NEXT3 section 1: the quick-fire item's draw
- No action event kind shows the gadget; the throw runs scripts (event 0x18) and re-attaches the gadget from Jin's joint 10 (rest) to joint 639
  (0.000 s) and back (0.813 s) through the set-parent virtual 0x93EBC0. `[LIVE]`
- The gadget's two class-258 particle children are hidden at rest (+0xE2 bit 0) and shown during the throw. Ent_Unhide (0x846160) on them + the
  gadget placed at the hand every tick draws the lit fuse (glow, sparks) in Jin's hand at rest, with no action. The bomb's body is not drawn yet. `[LIVE]`

