# Stance specials: flat research R0-R2 (2026-10-29, GoTVR 0.22.62)

For docs/STANCE_SPECIALS_BRIEF.md §7 (owner's PC; the game in flat play, `play_mode=flat`, `debug_stance_research=1`). The pad was driven by the
mod's research pad script (GoTVR\padscript.txt: keyframes "ms buttons triggers"), with no enemies near. Jin's action launches came from the launch
hook (ACTLOG). Each one was logged with its definition's stable id (+0x18) and its path; all the moves below came on the input path
0xB0D45E < 0x87BC17 < 0xB2114C.

## R0 - the stance

- **Static.** The bus event names are a table in id order (0x98 LinkedAbility, 0x99 LinkedReaction and 0xF2 UpgradeCanPurchaseChanged match the
  mod's earlier finds), so **HeroStanceChanged = bus event 0x5D**. Its only sender is **SetStance 0x8F9550(component, stance)**:
  - component +0x6BC = the stance and +0x38 = its owner; the event carries (owner, old, new);
  - +0x6C4 is a handle the change replaces (an effect);
  - the stance indexes a 5-entry table, and the game's fallback picks 4 down to 0 by availability.
- **Flat, RT + face button.**
  - RT+B gave 0 -> 1, RT+Y gave 1 -> 2, RT+X gave 2 -> 3 and RT+A gave 3 -> 0; the HUD agreed ("WIND STANCE" at 2).
  - **0 Stone, 1 Water, 2 Wind, 3 Moon.** 4 was not seen (the fifth entry; the brief's Ghost stance). -1 is the value before the first set: at
    load the game sets 0 on two hero objects.
- Hooked (always on, cheap): every change is logged as `STANCE: old -> new`, and Jin's component is kept for the VR glue.

## R1 - the launch ids

Y (Triangle) pressed in a stance launches that stance's **heavy start**; let go, it launches the **special**:

| Stance | Switch to it | Y down | Y let go: the special | Tap after: extension |
|---|---|---|---|---|
| Stone | 0A7BE7084C910A11 | 32A96DD3F27E8E6E | C558A731906F1FE0 (Piercing Strike) | 467E6367E4EE86E0 (Puncture) |
| Water | 3F65BBEAF5BABCD3 | 422588D7327F7AB7 | C558A73402E287F5 | 467E636A5761EEF5, then 3A61A4D9ADA591F5 (Flurry) |
| Wind | 098942A18D703A96 | 90CFB2FCBF18AF88 | C558A7367555F00A (Typhoon Kick) | none (as the brief says) |
| Moon | 6027817F6E55BFC5 | 32A96DDB49D8C6AD | C558A738E7C9581F (Spinning Strike) | 467E636F3C48BF1F (Whirlwind) |

- Y let go within 250 ms: the **plain heavy** 9600081C23BEC5CA, no special.
- Each tap is its own launch, not one action with a counter. With taps at +200 / +600 / +1000 ms, Stone and Moon took only one extension: their
  second (Full Puncture, Tornado) did not come - not unlocked in this save, or [OPEN] taps too close together.
- About 1.9-2.6 s after the special, two launches on another path come (D78AB7F4B2C82404 and A1D13458236F7621, path 0xB9E11E / 0xB9E1DE): the
  return to idle. They are not used as an end marker yet; the VR glue holds a move for `stance_move_ms` (2600) after its last launch.

## R2 - the timing (Stone unless named)

- **Auto-fire.** With Y held on, the game launches the special by itself **1.50 s** after the press (Water 1.58, Wind 1.53, Moon 1.56) - not
  2.5 s as the wiki says. The later real let-go does nothing.
- **Shortest hold.** Held 250 ms: the plain heavy. Held 400 / 500 / 600 / 750 ms: the special, never earlier than ~580-625 ms after the press
  (a 400 ms hold launched it at 578 ms).
- **The tap window** (one tap, at a delay after the let-go at +1000 ms):

  | Tap after the let-go | +100 | +300 | +600 | +900 | +1300 | +1800 | +2000 | +2200 | +2500 / +3500 |
  |---|---|---|---|---|---|---|---|---|---|
  | Extension? | lost | lost | at +687 | at once | at once | at once | at once | a new heavy | a new heavy |

  Water took its taps from +500 ms. So the window is about +650 to +2100 ms (Stone). The game does not buffer an early tap.

## What the VR core takes from this (stance.h)

| Setting | Default | Why |
|---|---|---|
| `stance_min_hold_ms` | 450 | Y is kept down this long, so a short left-trigger pull still gives the special, never the plain heavy |
| `stance_hold_auto_ms` | 1650 | Y is let go here if the trigger is still held, after the game's own fire at ~1.55 s |
| `stance_tap_window_ms` | 2000 | a re-press within it = one Y tap; later = a new hold |

## Open

- **R3:** the arms hand-over at the end of a game-armed move, in VR.
- **R4:** the Typhoon Kick's root motion, to size a view-position ease.
- Ghost stance (4).
- The second extensions.
- The game's own cancel of a held heavy. Letting Y go always plays an attack, so the "cancel" with the left hand on the hilt lets Y go: under
  ~250 ms that is the plain heavy, after it the special.
