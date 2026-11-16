# AFW review: 0.22.73 - 0.22.76 / host 0.18.12 - 0.18.14 (main `9d691b6`) - what landed, what the measurements changed, what is left

Written 2026-10-31 by the second Claude thread against `docs/AFW_MASTER_PLAN.md` and `docs/AFW_REVIEW_RUBRIC.md`. Read: BUGLOG 0.22.73-0.22.76, the
diff `33cd62f..9d691b6` (`xrafw.h`, `afwmath.h`, `mvfix.h`, `host.cpp`, `gotvr.cpp` AFW / DLSS glue, `gotvr_shared.h` v28). Tags as before.

## 0. Verdict

Four of five master-plan phases have code; the gates were honestly measured and two of them **fail for reasons the plan did not predict**, which is the
useful outcome. Landed and verified on the simulator: the late warp (identity 100.00 % of 580 M samples; the owner's wobble reproduced with
`afw_render_cap 45` and removed - right eye +-39..53 px every other frame -> both eyes together, <= 11 px), the edge-mask prepass (the other eye's warp
0.24 ms, under the 0.5 ms gate), rubric 3.1-3.6 / 3.8, near-depth attach, the moving bit, summed object motion (90-94 % found), the AER right-tick
motion fix (186 px -> 1.5-9 px), the AER told-jitter fix, resets / warm-ups / history WARN, exposure checked (no AutoExposure - nothing to do), the
sky-safe isolated speck rule, per-phase GPU timers. Two corrections to my earlier analysis, from the measurements:

1. **Audit B1 was wrong about the mechanism and B7 about the cause.** The camera part of the hands' vectors is right (standing still: 0.2 px; the chain
   works). The hands move as if **fixed in the world** while Jin walks (|mv| ~200 px at 0.4 m) - they get no object motion for the body's travel. Route A
   would not have fixed that. And the 40-50 % far mismatch was **the jitter pairing**, not foliage or the pixel-centre convention (99 % with the game's
   own jitter). §1 and §2 are the designs for both.
2. **Rate is CPU-bound, not GPU-bound:** the tick is 12.5 ms at 2560 and 12.6 at 2816; tick-to-tick 16.8-17.8 ms, so ~4.3 ms per tick is spent outside
   the game's own tick. `render_size` is not the lever. §3.

## 1. The hands: why ~200 px, and the fix (Phase 1 gate)

**What the number says.** A point rigidly attached to the controller has true screen motion ~0 while Jin walks (it moves with the camera). A point
fixed in the world at 0.4 m moves ~150-200 px per two ticks of walking. The hands measure 197-220 px -> the velocity pass sees **previous world position
== current world position** for the hand pixels: the hero's *previous* skin palette (or previous local-to-world) that the velocity shader reads is not
"last tick's final pose" but equals this tick's `[INFERENCE from the measurement]`. Standing still that is invisible (0.2 px); walking it is the
world-static motion. The mod places the arms itself every tick (`fp::` / fbik pose writes), so the likeliest mechanisms are: (a) the mod writes its pose
into the buffer the engine keeps as "previous" as well (a double-buffered pose / palette where both halves are written, or a restore that lands in the
previous half), or (b) the engine builds the previous palette at the start of the tick from the pose the mod has *already* overwritten for this tick,
or (c) the hero's velocity is computed from the entity root's previous / current transform only and the mod's body-under-headset move updates both.
The same will hold for everything the mod poses: the katana, bow, blowgun, the held kunai (its "band"), and Jin's torso when the body is moved under
the headset.

