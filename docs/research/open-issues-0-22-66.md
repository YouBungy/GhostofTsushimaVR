# Open issues 0.22.6x - research of 0.22.66 (darts / arrows, the flame's delay, the stance cancel, the held kunai)

Flat research (debug_throw_research=1, GoTVR\thrr.cmd) and the OpenXR Simulator, 2026-10-30, for docs/OPEN_ISSUES_0_22_6x.md.
Tags: `[LIVE]` seen in a run, `[INFERENCE]` reasoning.

## §3 Darts and arrows

- The inventory table (Inv_Data 0x523D00(0x141CE05C8) + 8 + item * 4) dumped whole (thrr.cmd `invdump`): 48 items with capacities at
  Jin+0x40D8 `[LIVE]`.
- A blowgun shot pays its dart through 0xCF8000(Jin, {item 9, -1, hash 0x9A254FCF16737612}, flags 7) ~140 ms after R2 is let go; item 9
  (the poison dart) 5 -> 4 with the HUD `[LIVE]`.
- The face buttons pressed while aiming did not change the dart (Y and A both paid item 9; X / B did not aim). The hallucination dart's item
  is not known, and the save's other small items (3, 5, 6, 8, 10, 14) were not tied to an ammo type.
- **So the item is learned** (ammo.h): the payment that follows our own shot names it; choosing another ammo type (the right stick's face
  button) or switching bows forgets it; unknown = -1 (the game decides, as before). The count is read every 50 ms on the game tick.
- Arrows: no flat arrow shot was made (the virtual pad's aim was unreliable after the blowgun runs), so the bow's payment path is not
  confirmed; if it does not pay through 0xCF8000 the bow stays at its old behaviour (unknown count).
- Jin+0x2618 (0.22.65's bow / blowgun reading) is the ranged weapon **last aimed**, not the selection: right after loading it read 0 (bow)
  with the blowgun selected, and changed only once the game aimed `[LIVE]`.

## §2 The flame (deferred - the owner: "we will work on fire later")

- The ignite (quick-fire 21) launches Jin's action 0xF936B79680F1D22C (crouched) or 0xC99F20D940A6E34F (standing) within 16 ms of RB.
- Its script: at +15 ms 0xD19540 (0x40BA461021A218E4), 0xD08300, 0xCF1D20, **0xD0A620(0.45) = a wait of 0.45 s**; then 0xD08300
  (0x278B8978441AA9E5, most likely a wait for the pour animation); then at ~+600-940 ms, in one frame:
  0xCE97C0 x4, 0xCFCCE0, 0xCE9AB0(.., 7, .., Jin) -> **the sword** (class 24, joint 637), 0xCEACB0, 0xCE9DF0, **0xD131D0(hash
  0xCC82F818539A4233, sword, sword) -> the BurningBlade particle system** (the particle logged on the sword the same frame), 0xCFAC40(it),
  0xD08540 x2, 0xD19540, 0xD0AA90, 0xD0A6E0, **0xD0E1D0(21, 0x133C47F2717A9C30, ..)**, **0xCF8000({18, -1}) = the oil**, 0xD17440,
  0xCF1FB0(0xE8E2F2044D7A4824, 0x1200, 21, ..), 0xCE9AB0 x3, 0xCF80A0, 0xCFEDF0, 0xCF2080 x4, 0xD19420, 0xD11B30 (136 bytes of arguments)
  `[LIVE]`.
- **Not instant by speeding the game's ignite:** the action's own events played at once (thrr.cmd `igfast 1`) and the 0.45 s wait set to 0
  (`igfast 2`) both left the fire at the same time or later - the script waits for the animation `[LIVE]`.
- Next (the return task): run the fire block above ourselves at the drag's end (option B), confirm the fire damage on an enemy, then
  lit = that particle system alive.

## §1 The stance cancel

Flat matrix, Y held from +300 ms, the cancel at +450 ms, Y let go at +700 ms (`actwin` logs Jin's launches):

| At +150 ms | Moon stance | Stone stance |
|---|---|---|
| nothing (Y 100 ms) | - | the heavy's start, then the plain heavy 0x9600081C23BEC5CA |
| RT + X (another stance) | the plain heavy, and the stance changed | - |
| **LB (guard)** | the heavy's start STOPPED at once, guard actions, **no attack** | the start STOPPED 78 ms after its launch, **no attack** |
| B (dodge) | the start stopped, a dodge (Jin moves) | - |

- **The cancel is LB with Y still down** (stance.h `cancelGuard`, 250 ms); used only while the hold is still allowed (the sword drawn),
  otherwise Y is let go as before. A 100 ms pull already keeps Y down to stance_min_hold_ms (the special, never the plain heavy) - now tested.
- The research left the save in Stone stance (as it was).

## §4 The held kunai

- R1 (0.22.57) already saw **no prop in Jin's hand** during the game's own throw (KIDS, Ent_SetParent): the game spawns its kunai at a hand
  socket's matrix at the release; there is no hidden gear item to show `[LIVE]`. §4b.1 as written is not possible.
- The held kunai is drawn (0.22.61's still launch). It vanished after 20-28 s of holding in the simulator; launching it still again every
  5 s (near.txt `krel`) did not stop that (gone at ~32 s) `[LIVE]`. Not solved; no entity was reclaimed while held (the new
  "not a kunai any more" count stayed 0).
- The game turns the held kunai between our moves (0.22.65 "before our move" log), so the grip offsets of §4a cannot turn what is drawn yet.
