# Way of the Flame - R0-R1 (0.22.65)

Flat research (debug_throw_research=1) and simulator checks behind mod/src/flame.h. The VR design is docs/WAY_OF_THE_FLAME_BRIEF.md.

## R0 - how the game lights the sword

- Way of the Flame is quick-fire kind 21 (the global 0x1CE2D44). In the game you choose it on the wheel (hold RT, D-pad right) and use it
  with RB.
- Its oil is inventory item 18 (capacity Jin+0x40D8[18]).
- The quick-fire press launches Jin's ignite action `0xF936B79680F1D22C` when sheathed (flat). On the simulator, drawn, it is
  `0xC99F20D940A6E34F`, launched about 600 ms after the press.
- The script pays one oil (0xCF8000, item 18, -1) and starts the fire on the sword entity (class 24, on joint 637) at about +656 ms. The
  action stops at about 1330 ms.

## R1 - in VR

- The left hand grips the drawn blade (beyond the guard, short of the tip) and drags along it at least 25 cm within 1.5 s -> the mod
  presses the game's quick-fire with kind 21 selected for that one press, then puts the player's own selection back (swd::flg::restoreTick,
  run on the game tick even outside first person).
- The ignite flourish is hidden while its action runs (fp::maskApply), so the view does not jump.
- near.txt `oil N` puts a test's oil back (simulator only).

## Open

- How long the sword burns (R2). The mod's "lit" window covers the first 2.8 s only, so a second drag during a long burn may be refused or
  may spend another oil.
- The ignite can overlap a parry - accepted by the owner ("the player shouldn't ignite and parry at the same time").
