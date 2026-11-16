# AFW directive - 2026-11-05 15:30 ET (the owner, through the research thread). Supersedes the N-AFW-2 gate in NIGHT_PLAN_20261104.md.

## The decision
The owner has read the resolve 3 table (BUGLOG "N-AFW-2: resolve 3 in the host shader" and "PARKED"). His decision: **resolve 3 - the
AFW_RENDERING_GUIDE design - is the AFW implementation of this project. It is un-parked. It is not to be replaced by, merged into, or
re-tuned toward resolve 1 or 2.** The work continues until it ships as the default, measured the way the guide measures it. Resolve 1
stays only as the fallback behind its refusals.

## Why the park was wrong (and the gate was wrong, not the design)
BUGLOG L9144-9145 already says it: afwcap_8 / 10 / 11 / 12 are **AER captures** - their "other eye" image A is the SAME game frame as
the truth T, so a ladder that takes the world from A pays nothing for motion there, and a held-first ladder (guide 7.1) pays the full
tick of motion by construction. Under real AFW, A is one tick older than the target and A-first pays the same tick. The walking AER
captures therefore cannot judge resolve 3 against resolve 1; they only measure the hands at one moment (N2). On the AFW captures the
design already wins (cap16 EDGE -36 / -37 %; cap10 / 11 / 13 -13 .. -61 %) and the one AFW walking loss (cap17, +3 %) is the
guide's §4.5 / §8 motion model not being built yet (the held world moves by XR poses only - no game camera, no checks).

## The gate from now on (the guide's own, §14.3)
1. **AFW captures only** for the resolve decision: a standing, a turning, a walking and a hands-moving capture taken with AFW on
   (afwcap_16 / 17 class). Truth for the rebuilt eye = the same eye's native image on the NEXT present; score only STILL frames for the
   number, walking frames for the tint and the crops.
2. Resolve 3 ships as default when, on those captures: EDGE and NEAR better than resolve 1 on standing / turning / hands; walking within
   5 % on ALL with the §8 motion model in; the PNG crops show one pair of hands, no tiles, no outline; GPU per warp (whole cost, all
   passes, measured - audit 1819 FIX 1a) under 4 ms at 2816.
3. AER captures are used for one thing: the same-moment hand checks (N2).

## The order of work (guide sections in brackets; each a commit with its number)
R3-1 Restore the host shader from d4bc8c0 (xrafw3.inc, wiring, harness R3), rebuild as host 0.18.54, harness >= 99.9 %, simulator smoke.
     Measure the WHOLE per-warp cost with the seed draws stamped in their own bucket.
R3-2 The motion model for the held source [§4.5, §8]: the game camera per image (position + camera-relative VP, or the DLL's eye anchor
     delta per tick - the DLL has both; publish them with the image), `mD` = held camera minus target camera, the four checks (basis,
     turn, eye, camera jump) with the XR-pose model as the per-present fallback; refusals counted on the beat line with the worst value.
     Gate: cap17 world EDGE no longer loses; walking tint shows no red/magenta bands beside static geometry.
R3-3 The foreground [§9]: the drawn hero mask is already there (nhero twin A, bit 5) - make the three "foreground outranks depth" rules
     explicit (seed near half, fill = world seeds only, a foreground fresh sample never makes the world stale) and the empty-mask =
     unknown rule; hands from the FRESH clean image (rule 1), the held eye's hands moved rigidly by the controller delta where the
     fresh eye cannot see them (rule 2, edge band 25 %). Native hands (nhero) stay on top where present.
R3-4 The stale test with the neighbourhood minimum and 0.015 tolerance [§7.3]; the near-miss and fill rules as written [§7.4].
R3-5 The beat line that accounts for every present and every refusal [§14.1]; the tint per rule [§14.2]; `afw dump`-style capture of N
     consecutive presents with both records (we have Ctrl+Alt+F9 - make it N presents).
R3-6 The synthetic host test with a negative control per rule [§14.5] - N-AFW-4 exists; add resolve 3's rules to it.
R3-7 Default `afw_resolve 3` on the gate above; TEST_LIST for the headset; the fixed-eye vs alternating comparison in the list.

## What does not happen
- No new rule keys on resolve 1; no re-tuning of resolve 2; no blending of resolve 3 with resolve 1's answer except the fallback on a
  counted refusal.
- No park of resolve 3 on an AER-capture number. A missed R3 sub-gate is written down with its number and the next sub-item starts;
  the code stays on the branch behind `afw_resolve 3` (default 1 until R3-7).
- The owner's INI is not edited except for new keys with their defaults.

