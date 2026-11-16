# GoTVR stereo master plan: AER, same-frame (native) and AFW — the state of the art folded in, the mod's gaps, and the work order for an unattended run

Written 2026-11-03 by the second Claude thread on main `d8290b0` (0.22.116e / host 0.18.28b), for the implementing thread to execute **without the
owner**, using his PC (the OpenXR simulator and the game) as needed. It supersedes and folds in: `NATIVE_STEREO_REVIEW.md` (the same-frame
pathway P0-P5), `DLSS_STEREO_PLAN.md` + `DLSS_AER_WARNINGS.md` (DLSS per eye), `AFW_MASTER_PLAN.md` (the AFW phases, mostly done), `AFW_VIDEOS_20261102_1318.md`
(the artifact reading), `AFW_SECOND_RUN_VERDICT.md` (the D1 temporal-source design; Plan B / the near pass are dead), `AFW_VIRTUAL_DESKTOP_SETTINGS.md`.
Sources for the state of the art are in §1 and in the two research digests written with this plan (`docs/research/stereo-refs/afw_aer_mods_2026.md`,
`native_stereo_perf_2026.md`). Tags: `[CODE]` read in the repo, `[LOG]` the owner's 2026-11-03 session (0.22.116 / 0.18.28b), `[REF]` a reference, `[INF]` inference.

**How to use this document (read first).** §0 is the rules for the unattended run. §2 is the work, as numbered items with a gate each; do them in the
order given, never start an item before the previous item's gate is recorded in the BUGLOG. Everything a gate needs already exists in the repo
(the per-pass timers `gpt::`, `hPassBody`, the particle census, `HLPROBE`, `DLSS*/s` lines, the AFW capture + `afwref.h` + `tools/afwscore`, the
simulator). **No new documentation, tooling or research frameworks are to be built unless an item below names one.** If an item cannot be done
with what exists, write the one missing thing it names and nothing more.

---

## 0. Rules for the unattended run (the owner is away; his PC may be used freely)

1. **Order is law.** Items are numbered A1.., S1.., W1.. with dependencies stated. Do them in order inside each track; tracks may interleave as
   stated in §2.0. A gate that fails twice is recorded with both readings and the item is parked - move to the next item that does not depend on it.
