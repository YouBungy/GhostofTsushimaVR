# AFW review: 0.22.65 - 0.22.72 / host 0.18.7 - 0.18.11 (main `33cd62f`), graded against `docs/AFW_REVIEW_RUBRIC.md`

Written 2026-10-30 by the second Claude thread. Read: the diff `0ec67eb..33cd62f` of `xrafw.h`, `afwmath.h`, `mvfix.h`, `host.cpp`, `trans.h`, the AFW
glue in `gotvr.cpp`, BUGLOG 0.22.65-0.22.72, `docs/research/afw-dlss-research-0-22-68.md`. Verdicts: **PASS / FAIL / OPEN** per rubric item;
`[CODE]` read in the source, `[LOG]` from the owner's u1030 / u1030b runs as recorded in the BUGLOG, `[INFERENCE]` reasoned.

## 0. Verdict in five lines

1. **The single biggest problem is not in the warp: the game delivers ~55-58 one-eye renders a second to a 90 Hz headset** `[LOG u1030b: "~55 new
   eye images a second at render_size 3072 against the 90 Hz headset, each first shown 2.5 headset frames after its pose"; 0.22.72: "cap 58 pairs/s,
   host 90 fps"]`. Each eye is native at ~29 Hz, 35 of every 90 host frames carry no new image, and the runtime (Virtual Desktop) re-shows them
   rotation-only (the owner's depth-layer A/B changed nothing). That is Meta's "one eye per frame with rotation-only timewarp = worst of both worlds"
   and it is the wobble, the jitter and most of the "double image" the owner keeps reporting. No resolve change can fix it. §1.
2. **The transparency layer (plan A) is well done** - measured, fail-closed, cheap (~4 %), no colour heuristics - with one gap: effects attached to a
   moving near thing (the burning blade in your hand) now lag one tick in the warped eye. A cover-driven near-depth attach fixes that for free. §3.
3. **Plan B is still correct but no longer worth its cost now that the facts are in**: the layer is 12 passes (45-56), not one; it is drawn pre-tonemap,
   pre-DLSS, in HDR, on job threads; and the game is already below display rate. Defer it; §4 says how to do it if the owner insists.
4. **The late warp (0.18.8) was the right idea, abandoned for the wrong reason.** It is what decouples the game rate from the display rate on a runtime
   without positional timewarp - exactly the owner's situation. It needs a simulator proof (static invariance), not a headset trial. §2.
5. Of the rubric's 18 pre-filed defects, 2 are fixed (history blend off, fringe halo), 16 remain; the six small definite ones (§6) should go in first.

## 1. Rate: the game must make the display rate, or the host must make up the frames (rubric A1/A2: FAIL)

- Facts `[LOG]`: 55-58 renders/s; render_size 3072 (DLSS); 90 Hz runtime; "each image first shown 2.5 frames after its pose"; the simulator never
  shows the problem because the simulator's game runs at full rate.
- Consequence: per eye the picture refreshes at 27-29 Hz; the two eyes refresh out of phase; the runtime shows 1-, 2- and 3-frame-old images with
  rotation-only timewarp, so anything with parallax (everything nearer than ~20 m) jumps against the far background every time an eye's image is
  replaced - the "medium-distance wobble" of AFW_PERF_AND_WOBBLE_HANDOFF W1, now with the depth layer apparently ignored by the runtime.
- **Do first (no code):** `xr_display_hz 72` (VD is at 72 already - the runtime offered 90 and the host took it) and lower `render_size` until
  `AFWTIME/s` shows the game's own tick <= 12.5 ms in a village scene (3072 -> ~2560 is -30 % pixels). Target: `AFW/10s new native images` >= 700
  per 10 s at 72 Hz, `same eye twice` 0, `first shown ... frames after its pose` <= 1.5. Then re-judge wobble. Everything else in this review is
  secondary to this one measurement.
- **Reproduce the wobble on the simulator** so it stops being headset-only: `xr_game_fps_cap 45` with the simulator at 90 Hz (the simulator's
  compositor reprojects rotation-only like VD) - the pose sweep of 0.22.69 should then show the eyes alternating by a frame of head motion.
- **Code:** a one-line warning every 5 s when renders/s < 0.9 x display Hz (rubric A2) - the owner cannot see this condition today.

## 2. The late warp: finish it, do not drop it (rubric A4/A5/G2: OPEN)

- Why it matters: with the game under display rate, the ONLY way to keep near things steady is positional reprojection of **both** eyes to the current
  pose every display frame, in the host, through the depth the host already has. That is Meta ASW 2.0's PTW done by us because the runtime does not.
  PureDark submits both eyes from one pose and relies on Oculus/SteamVR PTW; on VDXR that help may not exist `[INFERENCE from the owner's depth A/B]`.
- Why 0.18.8 broke `[INFERENCE]`: the published image pose `GvSlot::pose` IS the host's located LOCAL-space view (`buildPacket`: `p.pose = eye[e]`
  straight from `S->eye`, `gotvr.cpp` L2555-2576 `[CODE]`), and `lateDst = v[e].pose` is LOCAL too, so the spaces match. Two candidates that do not:
  (a) `g_hdSameEyes` / `sameEyes()` rewriting the sample; (b) the native-eye path of `warp(..., native=true)` (A = own image, B = other eye) using
  `sa.fov` while `lateDst` was located for `target = predictedDisplayTime + leadNs` (the render lead, ~30 ms ahead) - a 30 ms over-prediction on BOTH
  eyes is harmless for rotation but every translation error becomes stereo error. Neither was tested: 0.18.8 went to the headset without a simulator
  run, and 0.18.9 only verified "off" on the simulator.
