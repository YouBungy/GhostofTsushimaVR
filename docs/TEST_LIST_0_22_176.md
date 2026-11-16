**Superseded by TEST_LIST_0_22_178.md.** # TEST LIST - the owner's headset, morning of 2026-11-05 (night branch `night-20261104`; installed: DLL 0.22.178, host 0.18.52 - both run in the simulator this morning; 0.18.52 has run in the simulator fixed-eye and alternating (afwcap_16 / 17), not with your INI)

Built and committed overnight; each item says what to look at and which key toggles it. Everything is in `GoTVR\gotvr.ini`
(the game reads it at start - restart after a change). Items are appended as the night items land.

## AFW (vr_afw=1)
1. **Native hands are back on** (`afw_native_hands` 1, migrated once by 0.22.176 - `afw_native_hands_v` 2 marks it). The warped eye's arms,
   katana and held things are drawn by the game from that eye's own camera. Look at your hands against the ground and against fog: one hand,
   no smeared second sleeve, no dark outline. Compare with `afw_native_hands=0`. Simulator impression: the arms are the native layer (tint:
   cyan), the torso / fur under the head when looking down is softer in the warped eye than in the native one.
   Also (audit 0413 note 12): it costs about 10 % of the ticks - watch the rate; when what Jin holds changes (draw / sheathe) two probe ticks are not
   shown - is a held frame visible?; an arm-shaped area up-left of each forearm showed ground in the tint shot - look for a wrong-parallax patch
   beside the forearms. If gotvr.log says `NHERO: OFF - the last session faulted`, set `afw_native_hands_faulted=0` to retry (0.22.178 reads it again).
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
   it does NOT ship (`afw_resolve` stays 1; resolve 2 is a shader since 0.18.49, item 15).

## Combat (0.22.174, approved 21:35-21:41)
5. Enemies take no damage while their melee attack strikes, during a combo's next blow and right before it lands; their first wind-up is
   open (trade hits). Dogs can always be hit. `enemy_attack_invulnerable=0` turns it off.
6. No enemy guard while it attacks (the spearman's blow thrown away with a clang should be gone).
7. A PLAIN parry opens that enemy for 2 hits / 4 s (`enemy_open_after_parry_hits` / `_ms`); a block opens nothing.
8. The anti-stun-lock block after 2-3 hits: one effect only (the game's block, or the game's hit reaction with your blow landing); never a
   finisher on an enemy with almost no health.
9. Way of the Flame: every blow for 7 s burns (`flame_vr_fire`); audit note 7: check whether a BLOCKED lit blow sets the enemy alight.

## Other
10. DRES (`render_size_dynamic` 1): only acts in AER / pair mode (audit note 5); in AFW it does nothing.

## Body (N10, 0.22.178)
11. **The body after a stop keeps its facing** (`fp_body_stop_hold` 1). Run, let go of the stick, and watch Jin's chest and arms for 2-3 s: they
    should not turn on their own (0.22.177 turned them 13 deg over 1.5 s, then up to 25 deg back when the idle pose came in). The hips may now
    settle a little under the chest instead. Turn your head past the dead zone (or snap): the body turns and squares up inside that turn.
    `fp_body_stop_hold=0` = 0.22.177 for comparison. `fp_body_slew_dps` (90) caps how fast the facing may change.
12. Check the sword grab right after a stop (the owner's "the body keeps turning when I stop movement, making it hard to grab the sword").

## Smoke (N9) - nothing to test
13. Not changed: the billboard basis was not found in the particle passes' constant blocks (BUGLOG N9). `vr_level_roll` stays off.

## AFW resolve 2 (research, OFF) - only if you want to look
15. `afw_resolve=2` (with `vr_afw=1`) draws the warped eye with the new gather resolve. GPU cost about 6.7 ms against 5.8 near the hands
    (GPU harness); live the warp's resolve pass logs 8-10 ms in the simulator for both resolves. Simulator, head still, rain, the fixed preview:
    alternating resolve 2 changes each eye 0.88-0.98 / 1.26-1.42 luma per frame against resolve 1's 1.10 / 1.73 (two runs vs one; the weather
    moves these numbers). On captures it scores better standing and worse walking (thin branches). Resolve 3 (the guide's
    design) is parked (item 16); leave it at 1 unless you want to compare.
16. **N-AFW-2 resolve 3 is PARKED** (not installed; `afw_resolve` stays 1): EDGE -13 .. -61 % standing / turning, worse walking / on the AER
    captures. The table is in BUGLOG "N-AFW-2 resolve 3 - PARKED" with its outputs in docs/night_20261104/r3/. No further resolve work until you
    have read it (audit 1819).
17. **N-DLSS-M (the hero mask into DLSS) is PARKED** (not installed). With the hands still, the masked eye's edge band was more hand-coloured
    (paired captures). With your hand moving and no mask, the simulator shows no trail (afwcap_24), so the outline you see in the headset is not
    reproduced here, and the mask is not judged for the headset. If you still see a coloured band beside a moving hand, tell me which hand
    and against what background.

18. **DLSS jitter pairing (optional A/B)** (`dlss_jitter_pairs`, yours is 0): in the simulator pairs 1, 2 and 3 now keep the still world's motion
    vectors as clean as 0 (89.3-89.5 % against 89.6 % within 0.25 px). The old 0.3-0.6 px defect is gone. 1-3 give each eye more jitter
    offsets. If you want: compare 0 and 3 standing still on grass / foliage for shimmer. No default change.