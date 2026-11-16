# AFW master plan: DLSS + warp + rate, in one order (for the implementing thread)

Written 2026-10-30 by the second Claude thread. Merges `docs/AFW_REVIEW_0_22_72.md` (the warp, the rate, plan A/B), `docs/DLSS_STEREO_PLAN.md`
(DLSS per eye) and `docs/AFW_REVIEW_RUBRIC.md` (acceptance) into one sequence for AFW. Everything in `DLSS_STEREO_PLAN.md` applies to AFW -
§3.3 (object motion) exists only for AFW. The AER addendum's warnings do not apply here except W3 (route B needs per-eye SSR/AO banks) and W7 (rate).

## 0. Why AFW is the mode where all of this matters most

In AFW every tick is simulated and one eye is rendered per tick; the host warps it into the other eye. So three clocks disagree unless we make them
agree: each eye's **DLSS history is 2 ticks old**, the engine's **camera motion vectors span 1 tick to the other eye's camera** (unless the chain
re-aims them), **object motion spans 1 tick**, and the **warp reads the same depth and motion vectors**. Any mismatch shows twice: once inside DLSS
(a trailing copy in that eye's reconstruction) and once in the warp (the other eye inherits it, one frame later) - the "double image that alternates".
On top of that the owner's game runs ~58 ticks/s against a 90 Hz display, so the host also shows stale images rotation-only between new renders.

## 1. Phases (each ends with a measurable gate; do not start the next before the gate passes)

### Phase 0 - make the rate honest (INI + two log lines; today)
- `xr_display_hz 72`; lower `render_size` until `AFWTIME/s` tick <= 12.5 ms in a village; target `AFW/10s new native images` >= 700 / 10 s,
  `same eye twice` 0, `first shown ... frames after pose` <= 1.5. Add the WARN when renders/s < 0.9 x Hz.
- `render_size` ~1.0-1.2 x the runtime's recommended per-eye width (log recommended vs set).
- Reproduce the wobble on the simulator with `xr_game_fps_cap 45` at 90 Hz (the sim's compositor is rotation-only like VD).
- **Gate:** one headset clip + log at the new rate. If the wobble is largely gone, Phases 1-4 are about the remaining double image and edges.

### Phase 1 - DLSS inputs right per eye (DLSS_STEREO_PLAN §3.1, 3.2, 3.5, 3.4; two to three days)
1. **Object-pixel camera motion per eye** (§3.1): route A (this eye's previous camera into the G-buffer velocity constants) after its R0; else route B
   (`dlss_eye_chain 1` default under `vr_afw 1`) + per-eye SSR/AO/prev-depth banks. `DLSSMV/s` says "idle: dlss_eye_chain 0" when that is why.
2. **Jitter** (§3.2): `dlss_jitter_pairs 2` (per-eye phase counter over the game's own 8 offsets), phases from the quality mode, `jit::reset()` on
   feature recreate / size change, per-eye `counter & 7` histogram in `DLSSJIT/s`.
3. **Resets** (§3.5): `md` += chain, afw, mvfix enabled/gate, unjit; cut counted per `Cam_TemporalUpdate`; 30-frame warm-up after pause / menu,
   90 after size or mode change (also gates the mvfix gate and the host's trust in B); history-interval WARN + auto-reset.
4. **Exposure** (§3.4): decode create flags; `dlss_auto_exposure 0` -> one exposure texture for both features; per-eye output luma in `DLSSEYE/s`.
5. `InFrameTimeDeltaInMsec` = 2 ticks per eye if the game sets the key.
- **Gate (simulator + headset):** walking, head still, chain/route A on: the hands' |mv| in the velocity capture ~0 instead of ~parallax; DLSS double
  of the hands gone in the native eye; `|L-R| luma` < 1 %; histogram shows 8 rows per eye.

### Phase 2 - object motion for the 2-tick history (DLSS_STEREO_PLAN §3.3; a day)
1. Sum the intermediate (other-eye) tick's `(mv - cam)` with this tick's, reprojected through depth; x2 only where the previous sample is missing.
2. Dead-band 2.5/2160 on the summed term; depth-adaptive range (full to 10 m, 0 by 20 m).
3. Gate on the median residual of low-|mv| far pixels with hysteresis; pick the pixel-centre convention from `ST[2]` vs `ST[3]` once; match the depth
   ring entry by the bind pointer.
- **Gate:** indoors, no wind, head still: far-match > 90 %; a swung katana shows no over/undershoot trail in the native eye.

### Phase 3 - the warp consumes the same truth (AFW_REVIEW_0_22_72 §5, §3, rubric §3 items 1-8; two days)
1. **Edge-mask prepass** at render size when a new image arrives: fringe (5x5 > 1.15x nearer), depth edge (3x3), cover > 0.02, "attached" (cover with a
   >= 2x nearer neighbour within 2-22 texels), and - new from Phase 2 - **moving** (`|mv - cam|` > 2.5/2160 at the source texel, published by `mvfix`).
   The resolve does one load instead of ~36. Warp back under 0.5 ms; log the max per 10 s.
2. Resolve rules from the mask: nearest-neighbour colour at depth edges (done 0.18.11); fringe skip (done); `attached` -> A at the near depth
   (the burning blade stays on the blade); free cover -> B rotation-only (done); **moving -> never B / history / own-image sources** (PureDark's mask
   10) - the warp's last double-image source.
3. Rubric §3 items 1-8: single `afwOn` write; depth metadata inside the slot; `lin()` only for sRGB; `content[]` rect; PS depth state; A's fov /
   ticket for the warped eye; sky-safe speck rule with isolation >= 7; `src 3` reprojected rotation-only (reuse the cover path's `ubr`).
4. Splat: `round(u*sz - 0.5)`; one-sided hole search toward the background (eye sign); 64-bit tie-free key if SM 6.6 is available via a dxc fallback,
   else 24-bit depth + 8-bit source parity.
- **Gate:** `AFW/10s` GPU avg < 0.5 ms, max < 1.5 ms in a hand-in-face test; afw_debug: magenta on effects, no green/yellow on hands when moving;
  brazier / torch / lit-blade tests pass; hands show no second outline.

### Phase 4 - decouple the display rate: the late warp (AFW_REVIEW_0_22_72 §2; two days)
1. `lateDst` from `xrLocateViews` at `predictedDisplayTime` (no lead).
2. Static-invariance test on the simulator: head still -> late-warped native eye pixel-identical (> 99.9 % within 1/255) to the native; logged.
3. Capped-rate pose sweep (`xr_game_fps_cap 45`, yaw +-20 deg): far field follows the pose, no alternation, hands do not jump.
4. Then the headset with Ctrl+Alt+B as the live A/B. Only affordable after Phase 3's prepass (two warps per display frame).
- **Gate:** the sim tests above; in the headset, the Phase 0 wobble clip re-shot at the same rate shows steady near objects.

### Phase 5 - plan B (engine-drawn transparents for the warped eye) - deferred
Only if, after Phases 0-4, a headset run still shows a transparency fault that plan A + "attached" does not cover; recipe in AFW_REVIEW_0_22_72 §4
(tonemap curve R0 -> masked second run {13, 45..56} on eye B's camera -> `deltaB` as a 7th shared texture -> tonemap-matched composite, gated on tick
headroom).

## 2. What each phase removes (so the owner can tell which symptom is which)

| Symptom the owner reported | Removed by |
|---|---|
| whole-object wobble at medium distance, "choppy", image 2-3 frames late | Phase 0 (rate), Phase 4 (late warp) |
| trailing / double hands and katana in the native eye | Phase 1.1 (camera term), Phase 2 (object term) |
| the same double image inherited by the warped eye | Phase 3.2 (moving mask) |
| shimmer / crawl on thin edges, "DLSS jitter" | Phase 1.2 (8 rows per eye), Phase 1.3 (no stray resets) |
| brightness blinking | Phase 1.4 (exposure), history blend stays 0 |
| black / dark edges, second outline, specks | Phase 3.3 (done in part 0.18.8-0.18.11) |
| fire on the wall / floating, fire trailing the blade | 0.22.72 plan A (done), Phase 3.2 "attached" |
| reflections glitching | per-eye SSR history (Phase 1.1 route B's bank, or a separate item) |
| warp cost 1.1 ms, GPU headroom | Phase 3.1 (prepass) |

## 3. Logging that must exist before the headset verdict (rubric §J)
`AFW/10s` shares incl. trans / attached / moving / A-at-infinity, GPU avg + max, reused vs expected, ticket next/same/missed; one-line AFW + DLSS
config at start (swapchain format, union, chain/route, pairs mode, phases, preset, auto-exposure, display Hz, render_size vs recommended, timer
resolution); `DLSSMV/s` far-match + gate state + idle reason; `DLSSEYE/s` per-eye luma; `DLSSJIT/s` per-eye row histogram; the static-invariance
identity (Phase 4); WARN lines for: renders/s < 0.9 x Hz, same eye twice, history interval violated, evRepeat / evOtherHalf nonzero.

## 4. For the owner - paste to the main thread
> Read `docs/AFW_MASTER_PLAN.md`: the one order for AFW. Phase 0 today (72 Hz, render_size to a <= 12.5 ms tick, the rate WARN, the capped-rate
> sim repro). Phase 1: DLSS per eye - object-pixel camera motion (route A / chain), `dlss_jitter_pairs 2`, resets + warm-ups + interval WARN, one
> exposure, 2-tick frame delta - gate: hands' |mv| ~0 while walking with the head still. Phase 2: summed object motion + median gate. Phase 3:
> the edge-mask prepass (warp < 0.5 ms) with a `moving` bit from mvfix, the resolve rules (attached -> A, free cover -> B, moving -> never B),
> rubric §3 items 1-8, round/one-sided/tie-free splat. Phase 4: the late warp with the two simulator proofs, then the headset. Plan B stays
> deferred. Each phase has a gate in the doc - do not skip gates.