**Two tests (one simulator session) that tell a from b from c.**
- T1: walk with the arms left to the game (the flute emote's arm ownership, or `fp` arms off): if the game-animated arms show small, sane |mv| while the
  mod-posed hands show 200 px, the mod's pose write is the cause (a or b). If the game's own arms also show ~200 px, it is c (root-based velocity).
- T2: a data breakpoint / `Insert` capture pair on the hero's previous palette buffer the velocity shader binds (the skinned-mesh velocity pass reads two
  palettes; the `KSCAN` / `SKIN` tooling already knows the hero's palette for the kunai work): who writes it last before the velocity pass - the engine's
  copy at tick start, or the mod's pose write.

**The fix that works whatever the cause (recommended): controller-rigid motion vectors for player-attached pixels, in `mvfix`.** The mod knows each
hand's controller transform this tick and two ticks ago exactly (and the held item's, which is a fixed offset from the hand). For a pixel on the hand /
forearm / held item at depth d: `p_world = unproject(u, v, d)`; `p_prev = T_hand(n-2) * T_hand(n)^-1 * p_world`; `mv = uv - project_prev(p_prev)` with the
eye's own previous camera - the exact two-tick motion, no summing, no doubling. Classification: depth nearer than ~1.2 m AND inside the projected
capsule of either arm (shoulder -> elbow -> wrist from fbik, radius ~8 cm) or of the held item (katana: hilt -> tip, bow: the limbs); everything else
keeps today's path. This is PureDark's ACR cockpit fix ("near geometry locked to a known rigid transform, cutoff 2 m") with the *exact* transform
instead of "camera translation", and it is what his per-game first-person weapon scripts do by hand. Side benefits: the `moving` bit for the warp then
comes from real controller motion (not the bogus 200 px), and the DLSS double of the hands and the held kunai's band go with it. Test: the walking
capture - hands' |mv| < 3 px (the controller's own two-tick motion), the static world unchanged; the mutation (T_prev = T_now) must fail it.
Fallback fix if the cause is (a)/(b) and cheap to reach: write last tick's final hand pose into the previous palette after the engine's copy
(`flatStreak`'s inverse) - but the rigid override is robust against future pose-path changes and also covers (c).

## 2. Jitter pairing dirties the vectors: the hypothesis and the one-line test

Measured (0.22.74): game's own jitter -> far match 99 %; `pairs 1/2` + `dlss_jitter_unjit 1` -> 21-29 %; `pairs` + `unjit 0` -> 94 %. So **zeroing the
"unjittered" slot-43 call makes it worse than leaving the paired jitter in** (the 0.22.54 fix). Reading: the game's "unjittered" call is not jitter-free;
the engine builds the velocity constants from the jittered projection and **de-jitters with the table row it believes was applied** (0.22.49 measured the
projection's jitter = the row x 2 / render size - the engine derives P20/P21 from the row). With `unjit 1` the mod zeroes the matrix but the engine still
subtracts the row -> an error of exactly one row (0.3-0.6 px); with `unjit 0` the matrix carries the mod's offset and the engine subtracts the row the
mod wrote - nearly right (94 %), the residual being whichever row the engine read vs the one `beforeUpscale()` rewrote later.

**Test = `dlss_jitter_pairs 3` (row-only):** write the per-eye offset into the table row the engine will read *before* `Cam_TemporalUpdate` builds the
projections, never touch `g[8]/g[9]` in `hSlot43`, `unjit` off, and let the engine's own de-jitter run. Expected: far match 99 % **and** 8 rows per eye
(DLSSJIT8). If it holds, `pairs 2`'s P20/P21 override and the whole `unjit` path were the bug since 0.19.50, and the owner's "the game's jitter is calmer"
was correct for the wrong reason. If it does not hold (far match still low), the engine de-jitters from a copy of the row taken earlier than the mod's
write - then move the write to the first point the engine reads the row (the counter increment hook) and retest.

## 3. Rate: CPU-bound - find the 4.3 ms

- `AFWTIME/s` splits tick-to-tick into the pace wait, the game's own tick and Present; the BUGLOG gives the sum (16.8-17.8) and the tick (12.5) - paste
  the split. Candidates for the ~4.3 ms outside the tick: (1) the pace wait's `Sleep(1)` granularity (1-2 ms per tick on a 1 ms timer, 15.6 on a default
  one - log `NtQueryTimerResolution` once; an event set by the host after `gvWriteEnd(poseSeq)` removes it); (2) the game window's Present - if the game's
  own VSync is on, the game thread blocks to the monitor (a 60 Hz monitor gives exactly ~58-60 renders/s - check the in-game VSync setting and
  `DXGI_PRESENT` sync interval; the mod can force interval 0 in its Present hook); (3) the publish copies on the game thread.
- Inside the 12.5 ms tick: `TICKWAIT/s` says where the game thread blocks; the mod's own per-tick work (fbik, body, trans copies, the cover compute, the
  per-eye bank copies) is on the same thread - a per-phase CPU timer for the mod's hooks (as the warp now has on the GPU) would show whether 1-2 ms are ours.
