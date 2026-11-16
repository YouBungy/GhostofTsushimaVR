# Blowgun - R0-R2 (0.22.65)

What the game does with the blowgun, measured in flat play (debug_throw_research=1, thrr.cmd) and on the simulator. The VR design is
docs/BLOWGUN_BRIEF.md; the code is mod/src/blow.h (pure, self-tested) and the bow prop pose in gotvr.cpp.

## R0 - the controls in flat play

- The blowgun is a ranged weapon in the bow's slot: the game switches between half bow / long bow / blowgun on its own wheel.
- With L2 held (aim), R2 is a hold: the press launches the breath action `0xA47F37DD7976B897`; let go after long enough and it shoots
  `0xA47F37DD79565AA6`. A 500 ms hold shot; a 150 ms hold shot nothing and dropped the aim (blow::Cfg::minHoldMs 400).
- Poison darts are inventory item 9.

## R1 - the prop

- The game hangs the blowgun on the bow's joint 639 (the same joint as either bow). BOW PROPS lists it like a bow.
- The tube lies along the bow's SHOOTING axis (bow_axes_639: shoot 1 0 0, limb 0 1 0). Proven with an orientation sweep and a side view
  (simulator k1). Two earlier guesses (the limb axis, 0.22.65h; the third axis, 0.22.65j) were perspective misreads.
- With the owner's bow grip (`bow_grip_rot_deg -65 -10 -30`) and the shooting axis forward, the tube's body ran backward from the fist with the
  white end in front - the wrong way round. `blowgun_grip_flip 1` (default) turns it 180 deg about the limb through the animated fist centre,
  so the white end (the muzzle) is -(R * shoot) and the mouthpiece is by the mouth.
- The hand keeps the game's own animated hold (Thand = T * Bi), flipped end for end with the tube so the thumb points up the barrel toward
  the player, then turned about the tube until its wrist faces the IK forearm (blow::wristToArmDeg) plus `blowgun_hand_turn_deg`. The whole
  group (hand, tube, props) is then moved so the hand joint sits on the IK wrist - no stretched wrist. The owner approved this look
  (0.22.65t).

## R2 - the dart and the selection

- The dart is the player arrow class (33), launched through AIM_AT_TARGET with a type-2 target, about 90 m/s.
- Which ranged weapon the game has selected: **Jin+0x2618** (copies at +0x26B8 and +0x2758) is 0 with either bow and 0x80000000 with the
  blowgun, and changes the moment the game switches (flat WSCAN snapshots before / after each switch, then WREAD). thrr::rangedRead reads it
  every 50 ms on the game thread -> vrin::gameBlowgun (-1 unknown); the X switch follows it and only guesses while it is unknown.
- RANGED_GADGET_EQUIPPED(holder, 2) is NOT the selection - it only says whether the L2 aim is held.
- The dart count is not wired yet (the darts value is -1, "unknown"): the game still refuses a shot with no darts.

## Notes

- The children (KIDS) scan of the pose job raced the game's own entity lists and crashed it (c0000005 in fp::kids::scan); it now runs only
  with research_fx_hooks=1.
- Remote Ctrl+Alt key injection did not reach the game on this machine; the blowgun hotkeys (Ctrl+Alt+1..8) are untested.