2. **Every item ends with a BUGLOG entry in the existing format** (what changed, the gate's numbers, what is left) and a commit. No other docs.
3. **The simulator is the test bench; the headset is not available.** Visual gates are therefore numeric: the existing per-second lines, GPU
   timestamps, difference images between the eyes (the capture tool writes raws; `tools/afwscore` scores them), the particle census, counts.
   Where a gate says "headset", record it as "pending the owner" and continue.
4. **Install policy:** install only builds whose quick suite passes (the full suite before any install that touches the render path), game closed,
   md5 read back, the owner's INI untouched except the keys an item names. Every item's switch defaults OFF until its gate passes, then ON.
5. **Nothing that re-runs engine producers inside one frame** (the appended V2 run, Plan B, the near pass in V2) - `AFW_SECOND_RUN_VERDICT.md` §A. The
   only engine-side second render containers are the existing frozen right tick (AER) and the Z0 second half (same-frame).
6. **Stop conditions:** a crash the VEH cannot attribute, twice; a gate that needs the owner; the quick suite failing on a build that changed the
   render path. Park, log, continue with the next independent item.
7. **Report:** when the run ends (or at any owner interruption) one BUGLOG summary entry listing every item's gate result in one line each.

---

## 1. State of the art, condensed to what GoTVR can use (2024-2026)

(The digests have the sources. Each line: the technique, where it is shipped, what it buys.)

### 1.1 Native / synchronized stereo (both eyes from one simulation state) (the digest `native_stereo_perf_2026.md` has the sources)
- **Share the view-independent producers, render only the view-dependent passes twice.** Every shipped rung-1 mod does it: FC2VR (one wide culling
  camera, sun shadow atlas rendered once - "busy towns to a solid 90 fps"), Cyberpunk VR port (cascades rendered once and lent, sky / wind / fog from
  one view - view-independent work ~12 % of the frame in a deferred renderer), Crysis VR (`vr_shadow_optimization`: no shadow maps on eye 2, particle
  update off on eye 2), RDRVR (shadows once for both eyes), Titanfall2VR (combined cascade fit, the second eye suppresses the cascade draws AND their
  clear), Valve, Croteam, UEVR native stereo (Unreal's two-view family: shadow setup once per family) `[REF]`. Nobody shares SSAO / SSR / light grids
  (view-dependent) and nobody replays command lists.
- **One culling frustum (the union, with a margin) and one visibility list for both eyes** - FC2VR, the DIBR single-view fork, NVIDIA's own figure
  (draw calls "roughly in half", the second eye "hardly any more CPU"). Removes the second eye's visibility / proxy work on the CPU and ends per-eye
  LOD / fade disagreement. Instanced stereo / D3D12 view instancing is not available to an injected mod (shader permutations).
- The CPU-bound regime GoTVR is in is the one every render-twice mod documents (REFramework issue #143: 80 % CPU at 50 % GPU; Crysis VR's README:
  "expect even the most powerful CPUs to struggle"); their escape hatches are the three above plus overlapping the render thread.
- **Per-eye temporal state is a rule, not a preset** (REFramework, CP2077, UEVR `FSceneViewState`): TAA / DLSS history, SSR, AO, fog history, previous
  view-projection per eye; everything else shared.
- **Zero-delta render elision** (D2R VR, REFramework): a second render with dt = 0 makes particle systems early-out - run the effect system's
  begin / end but not its update, or give the VFX update a real dt while the rest stays frozen.
- **Positional timewarp with the depth layer** on the compositor side, and a mod-side late reprojection when the game runs under the display rate.
- **Upscaler per eye with the DLSS 4 transformer model** (presets J / K / the newest; needs nvngx_dlss 310+) - the single largest visual win reported
  across VR mods in 2025-26 (MSFS, DCS, R.E.A.L. mods, UEVR users): far less ghosting / smear at the same internal resolution, ~1.5 x the DLSS
  evaluate cost. Quality vs Balanced in VR: Balanced with the transformer usually beats Quality with the CNN.
- **Fixed foveated rendering with VRS** (OpenXR Toolkit, UEVR, VRto3D) - 10-25 % GPU; GoTVR has it (preset 2).

### 1.2 Alternate-eye (AER) and AFW (the digest `afw_aer_mods_2026.md` has the sources and numbers)
- **Synchronized sequential** (UEVR's name; REFramework's chain re-run; EnshroudedVR's `pair_lock=1`): both eyes from one simulation state on
  consecutive engine frames - exactly GoTVR's AER (left tick + frozen right tick). Every one of them is CPU-bound and mitigates it the same three
  ways: prune simulation-ish work from the replayed chain (REFramework drops physics / movies / SpeedTree / cloth / `UpdateEffect` and keeps the
  effect begin / end), share shadow-map recording (Crysis VR skips shadow maps on eye 2; RDRVR draws shadows once for both eyes, ~0.9 ms CPU, and
  batches the render hand-off, ~2.5-3 ms CPU), overlap the render thread (REFramework "asynchronous rendering"). Per-eye temporal history with the
  SAME frame index for both eyes (UEVR `decrement_frame_count`, `VR_GhostingFix` = a separate scene-view state per eye; REFramework writes each eye's
  own previous view-projection). GoTVR already has all of the per-eye temporal pieces; it has none of the sharing.
- Luke Ross AER renders eyes at different times (temporal disparity) and now adds an optical-flow estimator and a stereo-MV DLSS fix; Ross himself:
  the DLSS fix "does not eliminate inherent AER motion artefacts". GoTVR's synchronized pair is the better cadence; keep it.
- **PureDark AFW** (UEVR AFW beta.6, Aug 2026; RE9): one eye per tick, both submitted every frame **with the warped eye's depth**; inputs taken from
  the DLSS evaluate (colour, depth, MVs, jitter) - DLSS / DLAA mandatory; `AFW_FramewarpMode CombinedWarping` (alternate-eye warp of the other eye's
  current frame + previous-frame warp of the same eye by its motion vectors); object motion rebuilt as a same-eye N -> N-2 vector with
  `ObjectMotionScale 2.0` (= GoTVR's "two-tick" MVs), `AFW_IgnoreMotionThreshold 2.5` px, `AFW_FixObjectMotionRange 3.0` m ("for first person 0.5"),
  `AFW_ShadingRate` (VRS on the warp pass, added "to hold a stable 72"), a 90-frame warm-up after inject / resolution change, UI as a separate quad
  layer never warped, hands ticked every view. Documented residuals: first-person arms / weapons (per-game scripts), volumetrics ("90 % of the time
  not noticeable"), hair strands off. Measured by a third party (RE2, 5060 laptop, 72 Hz): late frames 6.6 -> 1.3 per 10 s, 1 % lows 50 -> 67.
  "Combine AFW with SSW / ASW only on 120 Hz+; otherwise disable them".
- **DIBR single-view** (joeyhodge / elliotttate UEVR fork, Sep 2026): render ONE view with a **union frustum**, synthesise the right eye by a backward
  (gather) warp - a 2-iteration fixed-point solve on the left depth - with optional depth-edge stabilisation and a **spatial repair** (a low-confidence
  pixel searches up to 8 texels along the disparity for a stable background run and copies its farthest sample); UI composed AFTER synthesis. This is
  GoTVR's fixed-eye mode with a better hole rule; its union view is what GoTVR already renders.
- **SnowRunner-VR**: stale-eye warp (temporal; rotation / + game camera / full 6-DoF) as the default and DIBR as an option whose holes are filled by
  the stale warp - real content, not inpainting. **Mob-FGSR-VR** (2025): per-pixel depth-checked choice between "previous same-eye via MV" and "other
  eye via projection", 1.5 ms for a 4K other-eye synthesis on a 4070 Ti. **Oculus stereo shading reprojection** (2017): reproject the left eye's
  shading into the right where a 3-sample conservative depth test passes, re-shade the rest - opaque pass 4.6 -> 3.4 ms on a GTX 970.
- Runtime side: no PC runtime exposes AppSW; VD SSW and ASW must be OFF under a mod warp (they halve the engine rate and add lag) unless the
  headset runs 120 Hz+. Submit depth with every eye (PureDark does for the warped eye too) so the runtime's positional timewarp stays usable.
  **Virtual Desktop composites every layer with the TOP layer's pose** - UEVR pushes a dummy projection layer first for that reason (`OpenXR.cpp`);
  GoTVR's host must keep its projection layer first (check, item A5).

### 1.3 What this means for GoTVR, in one line each
- AER and same-frame are the same cost class (two render halves per pair) and share the same two levers: share the producers (sun cascades, culling, UI,
  HiZ) and keep temporal state per eye. AER is the robust container (a real engine frame per eye); same-frame is the elegant one but has the parity-slot
  class of bugs. **Make AER the production native-stereo mode and port the same-frame pathway's sharing to the frozen tick** (§2 track S).
- AFW's remaining quality problem is the missing temporal source (D1); its tooling (capture, CPU mirror, score) now exists. **Finish D1 against the
  score, then decide alternation vs fixed eye by the owner's eyes** (§2 track W).
- DLSS 4 transformer per eye is the cheapest visual win in all three modes (§2 track A, first item).

---

## 2. The work

### 2.0 Order across tracks
A1 -> A2 -> A5 -> A3 -> S1 -> S2 -> S3 -> S4 -> W1 -> W2 -> S5 -> W3 -> S6 -> A4 -> S7 -> W4. (A = all modes, S = AER / same-frame, W = AFW.)
The A items are short and unlock measurement; A3 / S1 are the measurements every S item needs; W1 is the AFW number everything in W is judged by.
Rough budget: A 2.5 days, S 8-10 days, W 5 days.

### Track A - all modes

**A1. DLSS 4 transformer model per eye (half a day).** `[LOG]` the game's `nvngx_dlss.dll` is 3.7.0.0 (2024, CNN); the mod already sets the render
preset hint per quality mode (`dlss_preset`, L2185-2201) and logs "presets J / K need 310 or newer". Put nvngx_dlss 310.x (the newest 310 the
NVIDIA app / DLSS Swapper distributes) into the game folder (back the original up as `nvngx_dlss.dll.370`), set `dlss_preset K` (fall back to J if K
is refused; log the read-back), `dlss_quality balanced` as the A/B against `quality`. Both eyes' features are created with the same keys
(`dlss_right_eye_create_keys 1`), so the preset applies to both. Gate: `dlss:` log lines show the DLL version and the preset read back; the simulator's
per-eye DLSS evaluate time (`DLSSIN/s`, the GPU timer) within 2 x the CNN's; the quick suite passes with `dlssjit` still crashing under Wine as
before (known). Visual: pending the owner - record it as the first thing for him to look at (hands, grass, the sword edge while moving).

**A2. Pace the game to the display (an hour).** `[LOG]` `xr_game_fps_cap 58` (= `g_pairCapMax`) at 72 Hz: the pacer waited 225 times x 3.5 ms per
5 s - the game had headroom and was held to 80 % of the display rate (the RATE WARNING). Set the default cap to the display rate (`xr_display_hz`)
and let the adaptive rule (0.22.31) lower it; keep `xr_game_fps_min 36`. Gate: in the simulator with `xr_game_fps_cap 72` the host's fps stays within
2 of the display rate for 60 s in the village, `PERF/5s` waits > 0 (the game still has slack) - or the adaptive cap settles and the log says where.

**A3. The per-pass table per eye, with the passes named by their targets (a day; S1's prerequisite).** `gpt::` (0.22.83) times every pass body per eye
on CPU and GPU; `fov::onBind` sees every render-target bind. Add to the 10 s table each pass's **bound colour / depth target size and format** once
(the sun-shadow atlas, the fog froxels, the HiZ chain, the UI passes 60-64 are recognisable by size alone) and the items per eye. Gate: the table
exists for the village and a forest in the simulator, AER mode, with the cascade passes identified (depth-only targets of the atlas size, several
per frame) and their CPU + GPU per eye written in the BUGLOG. (0.22.92 skipped passes 8 / 10 as "the cascades" and saw no change: either they are
not the cascades or the atlas persisted - this table settles it.)

**A5. Layer order under Virtual Desktop (an hour; do it with A2).** UEVR found VD composites every layer with the TOP layer's pose and pushes a dummy
projection layer first. GoTVR's host submits the projection layer plus up to 15 quads (HUD, wrist, gauge, fx, world UI). Check `layers[0]` is the
projection layer in every path (theatre, full-view UI, NOPANEL) and log the layer order once per change. Gate: the log shows the projection layer
first in every mode; if it was not, the owner's "UI wobbles / world judders with the head" class of reports has one more candidate closed.

**A4. Foveated rendering tuned by measurement (half a day, late).** VRS preset 2 covers 47 % full-rate per eye. Measure GPU per eye with presets
1 / 2 / 3 in the forest (the `gpt::` totals), and `foveated_skip_passes` against the table of A3 (passes that must not be shaded coarse: the
UI, the shadow mask 25, SSR 29 / 30, the transparents 56 - already listed). Gate: a table "preset : GPU ms per eye : full-rate share"; the default stays
2 unless 3 saves >= 1 ms per eye.

### Track S - AER (the production native stereo) and same-frame

**S1. The frozen right tick measured (half a day; needs A3).** In AER the right eye is a full `GameTick` with dt ~0. With A3's table: the right tick's
CPU per pass vs the left's, the prep (`kPrep`-class calls the engine runs in its frozen branch), the visibility / proxy-set cost (`Z0STEP`-style step
timer exists for Z0; the frozen tick needs the same split: tick head, prep, visibility, pass recording, frame end). Gate: a BUGLOG table "frozen tick:
head / prep / visibility / recording / end ms" and "pass : L / R ms" for the village; the three biggest right-tick costs named.

**S2. Particles in the right eye = zero-delta render elision (a day).** `[CODE]` the frozen tick runs the engine's own dt-0 branch; `[REF]` D2R VR /
REFramework: the VFX update early-outs on dt = 0 and the draw data is not refreshed. The census (passes 45-56 items L vs R, exists) measures it. Find
the VFX update's dt read in the frozen branch (the clock fields the engine zeroes: the four `z0::secondHalf` zeroes are the candidates `[CODE L15483]`)
and give **only the VFX update** a real dt (the left tick's) on the right tick, or - REFramework's way - let it run begin / end but skip update while
keeping its draw list from the left tick. Gate: the census's pass-56 items L and R within 5 % at a campfire in the simulator; the fire identical in a
L / R capture difference image (the capture tool).

**S3. Sun shadow cascades once per pair (two to three days; needs A3, S1).** The left tick renders the cascades fitted to the **union** of both eyes'
frusta (the AFW union-FOV code exists `[CODE g_afwUnion]`; the fit must reach the right eye's frustum plus a texel margin); the right tick's cascade
passes are masked - their clear AND their draws - through the pass table during the right tick's `RV_Post` (`r1::maskSecondRun` is the mechanism,
applied to the main view in the frozen tick instead of V2; restore after `oRVPost`). The atlas must survive from the left tick to the right one: check
in A3 whether its target is a committed resource or a transient / aliased one (CP2077 had to copy the cascade layers out before the next clear; the
`trans.h` copy pattern exists if so). Keep the per-eye shadow MASK (pass 25) per eye - it is view-dependent. Gate: (1) the shadow mask of the two
eyes identical in a static scene (difference image of pass 25's output, or of the final images in the shadowed area) - this is also the fix for
"shadows move in presets 8 / 9" and the first measurement of "shadows cut at the view's edges while aiming" (0.22.114, A3 tells whether the aim
FOV hold of 0.22.116 fixed it); (2) the right tick's CPU down by the cascade passes' recording cost from S1; (3) GPU per pair down by the right
cascades' cost. If the fit to the union costs more than 20 % of the left cascades' time, fit to the head pose with the margin instead (FC2VR).

**S4. Skip the view-independent and the wasted passes in the right tick (a day; needs A3).** UI passes 60-64 (the UI is on its own layer: the right
tick's UI is never shown), the HiZ readback / occlusion setup if A3 shows the presets never consume it, any pass A3 shows writing a target the right
eye never reads. Same mechanism as S3 (pass-table mask in the frozen tick). Gate: pass count per right tick down, CPU per pair down by their recording
cost, no visual change in the L / R capture difference outside the UI area.

**S5. One visibility list for both eyes (two days; needs S3).** The left tick culls with the union frustum (the margin from S3); the right tick reuses
its visibility output - skip the right tick's visibility jobs and proxy-set evaluation (S1 names their cost; the frozen branch's prep list is where
they are launched - the same call-site checks as `kPrep`). Gate: proxy-set / fade-instance counts identical L / R (the LOD_RESEARCH discrepancy gone);
right-tick CPU down by the visibility share; no popping at the eye margins in the simulator (a 3 deg margin may need the union's extra).

**S6. Positional late reprojection for pairs (two days, host).** `[CODE]` the AFW late warp reprojects a native eye through its own depth to the
display pose (`afwl`, the "self" path; 0.18.20 fixed its constant block). Under AER the host shows the newest complete pair and repeats it when the
game is late (A2 reduces that, it does not end it: 58-65 pairs/s at 72 Hz); repeats are the runtime's rotation-only timewarp - the judder the owner
feels on head translation and when walking. Run the self late warp on BOTH eyes of a pair when a pair is shown for a second frame or when the pose
delta since its render exceeds a threshold (`pair_late_warp 1`, `pair_late_min_mm 2`, `pair_late_min_deg 0.2`). No cross-eye synthesis, so none of
AFW's artifacts; disocclusion at a 14 ms pose delta is a texel. Gate: the identity check (exists) reads > 99 % on a still head in the simulator;
the warp's GPU time per eye < 0.5 ms; on a 45-pair/s simulator cap the pose error per shown frame (log the delta) under 1 mm / 0.1 deg.

**S7 (same-frame only, after S3-S5 are in AER).** Port S2-S5 to the Z0 second half (the pass-table mask already runs there through `hPassBody`'s
view check; the union fit and the visibility reuse are the same code) and fix the parity-slot flicker by twinning the `frame & 1` buffers the right
render writes (`NATIVE_STEREO_REVIEW.md` §2.2, the pass-25 bank pattern). Gate: same-frame pairs/s within 10 % of AER's with the same picture; the
light flicker gone at a camp at night. Same-frame stays the optional mode; AER is the default.

### Track W - AFW (finish it, then judge it)

**W1. The Phase 0 number (an hour).** The owner's six captures (2.0 GB) are on his PC; the transfer failed. Run `tools/afwscore` **on his PC** through
the bridge's shell (build it there with the same MinGW, or copy the built exe), against `afwref.h`'s mirror, for each capture: the ghost score in the
near region (< 1 m) and the silhouette band, today's rules. Gate: six numbers in the BUGLOG, the per-capture floor (same-frame's own L / R difference)
beside them. This is the baseline every W item is measured against. Install host 0.18.28c (64 MiB parts) only if a new capture is needed.

**W2. D1 - the temporal source with motion vectors (three days; `AFW_SECOND_RUN_VERDICT.md` §D1).**
- Game: publish eye B's **corrected** motion vectors with its depth (`dep::onVel` already holds the velocity resource `aa + 0xEA90`; copy it after
  `rigidmv` / `mvfix` have written it, where DLSS reads it - the normal path of `hVelDo`), a per-slot shared RG16F image with the depth's fence /
  generation (shared block v31). Fails closed.
- Host: a second splat source in the warp - B's previous native image displaced by `-v * ticks` with its depth; per pixel: temporal where A's warp
  has a hole, a fringe, the moving bit, or the pixel is nearer than `afw_near_m`; spatial elsewhere; nearest depth wins; luminance gate. First in
  `afwref.h` (the CPU mirror) so `afwscore` scores it against W1 before the HLSL exists; then the HLSL, checked against the mirror (the 3-LSB test).
  Take PureDark's shipped constants as the starting defaults, as INI keys: the object part of a motion vector doubled for the two-tick history
  (`ObjectMotionScale 2` - GoTVR's "two-tick" MVs already do this), object motion applied only within `afw_mv_object_range_m` (PureDark 3.0; **0.5 for
  first person** - start at 1.0 for GoT's hands), vectors under `afw_mv_ignore_px` (2.5) treated as static, a 90-frame warm-up after a size / mode change
  before the temporal source is trusted (the AFW warm-up counter exists), VRS on the warp pass (`afw_warp_shading_rate`, PureDark's `AFW_ShadingRate`)
  only if the warp's GPU time needs it.
- Gate: W1's score improves in both regions on every capture and none gets worse; the warp's GPU time within 0.3 ms of today's; 5 min in the simulator
  without a crash; `AFW/10s` "no MV" skips 0.
**W3. Fixed-eye with the temporal filler and the DIBR hole rules (a day).** Under `afw_fixed_eye 1` the right eye has no native previous image: use the
left eye's previous image, forward by its MVs, projected to the right eye (temporal + spatial), plus the two hole rules the DIBR single-view fork ships:
**depth-edge stabilisation** (a sample at a depth discontinuity is pulled back toward the left-eye sample instead of letting the foreground smear across
the hole) and **spatial repair** (a low-confidence pixel - a clamped source, residual > 1.5 px, or a depth mismatch - searches up to 8 texels along the
disparity direction for a stable 3-sample background run and copies its farthest sample). Both are CPU-mirror-first, scored on the captures. Gate: the
score on the captures with the fixed-eye path within 10 % of W2's alternating path; no crash.
**W4. The owner's verdict (pending him).** A 2-minute script: hands over grass still and swinging, the dagger held, a walking NPC, a firecracker; toggle
Ctrl+Alt+A at the halfway mark; send both logs. Until then AFW stays off by default (`vr_afw 0`); W2 / W3 ship behind `afw_temporal 1` default on
inside AFW, nothing else changed.

### Not to be done (so the run does not drift)
Plan B / the near pass in V2 (dead); more silhouette rules in the AFW splat; the anchor rebase; same-frame variant I; lower-rate second frames; any
new capture / documentation / research tool beyond the one line in A3.

---

## 3. What each item removes (for the owner, when he returns)
| Symptom (his words) | Item |
|---|---|
| "AFW smearing / ghosting around hands and bodies", the double held item | W2 (the temporal source), W3, then his verdict W4 |
| "fewer particles / fire in the right eye", smoke differing per eye | S2 |
| "shadows move", "shadows disappear at the edges while aiming" | S3 (+ 0.22.116's aim FOV hold, measured in A3) |
| "lagged when grappling", judder on head translation, walking | A2 (the pace), S6 (positional late warp for pairs) |
| the right eye's held model "trails then catches up" | 0.22.115 / 116e pending his look; S2's dt work and A1's model also bear on DLSS history |
| "everything a bit soft / smeary" (DLSS) | A1 (transformer per eye) |
| frame rate in forests | S3, S4, S5 (the right tick's producers shared), A4 |

## 4. Research digests (companions, written 2026-11-03)
- `docs/research/stereo-refs/afw_aer_mods_2026.md` - PureDark AFW (latest), UEVR DIBR / synchronized sequential, R.E.A.L., SnowRunner-VR, runtime spacewarp.
- `docs/research/stereo-refs/native_stereo_perf_2026.md` - sharing techniques and their measured savings in shipped native-stereo mods, upscalers and
  foveation in VR mods, OpenXR features.

## 5. For the owner - paste to the main thread (one message, then leave it alone)
> Read `docs/STEREO_MASTER_PLAN.md` and its two digests in `docs/research/stereo-refs/`. Execute it unattended in the order of §2.0 (A1 A2 A5 A3
> S1 S2 S3 S4 W1 W2 S5 W3 S6 A4 S7 W4) under the rules of §0: one BUGLOG entry and one commit per item, every switch off until its gate passes,
> gates are numeric and come from tools that already exist (gpt:: per-pass timers, hPassBody, the particle census, HLPROBE, the DLSS*/s lines, the
> AFW capture + afwref.h + tools/afwscore, the simulator), no new documentation / research / capture tools beyond the one line A3 names, nothing
> that re-runs engine producers inside one frame (Plan B / the near pass in V2 are dead), the simulator is the bench and headset gates are recorded
> as pending me. Use my PC freely: the simulator, the game, installs that pass the quick suite with the game closed and the md5 read back, my INI
> untouched except the keys an item names. A gate that fails twice is parked with both readings; stop only on an unattributable crash twice.
> When you finish or I return: one BUGLOG summary with every item's gate result in a line, and the TEST_LIST for my headset session.