- Target: 72 renders/s = 13.9 ms tick-to-tick. With the tick at 12.5 ms that leaves 1.4 ms for everything outside it - the Sleep(1) wait alone can
  eat that. If the tick cannot come down, the late warp is what makes 58/s acceptable; then the Phase 0 gate becomes "late warp on, clip steady".

## 4. Smaller findings in the new code

- **Late warp cost reads 1.0-1.1 ms** vs 0.24 for the other eye's warp of the same work; the main thread suspects GPU contention with the game in the
  timestamps. Confirm cheaply: `afw_render_cap 30` leaves the GPU idle between renders - the late warp's time should drop to ~0.25 ms. If it stays at 1 ms,
  something in the late path is real (the splat reads 0.55-0.73: is it splatting at output size instead of render size for the native eye?).
- **Identity check on every late warp** (0.23 ms "identity + rest"): it is a proof, not a feature - run it 1 frame in 16 once a run has shown 100 %, or
  behind `afw_debug`.
- **Speck isolation 7**: the trade-off (a one-texel background line inside a hand kept) is the right default; the headset decides; `5` is the fallback.
- **`dup` masks bits 0-4** (`~31u`) - good; check `depthOut` (the warped eye's depth to the runtime) never carries the cover / moving bits either (it is
  computed, not copied, so it should be clean - one line to confirm).
- **Edge mask reuse** across the two warps keyed on A's tex/fence and the switches - good; the key should also include the katana-held flag (`prm3.y`)
  since `attach` depends on it (it may already be in `k[4]`; confirm).
- **Moving bit excluded from the cover composite and the fringe fallback** - good; it is not yet used to advect B (plan 3.8 second half) - fine for now.
- **Summed object motion found 90-94 %**: the other 6-10 % fall back to x2 - log the x2 share so a scene where it rises (fast hands, disocclusion) is visible.
- **`dlss_frame_delta`** gives each eye 37-40 ms on the sim (two ticks) - correct; the game set 0, so DLSS now has a delta it never had: watch for any
  change in its temporal behaviour in the headset (NVIDIA uses it for motion-based denoise / AA weighting).
- Not done, agreed deferrals: B2 tie-free key, C2 one-sided search (after the gates, so picture changes are not confused with speed changes), SSR/AO
  per-eye banks, Streamline hook removal, `render_size` vs recommended in the headset (sim says 2.00 x - the headset number decides).

## 5. What is left, in order

1. **§1 T1/T2 + the controller-rigid MV override** (a day): the Phase 1 gate (hands |mv| < 3 px walking) is the single largest remaining DLSS defect.
2. **§2 `pairs 3` row-only test** (an hour): if it passes, make it the default and retire `unjit`; 8 rows per eye at 99 % far match.
3. **§3 the 4.3 ms** (a session of logs; maybe an event-based pace wait and a forced Present interval 0).
4. Headset run with the new build: the Phase 0 gate clip (late warp on / off via Ctrl+Alt+B), the speck trade-off, attach on the lit blade, `AFW/10s`
   per-phase GPU, `DLSSMV3` hands-only, the recommended-size line. Then B2 / C2 / SSR banks from the rubric.
5. Plan B stays deferred.

## 6. For the owner - paste to the main thread
> Read `docs/AFW_REVIEW_0_22_76.md`. Good work - late warp proven, mask prepass under the gate, moving bit, AER fixed. Two designs for the two failed
> measurements: (1) the hands' ~200 px = the velocity pass sees previous == current for everything the mod poses (hands, held items, body) - run §1 T1/T2,
> then implement controller-rigid motion vectors in mvfix for player-attached pixels (depth < 1.2 m inside the arm / held-item capsules: `p_prev =
> T_hand(n-2) * T_hand(n)^-1 * p`, exact two-tick motion, no summing); gate: hands |mv| < 3 px walking. (2) `dlss_jitter_pairs 3` = row-only: write the
> per-eye offset into the table row before Cam_TemporalUpdate, never touch P20/P21, unjit off - expect 99 % far match with 8 rows per eye; if so retire
> the P20/P21 override and `unjit`. Then §3: paste the AFWTIME/s split, log the timer resolution, check the game's VSync / Present interval - the 4.3 ms
> outside the tick is the rate. Then the headset run with the late warp A/B.
