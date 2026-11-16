# Headset test list (GoTVR 0.22.157 / GoTVRHost 0.18.33)

What the overnight stereo run (docs/STEREO_MASTER_PLAN.md) left for your eyes, in the order that tells the most. Everything is already
installed (`xinput1_4.dll` 0.22.157_b, `GoTVR\GoTVRHost.exe` 0.18.33_b) and your `gotvr.ini` is as you left it. Send `gotvr.log` and
`host.log` after the session. The full results per item are in the BUGLOG summary ("Stereo master plan run - summary").

## 1. A2 - the game paced to the headset (on by default now) - new
Before: the game was held to 58 pairs a second on your 72 Hz headset. Now the cap follows the headset's rate (72), and the adaptive rule still
lowers it when the host falls behind. Play normally for 5 minutes (village, a forest, a fight).
- [ ] **Judder when turning or walking:** less than before, or the same?
- [ ] **Smoothness in the open:** does it hold steadier now, or does it feel heavier?
- [ ] **The HUD's world prompts:** steady, not stepping (the 0.18.66 cadence problem).
- [ ] In the log: `PERF/5s` "cap 72 pairs/s ... max 72" and how often it was lowered; `RATE WARNING` lines in host.log (fewer is better).
- [ ] If it is worse: `xr_game_fps_cap_display=0` in `gotvr.ini` puts the old 58 cap back.

## 2. W4 - your AFW verdict (AFW stays off until you decide)
The plan's 2-minute script. Set `vr_afw=1` in `gotvr.ini` for this test only, then back to 0.
- [ ] Hands over grass, still and then swinging.
- [ ] The dagger (kunai) held in your hand.
- [ ] A walking NPC in front of you.
- [ ] A firecracker thrown and going off.
- [ ] At the halfway mark press **Ctrl+Alt+A** (fixed eye) and look at the same things again.
- [ ] Send both logs. Note: the run's AFW improvement (W2, the motion-vector source) is parked and off, so this is today's AFW.

## 3. Optional: two parked items, one number each from your PC
These failed their GPU budget on the simulator (its GPU is saturated by the game at render_size 2816). One short run each on your PC tells
whether they fit there. Set the key, play 2 minutes, set it back to 0.
- [ ] `pair_late_warp=1` (S6): host.log `PAIRWARP/10s` "GPU x ms per warp" (the budget is 0.5 ms). Judder on head translation should drop.
- [ ] `vr_afw=1` + `afw_temporal=1` (W2): host.log `AFW/10s` "GPU ... ms each" against a run with `afw_temporal=0` (the budget is +0.3 ms),
      and the ghost outline round your hands while you wave them.

## 4. Outside the plan: 0.22.153 combat (asked before the run) - new
- [ ] **Stun-lock block:** hit the same enemy 2-3 times in a row. It should block your next swing with the game's own block animation.
- [ ] **Roll fallback:** when the block does not happen (no telegraph went out, or the game refused it), the enemy rolls away as it did before
      0.22.152. Look for `ENEMY GUARD` and roll lines in the log.
