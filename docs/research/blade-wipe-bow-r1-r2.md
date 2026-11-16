# Blade wipe and bow: flat research R1-R2, the flute's action, the sword sounds (2026-10-29, GoTVR 0.22.62)

For docs/BLADE_WIPE_AND_BOW_BRIEF.md §5 (owner's PC; the game in flat play; the pad driven by the mod's research pad script, which now also takes
sticks: "ms buttons lt rt lx ly rx ry"). Jin's launches came from the launch hook. The script natives in the 2.5 s after each script came from the
VM trace (debug_throw_research).

## R1 - the clean swipe and the blood

- **The clean swipe** (D-pad right + right stick right, the PC port's touchpad-right, the sword drawn) launches **0x2D0D9BD22A09D31F** on Jin's
  input path, then the return to idle about 2.6 s later. It sheathes the sword, as gfinity says.
- **The blood state is not measured yet.** It needs a bloody blade, and that needs a fight; none was near and none was started.
  - The blood names (SET_BLOOD_LEVEL, ADD_BLOOD, IS_BLOODY, SET_MASKED_WIPE / MASKED_WIPE) are only script-type descriptors in static initialisers
    (name, type slot, hash: e.g. SET_BLOOD_LEVEL hash 0x0EBA2356FFD17968). They are not callable natives.
  - No native that ran only in the clean swipe's window looks like a blood / wipe call. MaskedWipe is most likely an event on the clean action's
    timeline (C++), as the brief's route 1 supposes.
  - [OPEN] R1 proper: with a bloody blade, trace the clean action's events and the blood level.

## R2 - the bow

- **The bow swipe** (D-pad right + right stick down, sheathed) launches **0xA2B5F396F686B6AD** on Jin's input path.
- [OPEN] The reactions (GreetHeroBow, AnimalReactToHeroBow) need NPCs or animals near, and there were none at the save's spot. "With the spine
  restored" is VR glue, so it follows R2.

## The flute (the owner's arm-ownership rule)

- **The flute swipe** (D-pad right + right stick left) launches **0x74B2D5B8EEAE1E46**. The game's own stop (B) launches **0x79B86E373BFEC5C8**,
  then idle.
- **Since 0.22.62 the flute's arms follow these, not the movement input.**
  - A flute ask from the wheel or a swipe gives the game the arms for 2.5 s while its launch is awaited.
  - The launch keeps them the game's until that action stops: the action-stop hook 0x8499C0 is now also installed in VR. The end launch also
    ends it.
  - Walking while playing no longer hands them back.
  - The fingers take the arms' weight (finger weight = arm weight x (1 - the game's-arms gate)), so they yield with the arms.
- Test "flute"; 3 mutations caught.

## The decision cores (wipe.h, §3)

**wipe::Sys, the forearm rail:**
- **Entry:** the tip slides through, i.e. the crook was just beyond the tip near the axis last tick and is just past it now, the blade across the
  forearm (> 50 deg), the arm pose gate on.
- **On the rail:** progress p = tip-to-crook along the blade, clamped; the blade shifted back onto the crook (position only); a scrape by pull
  speed when bloody.
- **Release:**
  - fully through: done, once, with a cooldown until the tip is well clear;
  - more than 10 cm off the axis (8 cm holds), or the arm gate failing 150 ms: slipped, the part wiped so far kept;
  - the grip opened: let go.

**bowg::Sys, the bow:**
- **Fires when held 500 ms:**
  - a pitch past 25 deg with 10 cm forward travel from the standing reference and under the crouch drop;
  - the hands at the sides, level and still;
  - allowed (out of combat, nothing held).
- **Then:** once, re-armed only after the head is up 1 s.
- **Never fires for:** a crouch (with or without a lean), a look at the feet, hands in front or raised, moving hands, combat.

Test "wipe"; 15 mutations caught (the first round's 5 misses fixed in the tests). No glue yet: it waits for R1 (the blood) and R2 (the reactions).

## The sword sounds in flat (owner: "the right sheathing, unsheathing, and light/heavy attack sounds")

- **The recording.** The flat sword-sound recorder (0.22.52) now also ranks LIGHT and HEAVY attacks, as windows on the pad script's X / Y presses.
  The session recorded:
  - 8 toggle swipes (6 draws, 5 sheathes seen; 2 draws came from the stance tests);
  - 8 light attacks (X) and 8 plain heavies (Y 150 ms), all whiffs.
  - The events on the katana's sound joint (637) with 0 % in quiet windows are in GoTVR\gotvr_sword_sounds.txt.
- **Draw:** **0x50B523CA** (4 of 6 draws, +504 ms, joint 637, never in quiet windows or attacks). The configured 0x8E1AC032 never played in a
  game draw.
- **Sheathe:** **0x3B5D0961** (5 of 5, 897 ms before the sword reaches its spot, joint 637, never in quiet windows). The configured 0x962537DA
  never played in a game sheathe.
- **Light:**
  - 0x54729FF4 (7 of 8; the configured light whoosh), 0x1EDCEF96 and 0x46410A8D (4 of 8), all on joint 637.
  - **0x2A72AE14** is in the configured light set but played in 7 of 8 HEAVY attacks and no light one.
- **Heavy:** 0x57A4AC64 (7 of 8; the configured heavy - the owner's "already correct"), 0x2A72AE14 and 0x3FC489ED (7 of 8).
  0x79A23304 / 0x00A07C66 (joint 3) play in light AND heavy attacks alike.
- **The restored gotvr.ini (0.22.62):**
  - draw / sheathe set to the two above, marked by_ear so the learner leaves them;
  - 0x2A72AE14 taken out of the light set (into sound_swing_drop);
  - the heavy set left as the owner approved it.
  - Backup: the 0.22.60 INI.