## For the auditor
Every audit of this branch now carries a section "Guide conformance" with these lines, each PASS / GAP / N/A with a file:line:
one render per tick + exact pose per image (§4.1-4.2) | depth per image, signed by the mask (§4.4, §4.9) | game camera per image + four
checks (§4.5, §8) | grips per image (§4.7) | clean image before overlays (§4.8) | seed maps half-res with sheet flag + 3 refinement steps +
edge rescue (§6) | ladder rules 0-8 in order with tints (§7) | stale test with neighbourhood minimum (§7.3) | fill = farthest world
seed (§7.4) | foreground outranks depth x3 (§9.8) | DLSS bias mask (trap 21) | beat line (§14.1) | capture + replay (§14.3-14.4) |
host test with negative controls (§14.5). A GAP that R3-n is meant to close is NOTE until that item; any other GAP is FIX.

## Performance (added 2026-11-05 20:05 ET) - the owner: "make sure performance does not degrade too much"
Budgets, measured in the simulator at the owner's settings (render 2816, DLSS Quality, 72 Hz display) and written in BUGLOG with every
commit that touches the host warp, the DLL's per-tick path, nhero, DLSS or the publish path. The reference row is the last audited
number, and the night's starting row is: resolve 1 per warp 3.3-3.6 ms (host 0.18.45), resolve 3 compose alone 4.6-4.8 ms (0.18.53,
whole cost not measured), native hands ~10 % of game ticks, game 117 ticks/s = 58 pairs/s at tick 8.6 ms, host 71 of 73 fps, RATE
WARNING 80-84 %.
1. **Per-warp GPU, whole cost** (all passes: clear, seed maps, compose, hero, temporal, pyramid if any; the `AFW/10s` GPU figure with
   the seed draws in their own bucket): resolve 3 ships at <= 4.0 ms at 2816; any commit that adds > 0.3 ms to the last audited
   number needs a number that justifies it (EDGE / NEAR on an AFW capture) in the same commit, else it is a FIX.
2. **Game thread**: ticks/s at the simulator's reference scene within 5 % of the last audited row; the native-hands cost stays
   <= 12 % of ticks; `AFWTIME5/s` per-system worst ticks no worse than +0.5 ms.
3. **Host**: fps at the display rate (72) in the simulator with no new `RATE WARNING` level; frames/s to the headset = display rate
   in AFW (one present per tick).
4. **No new per-frame stall**: no readback, fence wait, map or file write inside a present or a tick (captures are diagnostics on a
   key, never per frame); any `Wait`/`Map` added on the frame path is a FIX regardless of the measured number.
5. **Memory**: AFW's extra VRAM (seed maps, layers, masks) stays under 600 MB at 2816 (PureDark's AFW: ~500 MB); the number is in BUGLOG.
The audit checks these on every commit in scope: a missing before/after line is a FIX ("no perf number"); a crossed budget is a FIX
with the number; a budget crossed twice in a row without the justifying quality number is a REVERT of the second commit.

## OWNER'S ORDER - 2026-11-05 20:10 ET (overrides the gate above and anything in the plan that says otherwise)
1. **`afw_resolve 3` is the DEFAULT, now.** Not after a gate. The standing / turning numbers (afwcap_40 / 41 / 42: EDGE -20 .. -48 %,
   NEAR -4 .. -72 %) and the walking capture within 5 % are the quality decision, and the owner has made it. Build the host with the
   default changed, write the new default into the owner's gotvr.ini (`afw_resolve=3`) and install the pair on his PC with md5s in
   BUGLOG. Resolve 1 remains only the counted-refusal fallback.
2. **`afw_native_hands` default 0 for AFW**, and 0 in the owner's INI. Resolve 3's rules 1 / 2 (hands from the fresh eye, the held
   hands moved by the grips where unseen) are the hands. Native hands stay as a key the owner may turn on; never a default again.
3. **The performance budget is an optimisation target, not a gate on the default.** The 4 ms figure stays as R3-8's goal: skip every
   resolve-1 pass resolve 3 does not read (done in 0.18.63: 7.46 ms), then the resolve pass itself (3 steps x 2 sources x rescue:
   early-out on a consistent first candidate, half-res refinement for the held world where the seed is a clean surface, VRS 2x2 on
   the compose like PureDark's `AFW_ShadingRate`), then the seed passes. Every step a number; no quality number may fall for it (EDGE /
   NEAR on afwcap_40-42 within 2 %). The budgets in the Performance section still produce FIX lines for regressions ABOVE the
   current row; they never justify a default change back to 1.
4. **Nothing moves the default back.** A commit that sets `afw_resolve` to anything but 3, or `afw_native_hands` to 1 by default, or
   that gates resolve 3 behind a new condition, is a REVERT in the audit, no discussion. "Gate missed" is not a reason; the owner
   decides the gate and has decided.
5. The missing captures (hands moving, a walking one) are still wanted for the record - as research, not as a condition.
