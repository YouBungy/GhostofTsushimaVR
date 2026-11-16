# Ghost Stance: research R1-R2 (2026-10-29, GoTVR 0.22.64)

For docs/GHOST_STANCE_BRIEF.md §5. The owner asked for first person, not the brief's third person, so R4 (the third-person camera) is not
needed. Static work on this build of the game, then one flat run on the owner's PC:
- `play_mode=flat` and `debug_stance_research=1`;
- the research pad script (GoTVR\padscript.txt), with its new `fill` line;
- no enemies near.

The game's name for the stance is "Brutal Stance".

## R1 - the stance flags

### The natives

The script natives are registered in one table: a name, then the handler or query of the next record. Read in that order, they are:

| Native | Function | What it does |
|---|---|---|
| `KILL_COMBO_CUR` | 0xB5BAC0 | the meter: a save-data int (0x523D00(0x141CE05C8) + 4) |
| `KILL_COMBO_MAX` | 0xB5BB10 | the hero's stat 0x45, if stat 0x84 is set (the stance unlocked) |
| `IS_KILL_COMBO_FULL` | 0xBF76A0 | current >= max > 0 |
| `INCREMENT_KILL_COMBO` | 0xB5D320 | combo + 1 |
| `FILL_KILL_COMBO` | 0xB5CE20 | combo = 7, if stat 0x83 |
| `CLEAR_KILL_COMBO` | 0xB5E440(c, 0) | combo = 0 |
| `ENTER_BRUTAL_STANCE` | 0xB5C210 | state = 2, the combo cleared, the stance effects |
| `EXIT_BRUTAL_STANCE` | 0xB5C2E0 | if the state is 2, state = -1 |
| `IS_IN_BRUTAL_STANCE` | 0xB5C3A0 | state == 2 |
| `HAS_REACHED_BRUTAL_STANCE_ACTION_LIMIT` | 0xB5C370 | count (+0x90) >= the hero's stat 0x10B |

The combo setter 0xB5E440 sends bus event 0x80 `KillComboChanged`. The bus event names table is at rva **0x17A5A60**, not 0x17A5A00 as the
stance notes said: 0x5D HeroStanceChanged, 0x31 FearEvent, 0x80 KillComboChanged.

### The component

- **Getting it.** 0x8F1790(hero) returns the hero's part 0x21E, at +0x4D70. The hero is the global at rva 0x34C6F20; the component's
  +0x48 -> +0x38 is the hero.
- **The state, +0x50.**
  - -1 none.
  - 1 the leader-kill lead-in (`ON_START_KILL_LEADER`, 0xB5DD40).
  - 2 in the stance.
- **The setter.** The state's only setter is **0xB5E670(component, state)**. Leaving state 2 clears the count.
- **The count**, +0x90.

### Flat run (0.22.64a)

- **Before.** `fill` wrote 7 to the meter (the HUD was not told). The meter read 7.
- **Entering.**
  - L3 + R3 for 200 ms gave **state -1 -> 2**, from 0xB5C227 (ENTER) < 0x712061 (the script).
  - The combo went to 0.
  - **SetStance 0 -> 4**: Ghost Stance is stance 4, the fifth entry of the stance table.
  - The screen went black and white, and Jin raised his sword.
- **The activation's launches** (+1.53 s):
  - EF9CE0394497FF57 on the input path;
  - 1EE00ACC53A91D6C from the script path 0xCFCE85 < 0x712061.
- **Leaving, with no enemies near.**
  - 2.7 s after entering: **state 2 -> -1**, from 0xB60928 < 0xB5F6D2 < 0x8FC81C. That is the game's own exit, not the script's.
  - SetStance 4 -> 0.
  - The meter was 7 again, so with no enemy the activation is not spent (the wiki agrees).
  - 1.9 s later the game put its sword away (STOW 2370580330E7BB16).
- **A save load makes a new hero.** The component captured before the load went stale. The mod now captures it again whenever it no longer
  belongs to the current hero.

## R2 - the count's writer

**0xB5D2D0(component, victim)** does the following:
1. count + 1;
2. clears +0x2DF5 and sets +0xB4 to the clock;
3. calls 0xB5ED40(component, victim, 2);
4. tail-calls **0xB5F3E0(component, victim, -1)**. This walks the component's tracked enemies (+0x98, count +0xA0, stride 0x20), skips the
   victim, and gives each a reaction with 0x69B6F0(enemy, -1, ...). Its neighbour sends FearEvent (0x31). This is the terror.

It is called from two places:
- **0xB5DD90**, from the death processing of a character (0x69F0E8). It counts when all of these hold:
  - the state is 2;
  - the record's +0x48 is the hero;
  - the record has tag 0x2AA56E558;
  - the record does not have tag 0x8C839C626A63D884.
- **0xB5DD20**. It counts when all of these hold:
  - the state is 2;
  - the hero is the one that hit;
  - the victim's +0x3DFC < 2;
  - the victim has tag 0x8C839C626A63D884.

So the game counts a kill when the blow carries the right tags. The mod's katana blows go through the game's hit path with Jin as the attacker
and the captured light / heavy records' tags. Whether those tags are among them needs a fight (R3).

## What the VR route takes from this (0.22.64, ghost.h)

- **The state.** "On" is +0x50 == 2, read each tick.
- **Every katana blow kills.** In the stance, every katana blow is sent lethal through the game's hit path. There is no enemy guard, sidestep or
  dropped touch.
- **Counting.** If the count has not risen 250 ms (`ghost_count_wait_ms`) after a kill, the mod calls the game's own writer 0xB5D2D0 for that
  victim, which also frightens the others. A kill is never counted twice.
- **Exiting.** The game's script exits by itself at the limit.

## The simulator (VR, 0.22.64a-d)

A near.txt `ghost 1` fills the meter and sends L3 + R3. With the katana drawn, the stance entered (state 2, stance 4) and left 2.8 s later (no
enemies near).

**Bug: first person was lost.** In 0.22.64b the mod's cutscene detector left first person for over a minute. Two things caused it:
- The activation is a letterboxed close-up: the camera rect was +-0.78, fov 0.79 / 0.73.
- The game then glows the screen's edges dark red. The HUD image reads this as 5 / 5 bar rows. The glow outlived the stance and stayed even
  after the meter went to 0.

**Fix.**
- During the stance and 4 s after, nothing is cutscene evidence (the standoff's rule).
- The HUD image's dark edges that began under that guard, or while the meter is full (IS_KILL_COMBO_FULL 0xBF76A0), stay "not a cutscene"
  until the HUD image is clean for 30 reads.
- A real cutscene's camera letterbox still counts.

With 0.22.64d, first person and the katana in hand were kept through the stance and after it.

## Open

- **R2 / R3 with enemies:**
  - does the game count a VR kill by itself (the tags)?
  - do the frightened enemies behave as on flat?
  - the `KillWithGhostStance` stat.
- **R5.** Is the black-and-white a colour op or a temporal pass? Check it once in the headset.
- **The activation's animation in VR.** Jin raises the sword in flat. Check in the headset that the arms stay yours.