- **How to finish it (simulator first, two tests, then the headset):**
  1. `lateDst` from `xrLocateViews` at `fs.predictedDisplayTime` (no lead) - the host's warp runs right before submit; the lead is for the game.
  2. Static-invariance test (ET velocity report A4.8): head still on the simulator, late warp on -> the late-warped native eye must be pixel-identical
     (|diff| < 1/255 on > 99.9 % of pixels) to the native image; log the number every 10 s (`AFW/10s late-warp identity`). Any space or fov bug fails this at once.
  3. Pose-sweep test (0.22.69's): yaw +-20 deg at 0.25 Hz, `xr_game_fps_cap 45` - the far field of both eyes must follow the submitted pose with no
     frame-to-frame alternation; near objects (the hands) must not jump.
  4. Only then the headset, with Ctrl+Alt+B as the live A/B.
- Cost: one more splat + resolve per display frame (today's warp runs once per new image and is reused otherwise; with the late warp it runs every
  frame for both eyes). At 0.9-1.2 ms a warp `[LOG sim 0.18.10]` that is 2-2.4 ms per 11 ms frame - too much; §5 brings the warp back under 0.5 ms first.

## 3. The transparency layer (plan A): PASS with one gap (rubric F1-F3)

What is right `[CODE trans.h, xrafw.h L158-167]`: the layer is measured (before at the first body >= 45, after at the first >= 57, pass 56's own thread
only, learned targets, fail-closed clearing of the low bits on every depth copy); cover = |after - before| / (0.05 + before), 3x3 dilated, 4 bits in the
depth; the host composites this eye's own last render rotation-only where cover(A at source) or cover(B at rotation) > 0.02, weight = max of the two;
fringe rejection skips covered texels; magenta tint; share logged. Cost ~4 % of renders `[LOG]`, `afw_trans_cover 0` removes it. This is the plan as
written and better (passes 45-56 found by sweep, pass-table hook not needed).

**The gap - effects riding a moving near thing.** B is this eye's render one tick ago; the katana's fire in B is where the blade WAS. In the warped eye
the flame trails the blade by a tick (1-3 cm at a swing) while the blade itself (opaque, warped from A) is current - the fire detaches from the
blade in one eye, alternating. The same for sparks on a parry, the smoke bomb leaving the hand, a torch carried by an enemy.

**Fix - cover-driven near-depth attach (plan B-lite, a day):** 0.18.10's fire trick without the colour test. In the splat, for a texel with cover > 0.3:
search the 6 rings x 8 directions (2-22 texels, the 0.18.10 code) for the nearest depth; if that depth is >= 2x nearer than the texel's own, the texel
is "attached": splat it at the near depth AND mark it (bit 5 of the cover nibble, or a second nibble) so the resolve takes A for it (current tick,
moves with the blade) instead of B. Effects with no near neighbour (smoke, mist, a campfire against a wall 3 m back) stay on the B path. Keep the
1.5 m floor for world effects. The resolve rule becomes: `attached ? A at near depth : B rotation-only`. Test: afwmath (attached vs free), and in the
headset the lit blade swung fast - the fire must stay on the blade in both eyes.

Two smaller notes: (1) the cover's 4 bits sit in the depth mantissa (<= 15 ulp, ~1e-6 relative) - harmless, but the `dup` native depth hands them to the
runtime too; mask them (`asuint(d) & ~15u`) in `dup` and in `depthOut` for cleanliness. (2) cover weight 1/15 steps: a faint mist (0.1) is 90 % A at the
background depth - correct, mist is near the background anyway.

## 4. Plan B: still correct, no longer the best next step

What we now know changes the arithmetic:
- The layer is **passes 45-56**, drawn into the **HDR R16G16B16A16 scene target before the tone map and DLSS**, in chunks on **child contexts / job
  threads** `[LOG 0.22.72 research]`. A second masked run must therefore re-run 12 passes with eye B's view constants (pass 13 + `hSlot43(camB)` +
  `RV_SNAPSHOT(V2)` as the same-frame second run does), over eye A's opaque HDR (`pre` copied back in), against eye A's depth (B's particles clipped
  by A's occluders at silhouettes), then `deltaB = post2 - pre`, then `pre`'s state restored for the rest of the frame.
- The composite crosses the tone-map / DLSS boundary: `deltaB` is HDR at render size; the warped eye is tone-mapped 8-bit at output size. It needs
  the engine's exposure and curve (`out = TM(TM^-1(warped) + exposure * upscale(deltaB))`) - any error is a brightness mismatch of the fire between
  eyes, i.e. a new half-rate flicker on exactly the effects we are fixing. Plan A has no such seam: it uses the engine's own final pixels.
- The game is under display rate (§1). Plan B adds GPU (12 passes' transparents, ~0.3-1 ms) and CPU (the second view's list build on the game thread -
  the same-frame second half cost 3.4-6.3 ms for all passes; masked to 12 it is less but not nothing) to a tick that is already too long.
- What plan B buys over plan A + B-lite: full-rate (not half-rate) free-floating effects in the warped eye. Smoke and mist are slow; sparks are
  attached (B-lite); the remaining case is a fast free particle (a thrown firecracker's burst) seen one tick late in one eye - small.

**Recommendation:** do B-lite (§3), defer plan B until (a) the game holds the display rate with headroom and (b) a headset run still shows a
transparency fault plan A/B-lite does not cover. **If it is done anyway**, in this order: R0 the engine's tone-map curve and exposure (dump the
tone-map pass's constants once; render a grey ramp flat to fit the curve); R1 `maskSecondRun({13, 45..56})` on eye B's camera on the simulator with
`r1::onFault` armed - does it draw, what does it cost (`AFWTIME/s` second-half ms); R2 `deltaB` published as a 7th shared texture (R11G11B10F, render
size) under the same slot/fence discipline; R3 host composite where `coverB > 0`, bilinear upscale, tone-map matched; A/B against plan A with the
magenta/cyan tints and the brazier / torch / lit-blade tests. Gate it live: plan B only while the game's tick has >= 2 ms of headroom, else plan A.

## 5. Performance (rubric H1-H3: FAIL on evidence; the warp grew 5x)

- `[LOG]` 0.18.3: 0.17-0.23 ms a warp. 0.18.10: **0.9-1.2 ms a warp** (simulator). What was added per output pixel since: fringe rejection 25 loads of
  DA (5x5) + the edge test 9 loads + cover 2 loads + the 8-neighbour rule 8 loads + `own()`/`ownIter`; ~45 texture loads per pixel at 2560^2 =
  ~300 M loads per warp `[CODE xrafw.h L98-166]`. At 90 Hz that is ~10 % of the GPU, and §2's late warp would double it.
- **Fix (a day):** move the per-A-texel work out of the resolve into one render-size prepass on A's depth when a new image arrives: an R8 "edge
  mask" with bit 0 = fringe (5x5 has a texel > 1.15x nearer), bit 1 = depth edge (3x3 range > 1.15x), bit 2 = cover > 0.02 (from the low bits),
  bit 3 = attached (§3). The resolve then does one load instead of 36. Expected: back under 0.4 ms. Also: the 8-neighbour rule can read the map
  once into groupshared memory in a compute resolve instead of 9 loads per pixel (bigger change; only if still needed).
- Log **max** per 10 s beside the average (rubric H1); the owner's "hand in face" case is the worst case and the average hides it.
- Reuse (`lastKey`, `xrafw.h` L270): `afwDst` is recomputed from this frame's `xrLocateViews` every frame; if the runtime's IPD transform has float
  noise the key never matches and the warp re-runs for an unchanged image. Check `nReused` in a headset log where renders < frames: it should be
  about (frames - new images). If ~0, quantise `afwDst` to 0.1 mm / 0.01 deg before the key.
- `trans.h`: two full-res HDR copies per tick (8 B x 3072^2 x 2 = 150 MB/tick, 8.7 GB/s at 58 Hz) measured at ~4 %. Acceptable; if it ever matters,
  the `after` copy can be replaced by computing the cover at the >= 57 body from the live target (a dispatch on the game's list - the driver crash
  seen at the velocity pass makes this a "try on the simulator first" item).
- Two depth copies of the same plane per tick (`dep::scratch` and `mvfix::zT`) - one would do (rubric H4).

## 6. The rubric's pre-filed defects: status on `33cd62f`

| # | Item (rubric §3) | Status | Note |
|---|---|---|---|
| 1 | `S->afwOn` written 0 then 1 per tick | **open** `[CODE gotvr.cpp L2462/L2471]` | one write |
| 2 | `depthW/H/Near/Frame[ti]` outside the slot seqlock | **open** `[L13450-13452]` | move into GvSlot |
| 3 | `lin()` unconditional vs swapchain format | **open** `[xrafw.h L169; host.cpp L107-109]` | `srgbOf` only maps 8-bit UNORM; log the format |
| 4 | `content[]` letterbox ignored | **open** | refuse + log when `content[2] != 0` |
| 5 | A's depth state for the PS when `!hasB` | **open** | `NPSR \| PSR` |
| 6 | Warped eye declared with B's fov/frame/ticket | **open** `[host.cpp L680]` | use A's |
| 7 | Speck rule: sky `1u` counts as "infinitely far", concave silhouettes fatten | **open** `[xrafw.h L100-101]` | `a == 1u` branch + isolation >= 7 |
| 8 | `src 3` = B unwarped at the same uv | **open** `[L123]` | rotation-only (the cover path already has the code: `ubr`) |
| 9 | History blend ungated by motion | **fixed** (default 0, 0.18.8) | keep 0 until a moving mask exists |
| 10 | `pick[e].pose` carries `afwDst` into the next frame | **open** `[L680]` | separate declared pose |
| 11 | mvfix idle when `dlss_eye_chain=0`, no log | **n/a for the owner** (chain is on `[LOG u1030b]`) | still add the log |
| 12 | mvfix range 3 m | **open** `[gotvr.cpp L542]` | enemies past 3 m keep half-length vectors |
| 13 | mvfix gate flaps (40-50 % match) | **open** `[LOG u1030b]` | median residual on low-\|mv\| pixels; hysteresis |
| 14 | Row search 2R + 4R per hole pixel, no max logged | **open** | disparity-derived range |
| 15 | `lastKey` reuse vs `afwDst` noise | **open** | §5 |
| 16 | `dropShared()` without a GPU idle | **open** | |
| 17 | Two depth copies per tick | **open** | |
| 18 | `afwDebug` comment rot | **open** | now bits 0 tint, 1 own-first, 2 depth layer off, 3 late off |
| + | Thin dark halo at edges (rubric C7) | **fixed** (edge-nearest fetch, 0.18.11) | |
| + | Second outline of hands (fringe) | **fixed** (fringe rejection 0.18.8; dilation off) | |

Also new in this build and worth a look: the splat still `floor`s (B1), still 32-bit `asuint(depth)` with ties (B2), the hole search is still two-sided
"farther of l/r" rather than one-sided toward the background (C2).

## 7. Order for the main thread

1. **§1 rate** (INI only, today): `xr_display_hz 72`, `render_size` down until the tick <= 12.5 ms; read `AFW/10s` new images / frames; re-judge wobble.
   Add the < 0.9 x Hz warning. Reproduce on the simulator with `xr_game_fps_cap 45`.
2. **§5 edge-mask prepass** (a day): the warp back under 0.5 ms; log the max. This also makes §3 cheap.
3. **§6 items 1-6** (an hour each at most) and item 8 (the `src 3` rotation-only - reuse the cover path's `ubr`).
4. **§3 B-lite** (a day): cover-driven near-depth attach; the lit blade test.
5. **§2 late warp** (two days): `predictedDisplayTime` pose, the static-invariance number, the capped-rate sweep on the simulator, then the headset.
6. Plan B: deferred; §4 is the recipe if the owner still wants it after 1-5.

## 8. For the owner - paste to the main thread
> Read `docs/AFW_REVIEW_0_22_72.md`. The transparency layer is good; keep it. Two things come before anything else: (1) the game renders ~58 eyes/s
> for a 90 Hz headset (u1030b) - set `xr_display_hz 72`, lower `render_size` until `AFWTIME/s` tick <= 12.5 ms, add a warning when renders/s <
> 0.9 x Hz, and reproduce the wobble on the simulator with `xr_game_fps_cap 45`; (2) the warp went from 0.2 to 1.1 ms - move the fringe / edge /
> cover tests into one render-size edge-mask prepass so the resolve does one load, and log the per-10 s max. Then rubric §3 items 1-6 and 8, then
> §3 of this review (cover-driven near-depth attach so the burning blade's fire stays on the blade in the warped eye), then finish the late warp
> with the simulator proofs in §2 (pose at `predictedDisplayTime`; static-invariance identity; capped-rate sweep) before any headset run. Plan B
> stays deferred - §4 says why and how if we ever do it.
