# TEST LIST 0.22.178 - the owner's headset (night branch `night-20261104`, closed 2026-11-05 afternoon)

**Installed on your PC (read back after the last simulator run):**

| File | Version | md5 |
|---|---|---|
| xinput1_4.dll | GoTVR 0.22.193 (shared v33; `afw_native_hands` 0; `afw_hero_mask` 0; `vr_level_roll` rebuilt - margin 20 deg, frustum widened once - default 0) | a095474afcf65090e309196f22cac884 |
| GoTVR\GoTVRHost.exe | GoTVRHost 0.18.71 (**resolve 3 is the AFW default**; early-out 0.5 px + seed grid 4: 5.5 ms per warp, 10.0 ms with your late warp) | 7975251d258c7c5d020e7380b3900675 |
| GoTVR\gotvr.ini | your INI + `afw_resolve=3` + `afw_native_hands_v=3` (`afw_native_hands=0`, `vr_afw=0` as you had them); restored after every simulator run | b5f3cacd646c240cb86eed4d4f083826 |

Installed is what the earlier nights shipped: the plan's N8 condition (N0-N3 gates and a clean smoke run) was not met tonight - N1 was not
done beyond one cell, N3 was skipped - and what is installed changes these defaults: `afw_resolve` 3 and `afw_native_hands` 0 (your order, 2026-11-05 20:10), `afw_anchor_rebase` 1,
`afw_hole_pyramid` 0, `fp_body_stop_hold` 1 (audit 2033 note 6; audit 0214 FIX 8). The later builds
(0.22.179-0.22.182) were research and are kept in the branch's history only. The DLL and the host must match (shared block v33). These
files (0.22.185 + 0.18.59 / 0.18.60 before 0.22.186 + 0.18.61; the last pair ran your `vr_afw=0` INI and AFW resolve 3 clean - r3/r33g/) ran three simulator windows (audit 2226 FIX 2; lines in docs/night_20261104/r3/r36_*; 0.18.60: r37/): **your INI (`vr_afw=0`, alternate-eye)**
- no error; AFW `afw_resolve 1` - no error; AFW `afw_resolve 3` with `hbias 5` then `0` - no error. The first try of the `vr_afw=0` window
with 0.22.184 FROZE when the dynamic render size (DRES) stepped back up; 0.22.178 + 0.18.52 (rebuilt) froze the same way, and so did a
second Ctrl+Alt+F2 change with DRES off: in the simulator a second live render-size change in one game session froze the game, 3 times of 3 (two with their logs, the third with its lines only - r3/r36_*hang*.txt). 0.22.185 allows one per
session (`render_size_live_max` 1) - if DRES's one step down does not help, your image stays 128 px smaller until you restart the game
(`render_size_dynamic=0` keeps 2816). 0.22.178 was therefore NOT reinstalled (it has the same freeze). 0.22.187 + 0.18.61 (installed)
ran your INI through DRES's step and one Ctrl+Alt+F2 after it: REFUSED, the size unchanged, 107 s more at 40 pairs/s, no freeze (r3/r38_*).
**A question:** in your 0.22.172 session DRES stepped down and gave up again (two live changes, BUGLOG L8543) - did the game freeze about a
minute in? If it did not, the freeze is the simulator's (or newer than 0.22.172) and you can set `render_size_live_max=9` for the old behaviour.
**On your disk from tonight:** a copy of your INI in the game folder's root (`gotvr.ini` next to GhostOfTsushima.exe; the mod reads only
GoTVR\gotvr.ini - whether a file was there before is not known), and the AFW captures `GoTVR\afwcap_34`..`afwcap_44` (about 420 MB each,
with their `.1`..`.6` parts) - nothing was deleted; they can go once the next audit has its numbers.

**What the night closed** (details in docs/BUGLOG.md under each item's date heading):
- Resolve 3 is UN-PARKED (docs/AFW_DIRECTIVE_20261105.md, your decision 15:32): the AFW implementation, R3-1..R3-7 in progress (item 15).
- Reopened, not decided: N-DLSS-M (`dlss_hero_bias` in the installed DLL, default 0; item 16).
- Parked with numbers: N3 (no capture can score it), N4 (needs a save with water), N6
  route A (the vectors broke in one 4-minute run; cause not found, not judged), N9 smoke basis (parked by the plan's rule; where the
  particle shader takes its axes is not known).
- Closed: N5 (the jitter pairing defect is gone - item 17) and N-AFW-4 (the synthetic test exists: 4 of 9 ladder parts have a failing case
  at 384 px, 5 at 192; rules 1 / 2 / 4 / 7 have none; held-first against fresh-first is not decided by it).
- Fixed: a second live render-size change in a session froze the game (DRES's step back up, or Ctrl+Alt+F2 twice) - one per session now.
- Not done: N1 beyond its first cell (that cell: `afw_hands_own_m` 0 / `afw_hole_own_still` 0, the defaults since 0.18.46, beat 0.8 / 1 -
  BUGLOG L8574-8576; audit 2119 FIX 2c), N-AFW-3's gate in its own terms (audit 2033 note 6).
- Researched: N7 (particles: the old census says frustum, not re-run; AER leaves: one object at one spot keeps its other variant at
  perf_lod_scale 2.0, cause not found).

Each item says what to look at and which key toggles it. Everything is in `GoTVR\gotvr.ini` (the game reads it at start - restart after a change).


## Head roll (N9)
- `vr_level_roll=1` (default 0): smoke / fog sprites stay upright when you tilt your head; the game renders level and the headset turns the
  picture. The frustum is widened once by `vr_level_roll_margin_deg` (20): +43 % image area at 10 deg, +83 % at 20 deg at the same
  render size - the image is that much softer. **Please try it under trees by day, tilting your head slowly and quickly: do shadows or
  lights cut or jump at the image corners?** If it looks soft, try `vr_level_roll_margin_deg=10`.

## AFW (vr_afw=1)
1. **Native hands are OFF for AFW** (`afw_native_hands` 0 - your order; written once by 0.22.188 with `afw_native_hands_v=3`; a value you set
   afterwards stays). The warped eye's hands come from resolve 3's rules 1 / 2: your hands from the eye the game drew this frame, moved with
   your controllers' grips; a 0.6 m depth band stands in for "your hands" (no drawn mask - item 15's question). **What to look at with
   `vr_afw=1`:** one pair of hands, no tiles, no outline round the fingers; what the hands do at the image's edge, and while you turn your head
   and move a hand fast. `afw_native_hands=1` turns the game-drawn layer back on (about 10 % of the ticks; if gotvr.log says
   `NHERO: OFF - the last session faulted`, set `afw_native_hands_faulted=0` to retry).
2. **No hole pyramid** (host 0.18.47, `afw_hole_pyramid` 0 by default). The 8-32 px square tiles beside the hands and in the corners should be
   gone. `afw_hole_pyramid=1` brings them back for comparison.
3. **Fixed eye vs alternating** (`afw_fixed_eye`): 0 = today (the shown eye alternates native / warped every frame); 1 = the left eye is always
   native, the right always warped. Host 0.18.50 made the fixed eye warp at all; 0.18.52 (audit 1520 FIX 1) declares the warped eye with the
   pose / flags it was built from - checked in the simulator with the head TURNING (20 deg sweep): the right eye's declared pose = the left
   image's moment + the eye offset, a depth layer on both eyes, with and without `afw_late_warp`.
   **Correction (11:00 ET):** this morning's "alternating 5.5 luma per frame, two pairs of hands" was the simulator's preview, not AFW - it
   showed each eye's raw image without its declared field of view, and alternating mode switches every frame between the union-frustum native
   image and the per-eye warped one. With the preview fixed, head still: alternating 1.10 / 1.73, resolve 2 0.88-0.98 / 1.26-1.42; one pair of
   hands. The fixed eye is not "smoother" for that reason: it holds the warp's error in one eye instead of alternating it (audit 1520 note 4a).
   Try both if you like; there is no default change and no recommendation from me yet.
4. Known and NOT fixed by N-AFW-1 (simulator screenshot docs/night_20261104/nafw1a.jpg, left eye): the frame-edge strip of the warped eye is a
   horizontal stretch of the nearest column (streaks at the screen's outer edge beside the arm). N-AFW-2's resolve 2 would fill it differently, but
   it does NOT ship (`afw_resolve` stays 1; resolve 2 is a shader since 0.18.49, item 14).

## Combat (0.22.174, approved 21:35-21:41)
5. Enemies take no damage while their melee attack strikes, during a combo's next blow and right before it lands; their first wind-up is
   open (trade hits). Dogs can always be hit. `enemy_attack_invulnerable=0` turns it off.
6. No enemy guard while it attacks (the spearman's blow thrown away with a clang should be gone).
7. A PLAIN parry opens that enemy for 2 hits / 4 s (`enemy_open_after_parry_hits` / `_ms`); a block opens nothing.
8. The anti-stun-lock block after 2-3 hits: one effect only (the game's block, or the game's hit reaction with your blow landing); never a
   finisher on an enemy with almost no health.
9. Way of the Flame: every blow for 7 s burns (`flame_vr_fire`); audit note 7: check whether a BLOCKED lit blow sets the enemy alight.

## Other
10. DRES (`render_size_dynamic` 1): only acts in AER / pair mode (audit note 5); in AFW it does nothing. Since 0.22.185 it has ONE live size
    change per session (`render_size_live_max` 1): when its one step down does not make the game faster, the image stays one step (128 px)
    smaller until you restart; Ctrl+Alt+F2 then does nothing ("render size: REFUSED" in the log), and works once per session if DRES has not
    stepped. `render_size_live_max=9` = as before 0.22.185 (it froze the simulator on the second change).
    Also your decision (audit 2023 note 10): `fp_near_bias_fix` does nothing in alternate-eye or AFW - its hook is installed only in
    same-frame. Harmless today (`fp_near_cm` 0); not changed. Shift+F7 sets `fp_near_cm` 2 in any mode, so the dead fix can be met from the
    keyboard (audit 2033 note 5).

## Body (N10, 0.22.178)
11. **The body after a stop keeps its facing** (`fp_body_stop_hold` 1). Run, let go of the stick, and watch Jin's chest and arms for 2-3 s: they
    should not turn on their own (0.22.177 turned them 13 deg over 1.5 s, then up to 25 deg back when the idle pose came in). The hips may now
    settle a little under the chest instead. Turn your head past the dead zone (or snap): the body turns and squares up inside that turn.
    `fp_body_stop_hold=0` = 0.22.177 for comparison. `fp_body_slew_dps` (90) caps how fast the facing may change.
12. Check the sword grab right after a stop (the owner's "the body keeps turning when I stop movement, making it hard to grab the sword").

## Smoke (N9) - nothing to test
13. Not changed. No unit right / up row was found in the camera block of passes 45 / 51 / 52 (one frame, no campfire or smoke recorded in
    view) or in the UploadAlloc blocks. Where the particle shader takes its axes is not known; `vr_level_roll` stays off.

## AFW resolve 2 (research, OFF) - only if you want to look
14. `afw_resolve=2` (with `vr_afw=1`) draws the warped eye with the new gather resolve. GPU cost about 6.7 ms against 5.8 near the hands
    (GPU harness); live the warp's resolve pass logs 8-10 ms in the simulator for both resolves. Simulator, head still, rain, the fixed preview:
    alternating resolve 2 changes each eye 0.88-0.98 / 1.26-1.42 luma per frame against resolve 1's 1.10 / 1.73 (two runs vs one; the weather
    moves these numbers). On captures it scores better standing and worse walking (thin branches). Resolve 3 (the guide's
    design) is the AFW implementation being finished (item 15); leave this at 1 unless you want to compare.
15. **Resolve 3 is THE AFW warp and the default since 0.18.64** (your OWNER'S ORDER, 20:10; `afw_resolve=3` is in your INI; `afw_native_hands` 0).
    **First, with `vr_afw=1`: one pair of hands, no tiles, no outline? What do the hands do at the image's edge and while you turn?**
    With `vr_afw=1` you get it without touching anything; `afw_resolve=1` = the old warp to compare - for the warp exactly as you saw it before
    tonight add `afw_anchor_rebase=0` beside it (its default is 1 since 0.18.64 on both sides). GPU per warp in the simulator now 5.4-5.6 ms
    for the warped eye (0.18.70: early-out + seed grid 4; was 7.3 at night); with `afw_late_warp=1` (yours) add the late warp, 4.6-4.8 ms -
    in the 0.18.66 day session the pair was resolve 3 10.27 ms against resolve 1 9.66 (BUGLOG, audit 0321 FIX 7). R3-8 continues (BUGLOG "R3-8").
    `afw_r3_early_px` (0.5; 0 = the guide's three refinement steps) and `afw_r3_grid` (4; 2 = the guide's): if fine texture in the warped
    eye shimmers while your head is still, try `afw_r3_grid=2` first, then `afw_r3_early_px=0`, and tell me which one it was.
    **Question for you (night):** at night near lanterns or fire, is the warped eye's world a step behind in brightness, or flickering
    against the native eye? (afwcap_44, a night capture, scores resolve 3's held image 41 % worse on edges than resolve 1 - BUGLOG.)
    `afw_resolve=1` + `afw_anchor_rebase=0` is the old warp to compare.
    **Question for you (the late warp):** your INI has `afw_late_warp=1`. In the simulator, with it 0 the game makes 6-9 % more ticks and
    reaches 79-85 % of the display rate instead of 56-67 % (BUGLOG 0.18.66 row). If AFW feels slow, try `afw_late_warp=0` and tell me.
    **Question for you (audit 0120 note 5):** with `afw_native_hands=0` the warp has no drawn hand mask - a 0.6 m depth band stands in for
    "your hands" (what all the order's numbers were taken with). The mask without the native-hands layer is installed behind its own key:
    `afw_hero_mask=1` (read at the game's start; default 0). It costs about 0.4 ms GPU per warp and 4 % of the ticks, and when what Jin holds
    changes (draw / sheathe) two probe ticks are not shown. On a standing capture it scored the same as the band. If hands look smeared or
    doubled to you with AFW on, try `afw_hero_mask=1` and say whether it helps. History: un-parked (docs/AFW_DIRECTIVE_20261105.md), was default 1 while R3-7's gate was missed:
    better than resolve 1 standing and turning on the AFW captures, but mean 7.86 ms per warp (7.46-8.28, n 10) against 4, and no hands / walking capture); not for the
    headset before R3-7 (its gate: AFW captures, EDGE / NEAR better than resolve 1 standing / turning / hands, walking within 5 %, GPU under
    4 ms at 2816 - today 7.6-10.7 ms). Progress per R3 item in BUGLOG ("R3-1", "R3-2", ...).
    Found on the way (R3-2): with AFW on, the host warps this eye's own last image (and, with `afw_late_warp=1` as in your INI, the native
    eye's) from the PREVIOUS warp's destination pose instead of the image's own pose on every display frame that repeats an image. Fixed for
    resolve 3; resolve 1 (the default) keeps the old way unless `afw_src_own_record=1` (default 0, not written into your INI). Measured
    (BUGLOG audit 2317): with the old way the sweep warps from poses 0.2-0.6 mm / 0.4-1.1 deg off (up to 3.4 deg) and this eye's last image
    is dropped in 20 % of warps even with the head still; with the key 1 both are 0. Not a capture number yet, so not the default.
    Try in the headset only if you use AFW: `afw_src_own_record` 0 / 1, head turning, `afw_late_warp=1`: tell me if the wobble changes.

16. **N-DLSS-M (the hero mask into DLSS) - reopened:** `dlss_hero_bias` 0 (default) / 1 / 2 is in the installed DLL; not decided (BUGLOG
    R3-3 last step: +2..+8 pts of trail with the hands moving in afwcap_32 / 33, the mask inside the image-to-image spread). If you see the
    coloured band beside a moving hand, try `dlss_hero_bias=1`, then 2, and tell me which hand and against what background.
17. **DLSS jitter pairing (optional A/B)** (`dlss_jitter_pairs`, yours is 0): in the simulator pairs 1, 2 and 3 now keep the still world's motion
    vectors as clean as 0 (89.3-89.5 % against 89.6 % within 0.25 px). The old 0.3-0.6 px defect is gone. 1-3 give each eye more jitter
    offsets. If you want: compare 0 and 3 standing still on grass / foliage for shimmer. No default change.