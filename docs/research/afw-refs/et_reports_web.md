I have everything reachable. Here is the report.

# AFW / DIBR code-review rubric — source digest

**Scope and access notes.** Local docs read in full: `DIBR_PORT_PLAN.md`, `dibr-performance-audit.md`, `hybrid-dibr-report.md`, `velocity-temporal-fill-report.md`, `uevrj-default-settings-perf-audit.md`, `nightly-body.md`, `README.md` (README/nightly-body contain **no** AFW/DIBR content; only the generic rendering-mode descriptions). Also read, because they are the project's own AFW post-mortems and sit in the attached outputs folder: `/mnt/attach/outputs/AFW_PERF_AND_WOBBLE_HANDOFF.md`, `AFW_REVIEW_0_22_56.md`, `AFW_U0257_DIAGNOSIS.md`, `AFW_TRANSPARENCY_PLAN.md`, `AFW_VIRTUAL_DESKTOP_SETTINGS.md`, plus `RENDERDOC_UEVR_GUIDE.md` §8 and GoTVRMod `BUGLOG.md` 0.22.54. PureDark's option names/defaults were taken from his `VR.hpp`/`PDAFWPlugin.h` as vendored in the local clone `/home/claude/clarkcheekykent/uevr-acr-afw`. The ET gist was fetched (summarised by the fetch tool; its real title is "UEVR AFR/AFW DLSS motion-vector Ghosting Fix implementation guide" — it is about the Ghosting-Fix/velocity patch, and contains no warm-up counts, blend weights or overscan values). Not reachable: `gist.githubusercontent.com` raw, GitHub API for PureDark repos, newreleases.io UEVR mirror (REFramework mirror worked), biohazardvr.com, X/Twitter posts, the ASW 2.0 announcement body (metadata only; the "Developer Guide to ASW 2.0" and "ATW Examined" blogs were fetched instead). Reddit yielded no direct AFW reports; Nexus Mods comments and the Meta dev forum did.

---

## A. Lessons / pitfalls / bugs (symptom → root cause → fix → how measured)

### A1. DIBR_PORT_PLAN.md (UEVRJ Synthetic Stereo / AFW pipeline)

| # | Symptom → Root cause → Fix → Measurement |
|---|---|
| 1 | Kernels could not compile → HLSL reserved word `line` used as a local in `OutputDistortionGridColor()` → renamed `gridLine` → FXC error at compile. |
| 2 | Multi-minute hitch on first enable → raymarch kernel takes 1–2 min (DXC cs_6_0) / 10+ min (FXC -O3) → async worker-thread compile, `synthesize()` no-ops until ready, DXBC disk cache keyed by FNV-1a source hash in `%LOCALAPPDATA%\UEVR\dibr_shader_cache` → wall-clock compile timing. |
| 3 | Render thread frozen for minutes on resolution change mid-compile → `reset()` joined the compile thread → generation-stamped builds that commit under a mutex only if still current; abandoned workers reaped later → code review of reset path. |
| 4 | Potential release of GPU-in-flight textures → output/staging recreation ran before the command-context fence wait → moved after the wait; `on_reset` resets the context (which waits) before freeing DIBR textures → review. |
| 5 | Raymarch kernel would refuse to enable under DXC → cbuffer guard expected FXC's 16-byte-padded size, DXIL reflection reports unpadded → key the guard on field count + `frame_index` offset + a size range → reflection dump (243 fields / 972 bytes). |
| 6 | Wasted GPU in true-AFR (Alternating) → alternating submit only consumes the rendered half, synthesized half discarded → skip synthesis with one-time log → review. |
| 7 | Parallax invisible but cost paid in 2D Screen Mode → flat virtual screen → skip synthesis → review. |
| 8 | Torn/ghosted thin features (menu logo text), smeared right edge in synthesized eye → yoro was a single-tap backward warp `uv - shift(depth_at_destination)` with no occlusion search → ported raymarch parallax search (`YoroSearchUv`/`YoroSearchDepth`) + disocclusion guard; later replaced by forward scatter (R2) → live param A/B (divergence scaling, kernel switch), headset stills. |
| 9 | Dark/smeared band at screen edge → disparity pushes samples off-screen → `edge_guard_strength` 0 → 0.5 (Depth3D ships 0.5), later overscan → in-game validation. |
| 10 | Disparity too strong/weak at other resolutions → divergence was absolute pixels → UI value is pixels at 1920-wide eye, scaled by eye width (Depth3D clamps per-resolution) → review. |
| 11 | Depth-map-shaped distortion + fixed mid-frame seam line → DSV tracker latched onto a **frozen loading-screen depth target**; creation-time ranking non-deterministic → per-frame bind liveness: hook `OMSetRenderTargets` **and** `ID3D12GraphicsCommandList4::BeginRenderPass` (UE5 binds via render passes), prefer candidates bound in last two presents → `UEVR_DIBR_DEBUG_VIEW=1` depth heatmap (loading logo literally visible in depth). |
| 12 | Depth map did not move with the camera (pose sweeps ±25° yaw gave pixel-identical depth) → in single-view rendering UE allocates SceneDepthZ at the lone view's extent (1280×720) and selection filtered by double-wide aspect (2560×720), rejecting the live buffer every frame → accept both shape families; among live candidates prefer the **latest-bound** each frame (main scene depth binds after captures/aux views; handles RDG ping-pong) ; log every depth-target switch → pose-swept heatmaps via simulator. |
| 13 | Synthesized eye uniformly blurry (global double exposure) → disocclusion guard `|sampleDepth-centerDepth|` fired on ordinary slanted-surface depth variation, blending up to 60% unwarped color → signed test (`centerDepth - sampleDepth`, only nearer samples trigger); search lerp only when candidates within ~1.5 texels else snap; 3-round SuperDepth3D-style post-search refinement → live A/B DisocclusionGuard 0.6→0 via MCP, full-res left-vs-right stills. |
| 14 | Per-frame shimmer in revealed (disocclusion) bands → scanline fill re-decides every frame over animated content → R3 temporal history: ping-ponged key/color buffers, reproject holes into previous filled eye via camera-delta matrix, adopt only if stored depth key agrees → `UEVR_DIBR_TEMPORAL=0` A/B. |
| 15 | Temporal fill was dead code (flicker unchanged ON vs OFF) → fill pass wrote color but never the **key**, so persistent hole bands always had key 0 and the `hk != 0` gate never passed → fill commits adopted key with MSB "filled" marker (masked out of scanline searches to avoid ordering races); EMA blend 0.85 history/0.15 fresh instead of verbatim adopt → pixel-exact eye-dump bursts: R/L mean-abs-diff ratio 1.12 vs 1.07 (noise) before; **0.94** and hot-pixel ratio **0.92** after (synthesized eye more stable than rendered eye). |
| 16 | Spec-level race on history keys → only the color buffer had a post-fill UAV barrier → added barrier for key buffer → review. |
| 17 | Gather machinery cost paid in scatter mode → one PSO for both → second PSO with `-D SCATTER_COMPOSE=1` (DXIL 667 KB → 337 KB), debug-only chains moved into debug branch, layout-2 path reuses scatter result → bytecode size, review. |
| 18 | Valid history wasted one texel away → rotation rounding → 3×3 history-ring probe; EMA weight shipped in cbuffer and scaled down by per-frame pose delta (~1 cm or ~1°/frame zeroes it) → review. |
| 19 | Very-near objects fell back to flat mono fill → scanline search hard-capped 24 px → 1 px steps for first 8, then 4 px steps out to 96 px → review. |
| 20 | Overscan cost 12% angular resolution → 1280 px of widened FOV → RT, engine view rect **and** OpenXR swapchains grow to `hmd_width × overscan` (multiple of 4, e.g. 1436 @1.12). Three load-bearing traps: (a) growth gate must use stable config, not `dibr.ready()` (otherwise grow→reset→shrink oscillation); (b) `adjust_view_rect` must grow too or engine renders 1280 into the wider target and depth discovery finds nothing; (c) swapchains must grow with the RT (`SWAPCHAIN_RECREATE_SCENE_EYE_EXTENT`) → eyes submitted at 1436×720, no realloc loops, flicker ratio R/L 1.02; ~400 ms one-time transition. |
| 21 | Heuristic-fill artifacts from inherited gather/divergence model → vrmod's screen-space divergence/convergence/linearize guesses → R1 true clip-to-clip matrices `P_dst·T_ipd·P_src⁻¹` from runtime per-eye projections + IPD in UE units; raw reversed-Z device depth homogeneously unprojected → `UEVR_DIBR_REPROJ=0` revert, `_SIGN` flip for A/B. (Also found: cbuffer ring slot hardcoded 1024 B overran when struct grew → `kCbSlotSize` from `sizeof`.) |
| 22 | Repeated-edge stamps, incoherent thin features (crab, fish, fronds) → backward gather → R2 forward scatter: `InterlockedMax` on reversed-Z bits (nearest wins) + 2-px splat, color resolve by key match, hole fill extends **background** side of nearest valid scanline neighbours (YORO doctrine), ScreenEdgeGuard blend at edge band → headset stills at stressed poses. |
| 23 | Synth-left mode warped the wrong eye → staging always took left half → stage the reference eye's own half with depth-UV anchor=2 → review. |
| 24 | Stale/unrendered eye could be submitted → single-view policy bails → every bail-out calls `fill_right_half_mono()` (bounce via staging; same-subresource copy illegal) with a 3-frame cooldown for in-flight backbuffers → review. |
| 25 | Image flattened to mono in AFR/extreme-compat/2D modes → eye-offset zeroing activated when DIBR could not run → gate `is_dibr_mono_view_active` on actual synthesis → review. |
| 26 | Depth layer submitted with stale half → unrendered half of SceneDepthZ stale in single view → suppress `XR_KHR_composition_layer_depth` submit while single-view active → review. |
| 27 | "Translucents write no depth" — logo believed translucent → pre-translucency probe showed logo letters are depth-writing geometry; real no-depth content = water composite + god rays near background depth → inherent limit; future: capture bracketing binds, build coverage mask from HDR diff → `UEVR_DIBR_BIND_CENSUS=1`, `UEVR_DIBR_PRETRANS_DUMP=1` (.ppm slots). RenderDoc crashed the title during hook install. |
| 28 | Cold/failed pipeline must never leave an eye unrendered → single-view only after pipeline **proven** (kernels Ready + ≥1 frame synthesized); until then additive overwrite (both eyes rendered) → review. |
| 29 | Perf budget → dispatch ≤1.5 ms at headset res for inverse/YORO; raymarch uses foveation (radius 0.35, min 12 steps) → `uevr_render_gpu_timings`. |
| 30 | Risk: depth/color from different points in frame → edge shimmer → acquire both at same site; validate with debug depth view. |

### A2. dibr-performance-audit.md (AFW = mode 6 `YoroScatter` + per-frame eye flip, pinned to full res)

| # | Pitfall → cause → fix → measurement |
|---|---|
| 1 | Present critical path: `run_dibr_synthesis` blocks on a fence (`m_dibr_commands.wait(INFINITE)`) before recording, must finish before per-eye OpenXR copies; overrun wedges submit and can black-screen/freeze MetaXR → structural (in-place backbuffer rewrite prevents overlap) → existing **≥5 ms stall guard**; all GPU wins land on this stall; double-buffer the target to remove serialization → GPU timings. |
| 2 | Redundant pass: `scatter_depth` and `scatter_color` byte-identical through line 332 (depth sample + full 4×4 reprojection + splat twice; extra dispatch, clear, UAV barrier) → fuse via packed atomic: 64-bit `InterlockedMax((depthKey<<32)|RGBA8)` (SM6.6 + `AtomicInt64OnTypedResourceSupported`, gate on cap) or 32-bit `depth(hi16)|RGB565(lo16)` fallback → pass count/timings. |
| 3 | Fill pass divergence: each hole pixel scans up to 96 taps L+R reading **both** key and color buffers → color `.a>0.5` test redundant with key check → key-only coverage; drop color clear (verify 2-frame ping-pong stale-data interaction) → bandwidth. |
| 4 | Scatter processes overscan border later cropped → inherent to forward scatter; cost ∝ overscan² → note only. |
| 5 | YORO computes the same depth gradient twice (8 prep taps) for `ConvergenceBoundaryScale` and `DepthArtifactGuardScale` → raymarch PREP_MODE 1 writes gradient to `.y`; YORO PREP_MODE 2 leaves 0 → write gradient in prep → taps. |
| 6 | Intermediate formats 2× wider than needed: `m_prep` RGBA16F with only `.xy` used; scatter color/history RGBA16F for LDR output RGBA8 → RG16F / RGBA8 gated on typed-UAV caps; HDR caveat → bandwidth. |
| 7 | ~12 `CreateSRV/UAV` driver calls per frame for persistent textures → create once in `ensure_*`; only color/depth SRVs rotate → CPU. |
| 8 | Barriers issued one at a time (clear×2, each dispatch, stash 2+2, 3 top-level; caller copies 4+4) → batch into arrays → driver overhead. |
| 9 | Two full-res copies per frame: stage-in (eye-half) + copy-back (full double-wide) + 8 barriers → compose directly into destination when `ALLOW_UNORDERED_ACCESS` set (runtime branch; SN2 destination is UE5's own RT, flags unknowable statically — add one-time log of flags); stage-in is unavoidable (warp reads shifted neighbours → read/write aliasing) → timings. |
| 10 | `uav_store_format_for` re-derived per frame → cache by `bb_desc.Format`. |
| 11 | Per-tap `floor(mode+0.5)` branches for sampler choice / `TransformDepthUv` inside 32-step + 4-bisect search → bake CPU-side constants. |
| 12 | Verified clean: resources cached by size+format; AFW parity self-calibration readback is one-time at engagement; `UEVR_DIBR_AFW_DUMP` env-gated; reprojection matrices per-frame not per-pixel; divergence resolution-scaled CPU-side; `DIBR_LEAN` PSO variants. |

### A3. hybrid-dibr-report.md

| # | Lesson |
|---|---|
| 1 | Gearmono's flat far field forced split plane ≥7.5–10 m and needed a literal 2-px lateral offset hack → DIBR reprojects far field with true matrices so split can plausibly be 2–4 m; disparity ≈ `960·IPD/depth` at 1920-wide/90° (~30 px @2 m, ~6 px @10 m); disocclusion width scales with disparity *gradient*, concentrated in first few metres (weapons, cockpits, hands = where users notice warping). |
| 2 | Hard problems named honestly: translucency over void in the near-clipped eye (no opaque backing → composite picks far synth → effect vanishes); per-eye auto-exposure mismatch (force fixed exposure via cvars); screen-space effects (SSR/Lumen) seeing only near content; HUD erased unless on quad layer; shadow cascade mismatch; instanced stereo must stay multi-pass; finite far plane clips pixels but does not necessarily cull draws unless `OverrideFarClippingPlaneDistance`. |
| 3 | Finite reversed-Z far clamp: `M[2][2] = -near/(split-near)`, `M[3][2] = near·split/(split-near)` (UE row-vector). |
| 4 | Measure first (Phase 0: GPU timings per title at candidate splits), ship a zero-engine-change composite mode for ground-truth A/B before any perf work. |

### A4. velocity-temporal-fill-report.md

| # | Lesson |
|---|---|
| 1 | Camera-delta-only temporal history → animated objects (plants, fish) move under camera-only reprojection while depth validates → doubled image; color-agreement gate rejects history → animated content carries full warp-vs-real half-rate shimmer under AFW → use per-pixel UE velocity to advect history; relax the color gate on the velocity path or the win is silently discarded. |
| 2 | **Stale velocity is "the known killer"**: PureDark's depth/MV backups were overwritten by the next frame's DLSS pass before the warp consumed them → snapshot in-stream (`CopyResource` inside the game's command list at the qualifying bind), never reference pooled textures at present time; under AFW a one-frame-stale velocity carries the *wrong eye's* baseline → IPD-scale misregistration. |
| 3 | Do not key frame identity on the game-thread frame tag (races recording by +1); reuse sequence-paired identity (resource-pointer-change delimiting, majority-vote anchor). |
| 4 | UE velocity facts to encode: `SceneVelocity`, RG16_UNORM or RGBA16_UNORM (Lumen/RT), extent = render res (pre-upscale), content `(ScreenPos−PrevScreenPos, DeviceZ−PrevDeviceZ)` jitter-removed; UE5 gamma pre-encode `sign(V)·sqrt(|V|)·(2/√2)`, decode `V = enc·invDiv − (32767/65535)·invDiv`, `invDiv = 1/(0.499·0.5)`, then `V·|V|·0.5`; z = `asfloat((z16<<16)|(w16&0xFFFE))`; `enc.x==0` ⇒ not written (fall back to camera matrix). UE4.26/4.27 is **linear** (no gamma) → calibrate flavour empirically, never trust version table. |
| 5 | AFW alignment gift: engine velocity natively maps current eye (frame N) → previous rendered eye (N-1) = exactly the stashed history; verify `PrevViewMatrices` really carry the other eye's camera under hooks (cf. "decrement frame count fixes right-eye motion vectors" workaround). |
| 6 | Sample velocity with **point** sampler (never bilinear across silhouettes); bind 1×1 zero dummy when absent. |
| 7 | cbuffer edits recompile all 15 kernels (yoro ~13 s slowest) → batch cbuffer changes, never relaunch mid-compile. |
| 8 | Static-scene invariance is the regression invariant: feature on, fully static → pixel-identical to baseline. |

### A5. uevrj-default-settings-perf-audit.md (CPU-side pitfalls)

| # | Pitfall → fix |
|---|---|
| 1 | Always-installed `SetPipelineState` detour did ~20 KB struct copy under a global mutex + live `GetEnvironmentVariableA` per call (500–3000 calls/frame from parallel RHI threads → est. 1–8 ms CPU/frame, serialized) → cache env flag `static const bool`; tail-call `original` when no tracking/forensics/SN2. |
| 2 | Always-installed `OMSetRenderTargets`/`BeginRenderPass` detours took the DIBR depth-tracker global mutex per bind → relaxed-atomic `g_liveness_armed` early-out before lock; single `bind_capture_armed()` superset check. |
| 3 | PSO creation hooks take RenderDoc service mutex twice per creation → only matters in shader-precompile storms. |
| 4 | Measured by reading source + call-count estimates; verified non-issues listed (present mutex same as stock; DIBR off by default; kernels compile on first enable, not startup). |

### A6. AFW_PERF_AND_WOBBLE_HANDOFF.md (GoTVR 0.22.54)

| # | Symptom → cause → fix → measurement |
|---|---|
| 1 | "AFW gained nothing" → game rendered ~116 one-eye ticks/s for a 72 Hz host (pacer ran once per two ticks), GPU work unchanged, sim cost doubled, ~45 renders/s discarded → pace **one engine tick per display frame**, eye = `ticket & 1` strict alternation → `PERF/5s`, `SYNC/s`, `AFW/10s`, host fps, GPU% same spot; no-build check `xr_game_fps_cap=36, xr_game_fps_adaptive=0, pose_lead_ms=35`. |
| 2 | Native eye = "whichever fence finished last" → eye repeats (L L R L R R), irregular per-eye cadence → pick by frame ticket; if ticketed image incomplete, warp both eyes from last complete image rather than show stale → count "same eye twice in a row" (must be 0). |
| 3 | **Medium-distance wobble (W1)** → latency alternating 1 vs 2 ticks (8.6 ms step) on ~38 ms uncorrected lead, with runtime timewarp **rotation-only** because the depth layer was disabled whenever the warp ran → re-enable depth layer for both eyes (native scaled up, warped eye's own `outD`) so runtime does positional timewarp → `SYNC/s` lead adapting, wobble test (building 10–20 m away while walking). Far objects immune (1/z→0), hands body-locked → medium band shows it. |
| 4 | Pose lead frozen at ~4 ms → `leadNote()` only in paired branch → call in AFW branch → `SYNC/s`. |
| 5 | Surfaces "breathing" (W3) → each eye alternates its own DLSS/fog history vs the other eye's warped image; fog alternated 2.5–4.5 levels/frame → own-eye history for static pixels (later inverted, see A7) → log. |
| 6 | Silhouette crawl ~0.5–1 px (W4) → nearest-texel depth at 1.5× res mismatch, depth is DLSS *input* (jittered) vs de-jittered colour, 4-px grid cells → per-pixel splat; sample depth with that frame's jitter removed. |
| 7 | Declared pose vs rendered camera (W5) → anything applied after pose sample becomes per-frame parallax error in AFW (invisible in paired mode) → check `camA` vs packet pose is constant. |
| 8 | Host starvation → unpaced game starves the shared-GPU compositor; `paceAdapt` lowers cap only after 2 bad seconds. |
| 9 | Warp cost accounting: splat+resolve <1.0 ms at 72 Hz on 2560² eye; no copies the warp doesn't need (`ClearBeforeWarping=false` idea); log warp GPU time with timestamp pair per 10 s. |

### A7. AFW_REVIEW_0_22_56.md

| # | Lesson |
|---|---|
| 1 | Own-eye history on 95% of screen (0.18.0) produced wobble: anything animating showed at the eye's half rate (t, t, t+2) beside the other eye's t+1 → **inverted**: other eye's newest image (A) is the picture; own last image (B) only for holes, validated against B's own depth via Bowles-style fixed-point iteration (`ownIter`, 4 steps, 0.75 px). Matches PureDark's default (AlternateEyeWarping as picture, previous frame for the rest). |
| 2 | Depth layer silently dropped → `depthUse` required INI `xr_depth_layer=1` (default 0) → AFW must imply depth layer, else rotation-only timewarp (W1) returns. |
| 3 | Double pacing: old pair cap pacer still ran under AFW and stacked with the ticket wait → missed frame every few seconds → one pacer. |
| 4 | `Sleep(1)` spin adds ~1.5 ms average start delay → event-based wait if it matters. |
| 5 | Tracking lost (`poseValid==0`) → no ticket → every tick stalls 20 ms → skip wait. |
| 6 | Constants overlap bug: native-depth pass wrote 288 B at +256 over the warp's constants → black warped eye → own 512-B block + `static_assert`. |
| 7 | Warp cost after fixed-point fill replaced 128-texel row search: **0.17 ms**; result cached per eye while sources/pose unchanged. |

### A8. AFW_U0257_DIAGNOSIS.md (headset run, 0.22.59)

| # | Symptom → cause → fix → measurement |
|---|---|
| 1 | Choppy, body jitter, "FOV feels weird" → headset at 90 Hz, game 55 renders/s → each eye native at ~27 Hz; 35/90 frames carry no new image; eyes 18 ms apart → game must make display rate; log per-tick game-thread and GPU ms under AFW; warn when ticks/s < 0.9 × display for 5 s → `display refresh rates offered`, `AFW/10s new native images`, `AFWPACE/s started at once` dominating = game is the slow side. |
| 2 | 55 fps at ~50% GPU and ~50% CPU → game *waiting* 7–8 ms/tick (CPU/GPU serialized; per-tick GPU→CPU syncs from per-eye bank copies / DLSS evaluate on game thread) → bisect with `afw_pace=0`, `vr_afw=0`, `fog_per_eye=0`, `history_mode=7`, `vr_aa=taa`; add `AFWTICK/s` phase timestamps. |
| 3 | Pixelation, shimmer, brightness flicker, jagged edges → **TAA/DLSS history reset every AFW tick** (`AA/s resets = 54–57`, 0 in alternate-eye log) → find writer of the reset byte / camera-cut flag; never reset upscaler history on an eye switch → `AA/s`, `TAA/s restored=0 saved=57`. |
| 4 | Black outlines/edges, orange smears beside hands → hole fill: row search capped 48 texels while a hand at 0.4 m vs ground 2.5 m needs ~110 render texels; `farther()` found hand side first (stretch); none within 48 → **black**; 1-texel splat cracks at finger edges resolved to far side → dark line inside finger → never black (fallback own image unwarped or far side however far); crack-vs-hole by width (≤2 texels take nearer, wider take farther) or 2×2 footprint / 3×3 nearest-depth dilation; search range from disparity not a constant → consecutive-frame video stills (3 of 4 warped frames show 60–80 px band). |
| 5 | Wrong history preset under AFW (same-frame preset saving 2560² copies per tick, restoring nothing) → dedicated AFW preset. |
| 6 | Not the cause (checked): warp cost 0.17–0.23 ms, 0 "not built", pose lead adapting, depth layer both eyes every frame. |

### A9. AFW_TRANSPARENCY_PLAN.md

| # | Lesson |
|---|---|
| 1 | Fire/smoke/fog painted on the wall behind or floating at infinity and swimming → transparents write no depth; warp reprojects them through background depth; depth layer repeats the error in runtime timewarp → do not reproject transparents through background depth; composite them after the warp from the eye's **own last render** re-aimed by rotation only; `cover` mask from colour before/after the transparent pass (pass 56), not hue classification; union of A's and B's cover; dilate 1 texel, bilinear mask → `afw_debug` tint (magenta = composite), `AFW/10s` trans share, brazier-vs-wall and torch-vs-sky close-one-eye test. |
| 2 | Colour-based masks fail (blue torchlight, grey smoke, orange cloth false positives) and still don't know depth. |
| 3 | Clean-image checklist: never black/never a hole (holes `src 3` share <1%; if it rises the pose lead is wrong, not the fill); conservative **near** depth at edges and nearest-neighbour colour fetch where 3×3 depth range exceeds `agree` (Meta SSR) → removes dark halo at hands/trunks; tie-free splat (pack `(depthBits<<32)|(srcX<<16|srcY)` 64-bit, or 24-bit depth + 8-bit source parity) → removes sparkle on flat walls; `round(u·sz−0.5)` not `floor` → halves crack rate; union render view so A covers B's outer edge; same DLSS jitter phase per eye pair (odd sequence length) → removes systematic edge shimmer; never reset upscaler history on eye switch; luminance blend gated by depth agreement and skipped under cover>0; per-eye fog/exposure/bloom history; pose lead error 0±1 frame; tick rate ≥ display rate; depth layer for both eyes with cover>0.5 marked background/infinity. |
| 4 | Plan B (correct): engine draws the transparent pass for the warped eye's camera in a masked second run; composite `deltaB` with tonemap-matched add; one transparent pass (0.2–1 ms) instead of a full eye. |

### A10. AFW_VIRTUAL_DESKTOP_SETTINGS.md

| # | Lesson |
|---|---|
| 1 | VD **SSW on/auto defeats AFW**: any dip under refresh halves app to 36 and synthesizes; doubles latency the pose lead must predict → SSW **Off**, not Auto (PureDark: disable ASW/SSW/Motion Smoothing unless 120+ Hz). |
| 2 | Stay at 72 Hz until the game renders exactly one eye per display frame; 90 Hz just gives an unpaced game a higher target to overshoot. |
| 3 | Streaming latency feeds the pose lead: Video buffering Off, Sliced encoding On, VDXR runtime, Boost game priority **Off** (boosted game starves the host compositor). |

### A11. RENDERDOC_UEVR_GUIDE.md §8 / GoTVR BUGLOG 0.22.54

| # | Lesson |
|---|---|
| 1 | RenderDoc cannot see across frames; "the bugs that cost us days were all frame-to-frame association problems — invisible in any single capture by construction" → in-process consecutive-frame dumper, bind census, pre-translucency probe, eye dumps, A/B pixel diff, live GPU timings. |
| 2 | DLSS jitter root cause (GoTVR): jitter pairing replaced jitter in the **unjittered** pass too, so every motion vector carried the jitter step → whole image shook with head still → leave the identity-rect pass unjittered. |
| 3 | First AFW (grid warp): 4-px grid, cells whose corner depths differ by > `afw_break` 1.06 dropped and filled from own last image; later replaced by per-pixel splat because of cell quantisation. |

### A12. External: PureDark release notes, Meta, Unity, forum reports

| # | Lesson |
|---|---|
| 1 | PureDark: AFW ≈500 MB extra VRAM; insufficient VRAM → single-digit fps (UEVR & RE9 notes). |
| 2 | PureDark: without Ghosting Fix (per-eye `FSceneViewState`) results are poor; velocity buffer missing in some titles (Halo CE fixed beta.6) → "No UE Velocity Buffer found" fallback. |
| 3 | PureDark: changing DLSS quality/resolution requires restart (beta.5/6); code skips 90 frames after resolution change and 90 after mode switch (`afw_resolution_change_skip_frames`, `afw_switching_skip_frames`), waits 90 frames since inject, and 30 frames after buffers become valid. |
| 4 | PureDark: first-person arms/weapons double vision needs per-game fix scripts (A Quiet Place, Atomic Heart, Ghostwire Tokyo, Ready or Not via weapon FOV, Oblivion); S.T.A.L.K.E.R. 2 hand/gun jitter fixed beta.5. |
| 5 | PureDark RE9: hair strands cause ghosted hair edges (alpha not in depth) → turn off Hair Strands; "delayed volumetrics between eyes" is inherent to alternating eyes (option to disable volumetric fog added beta.4); DLSS wobbling fix malfunctioned at beta.1 (extra jitter) → toggle off until fixed; smeared UI required toggling DLSS once (fixed beta.4); double menu → untick Allow Engine Overlay; double vision on button prompts Quest 3/Pimax (fixed beta.2); black in-game monitors (fixed beta.3). |
| 6 | ACR-AFW fork: cockpit (camera-locked near surfaces) needs moving-object history + camera-translation compensation with a depth cutoff (default 2 m); `r.OneFrameThreadLag=0` needed to prevent cross-eyed rendering; Fix Object Motion Vector OFF for Rally; shader corrections gated on exact bytecode match. |
| 7 | Meta AppSW: only opaque objects in MV pass; transparency gives ambiguous MV/depth, worst for fast near-field transparents (controllers); UI on a separate compositor layer; untouched pixels keep clear colour so runtime estimates motion via `appSpaceDeltaPose`; teleport/camera cut → disable extrapolation that frame; fast object rotation → unreliable MVs (exclude object motion, keep PTW); vertex animation needs prev-frame evaluation; simple clean backgrounds show distortion more; controller latency may rise; MSAA off in MV pass; MV at ~1/4 res (368×400 vs 1440×1584 eye) — full-res MVs ~10× cost; Phase Sync + PTW auto-enabled, Late Latching recommended. |
| 8 | Meta ASW 2.0/PTW: submit D32_FLOAT non-MSAA depth with matching resolution and projection desc (`FarClipAtInfinity` modifier), `HmdSpaceToWorldScaleInMeters`; mismatched OTW/PTW between ASW step and compositor → doubled correction artifacts; residual ASW still corrects rotating geometry, disocclusion and view-dependent shading. |
| 9 | Meta ATW Examined: orientation-only warp → positional judder on near objects (ground plane looking down); disocclusion at edges; translucency not handled; moving objects appear frozen/multiple; intermediate rates (65 Hz) worse than fixed fractions (45/90); specular/reflections/parallax mapping judder after warp. |
| 10 | Meta forum (2014–15, tomf): one-eye-per-frame with rotation-only timewarp = "worst of both worlds" — looks low-rate plus odd stereo disparity; halos/occlusion anomalies; skipping the stale copy gave black flicker. |
| 11 | Unity AppSW: objects without MVs stutter at half rate; fast/large/teleporting objects distort background behind them, worst on regular grids; controllers/hands most pronounced; composition layers never warped (animation in them choppy). |
| 12 | Nexus RE9VR users: doubled image on inspected items and pink background flicker on Quest 3/VD → fixed by moving to PureDark's AFW build; snap turn stops working with AFW on Quest 2 (unfixed); users report "ASW seems active even with it disabled". |
| 13 | yuk27 RE2 AFW port: grain around moving objects/hair/hands; don't switch rendering technique at runtime (crash); hold refresh rate, don't stack ASW/SSW. |

---

## B. Recommended default parameters and why

**UEVRJ DIBR/AFW (DIBR_PORT_PLAN, perf audit)**
- `reverse_depth = 1` (UE reversed-Z known, not detected).
- Divergence slider: 30 = 100% true IPD after R1 (interpreted as px at a 1920-wide eye, scaled by eye width; env override absolute).
- `edge_guard_strength` 0 → **0.5** (screen-edge disparity ramp; Depth3D ships 0.5).
- Overscan UI range 1.0–1.25, validated at **1.12** (eye width 1436 @ 1280 base); RT/view rect/swapchains grow with it; `UEVR_DIBR_OVERSCAN_RT=0` reverts.
- Temporal hole fill: EMA **0.85 history / 0.15 fresh** (damps scanline boil ~7×, converges in ~7 frames so animated content doesn't freeze); UI "Temporal Smoothing" 0–0.95; EMA weight scaled to 0 by ~1 cm or ~1°/frame pose delta; 3×3 history-ring probe; history validation = loose reversed-Z key tolerance (`0.15·estDepth` in yoro blend).
- Scanline fill reach: 1 px steps for first 8, then 4 px to **96 px** (was 24).
- Search snap threshold ~1.5 texels; 3-round post-search refinement.
- Raymarch foveation radius 0.35, min 12 steps; budget ≤1.5 ms synthesis.
- Single-view only after "proven" (Ready + ≥1 synthesized frame); 3-frame mono-fill cooldown; 5 ms stall guard on the DIBR fence.
- All vrmod guard/mask groups default **off** so baseline is the plain algorithm; debug view never persisted.
- Mono baseline mode = union of both eyes' frusta via symmetric projection overrides (gearmono).

**Hybrid proposal:** `DIBR_HybridSplit` ≈300 UU default (3 m; weapons/cockpits inside), feather band smoothstep; near cutoff guard in scatter kernels.

**Velocity plan:** `velocity_enabled` default 0 (`UEVR_DIBR_VELOCITY`), `velocity_has_depth` from resource format; relax colour gate on velocity path (e.g. `lumDiff·8 → ·2`); ET gist: correction strength **2.0** for alternating AFR (1.0 = no effect); `UEVR_DIBR_FORCE_VELOCITY` for validation only.

**PureDark UEVR AFW (from VR.hpp / PDAFWPlugin.h)**
- `RenderingMethod` = ALTERNATE_FRAMEWARP; `AFW_FramewarpMode` = **CombinedWarping** (others: AlternateEyeWarping, PreviousFrameWarping); `GhostingFix` = **true** ("always enable"); `AFW_FixObjectMotionVector` = true, `AFW_FixObjectMotionRange` = **3.0** m (header: "or it will break the far away trees; for first-person 0.5 preferred"), `ObjectMotionScale` = 2.0; `AFW_IgnoreMotionThreshold` = **2.5** (per-object MV ignore; range 0.1–100); `AFW_FixMovingObjectBrightnessFlickering` = false; `AFW_UltraResponsive` = false (just disables UObjectHook lerping); `AFW_ClearBeforeFramewarp` = false; `AFW_UseUINT64` = false (hidden); `AFW_ShadingRate` = 1×1 (coarser rates for older GPUs / to reach stable 72); sharpening off, `AFW_Sharpness` 0.6; MV type = Normal when Ghosting Fix on, else FromOtherEye; motion-vector textures R16G16_FLOAT at depth extent; eye buffers R8G8B8A8_UNORM; 90-frame warm-ups after inject/mode switch/resolution change and 30 frames after buffers become valid.
- Operational: DX12 only (`-dx12`), DLSS/DLAA on (OptiScaler for AMD), ~500 MB VRAM, target headset refresh (90, else lock 72 and reach 72), ASW/SSW/Motion Smoothing off unless 120+ Hz, restart after DLSS quality/res change, joeyhodge build needs Ghosting Fix + Bootstrap. RE9: Hair Strands off, Allow Engine Overlay unticked for double menu.
- ACR fork: compensation cutoff {0.5,1,2,5,10} m default **2 m**, strength 1.0; motion-compensation toggles ON for Rally, OFF elsewhere.

**GoTVR**: `afw_grid_px` 4 and `afw_break` 1.06 (grid era); per-pixel splat 1×1 with `InterlockedMax` on `asuint(depth)`; own-image fixed-point 4 steps / 0.75 px; row search 48 (too small — raise or derive from disparity); test-only `xr_game_fps_cap=36/45`, `pose_lead_ms=35`; `xr_depth_layer` must be implied by AFW.

**Meta**: AppSW MV/depth at recommended (~1/4) resolution, RGBA16F MVs, D24S8/D32 depth, no MSAA, half-rate 36/72; ASW 2.0 depth D32_FLOAT no MSAA, resolution matches colour, `FarClipAtInfinity` modifier.

---

## C. Acceptance tests / metrics

**Log**
- GPU time per pass (`uevr_render_gpu_timings`, `TsPass` brackets; GoTVR timestamp pair per 10 s — target <1 ms warp, achieved 0.17–0.23 ms).
- Depth-target selection: pointer+extent+format on every switch; bind census (`UEVR_DIBR_BIND_CENSUS=1`).
- Velocity selection: pointer/size/format, frame & eye, strength, skip reasons; gate telemetry (advected vs sentinel vs gate-rejected pixel counts).
- Pacing: renders published/s == host frames/s (±2); "same eye twice in a row" == 0; "not warped/not built" == 0; `AFWPACE/s` waited ≫ started-at-once, gave-up ≈0; `SYNC/s` pose lead adapting (~25–35 ms), lag ≈0, never frozen; warn if ticks/s < 0.9× display for 5 s.
- Pixel source shares per frame (other-eye ≈97%+, own ≈1–3%, fill <1%, trans share); holes share rising ⇒ pose lead wrong.
- `AA/s` TAA/DLSS resets must be 0 during play; DLSS evaluates per eye alternate.
- GPU % with AFW at 72 Hz ≤ ~60% of same-frame in the same spot; VRAM delta (~500 MB expected).
- One-time log of destination `Flags` (UAV-capable?) and swapchain extents.

**Screenshots / dumps**
- Pixel-exact eye dumps of both submitted eyes (`uevr_render_eye_dump_both`) at static pose, in bursts: R/L mean-abs-diff ratio and hot-pixel ratio (targets achieved: 0.94 / 0.92; flicker R/L ≈1.0).
- Consecutive-frame dumper (`UEVR_DIBR_AFW_DUMP=1`, motion-triggered, 4 adjacent frames) — alternation bugs are invisible in single captures.
- A/B pixel diff (`uevr_render_ab_pixel_diff`) for feature on/off; static-scene invariance must be pixel-identical.
- Depth heatmap (`UEVR_DIBR_DEBUG_VIEW=1`) during pose sweeps (±25° yaw, ±8 cm lateral): depth must move with the camera.
- Velocity ground truth: decoded velocity vs `reproj_target_to_prev` prediction on static geometry under head motion — sub-pixel median error required before enabling.
- Pre-translucency probe (`UEVR_DIBR_PRETRANS_DUMP=1`) and `cover` mask dump (fire/smoke white, world black).
- Debug tint views: PureDark Keypad 6 / "Enable Debug Framewarp" — only moving objects green; whole image green ⇒ broken. GoTVR `afw_debug` tint: green only at silhouettes, red elsewhere, blue ≈none, magenta = transparent composite.
- One-key native/warped same-tick screenshot pair.

**In-headset**
- Stand still, look at a building 10–20 m away, walk toward it: must be as steady as same-frame; brightness/sharpness breathing ⇒ history alternation (W3).
- Hands/weapon: no black outlines, no smeared bands beside hands, no dark lines in fingers; first-person weapon not doubled.
- Brazier 1 m in front of a wall 2 m behind, close one eye then the other: flame stays on the brazier; torch against sky (infinity-parallax worst case).
- Animated content (plants, fish, cloth, leaves): no half-rate shimmer, no displaced double image, no frozen stale strips.
- Fog/volumetrics and exposure: no per-tick popping between eyes.
- Thin far geometry (logo glyphs) shimmer = known limitation to note, not fail.
- Mode toggles live (Keypad 7 / Ctrl+Alt+W) for A/B at the same spot; VD performance overlay confirms actual refresh.
- Validation matrix (gist): static scene + head motion (no new shimmer); moving object + fixed camera (ghosting drops, no halo); moving object + head motion (static world stable, disocclusions no worse); with/without forced velocity to separate coverage from math.
- Regression: DIBR/AFW off must be byte-identical to stock path; cold/failed pipeline never leaves an eye unrendered; disable DLSS Frame Generation during validation.

---

## D. PureDark release-note timeline

**UEVR_AFW**
| Tag | Date | Artifact fixed / change |
|---|---|---|
| beta.1 | 9 Jul | Initial: one eye rendered per frame, other eye warped from previous frame + alternate eye using depth + DLSS motion vectors; "60–80%"; DX12 only; ~500 MB VRAM; Ghosting Fix mandatory. |
| beta.2 | 12 Jul | Outline artifacts around first-person hands and around trees against the sky fixed; experimental first-person weapon fix (double vision); non-parallel projection support (SBoys3 SteamVR drivers). beta.2.1: "Ultra Responsive" toggle (disables lerping). |
| beta.3 | 13 Jul | Ghosting Fix improved (Stellar Blade, Hellblade 2, GTA SA); background pixelation during High On Life 2 radio conversations fixed; "Fix Object Motion Vectors" fixed for Stellar Blade; "Fix First Person Gun" renamed "Fix Moving Object Brightness Flickering". beta.3.1: UE 5.5+ memory leak (joeyhodge). |
| beta.4 | 19 Jul | White specks in some games fixed; crashes on resolution change / 2D screen toggle fixed. |
| beta.5 | 25 Jul | S.T.A.L.K.E.R. 2 hand and gun jitter fixed; "close environment objects" issue fixed; OptiScaler (AMD) support; built-in CAS sharpener; restart required after DLSS quality/res change. |
| beta.6 | 13 Aug | Missing velocity buffer in Halo: Campaign Evolved fixed; shading-rate option for Combined Warping (perf); memory leak in newer UE titles fixed (upstream sync). Guidance: 72 Hz fallback, SSW/ASW only at 120+ Hz, verify via Debug Framewarp green tint. |

**RE9_AFW (REFramework)**
| Tag | Date | Fix |
|---|---|---|
| beta.1 | 29 Mar | Initial; Fix DLSS option malfunctioned (extra jitter) → turn off. |
| beta.2 | 30 Mar | Double vision on button prompts (Quest 3/Pimax); DLSS wobbling fix not working on Quest 3/Pimax. |
| beta.3 | 2 Apr | Black in-game monitors/blood analyzers; double vision during item inspection; FSR3 entry point. |
| beta.4 | 28 Apr | Smeared UI (previously needed a DLSS toggle); option to disable volumetric fog; Quad-Views DFR. |
| beta.5 | 19 Jun | Arm/gun artifacts while moving. |
| beta.6 | 9 Jul | RE9 crashes; first-person hand/gun artifacts "essentially absent even while moving". |
| (PRAGMATA beta.1, 19 May) | | Port; same guidance. |

---

## E. Sources

Local: `/home/claude/elliotttate/uevr/DIBR_PORT_PLAN.md`, `/home/claude/elliotttate/uevr/dibr-performance-audit.md`, `/home/claude/elliotttate/uevr/hybrid-dibr-report.md`, `/home/claude/elliotttate/uevr/velocity-temporal-fill-report.md`, `/home/claude/elliotttate/uevr/uevrj-default-settings-perf-audit.md`, `/home/claude/elliotttate/uevr/nightly-body.md`, `/home/claude/elliotttate/uevr/README.md`, `/home/claude/elliotttate/uevr/RENDERDOC_UEVR_GUIDE.md`; `/mnt/attach/outputs/AFW_PERF_AND_WOBBLE_HANDOFF.md`, `AFW_REVIEW_0_22_56.md`, `AFW_U0257_DIAGNOSIS.md`, `AFW_TRANSPARENCY_PLAN.md`, `AFW_VIRTUAL_DESKTOP_SETTINGS.md`; `/mnt/user-data/uploads/GoTVRMod/docs/BUGLOG.md`; `/home/claude/clarkcheekykent/uevr-acr-afw/src/mods/VR.hpp`, `src/mods/VR.cpp`, `src/mods/vr/D3D12Component.cpp`, `dependencies/pd-afwmod/include/PDAFWPlugin.h`, `README.md`.

Web:
- [ET gist — UEVR AFR/AFW DLSS motion-vector Ghosting Fix implementation guide](https://gist.github.com/elliotttate/d0985ed09167529d7c04ea0c6679ecf6)
- [PureDark/UEVR releases](https://github.com/PureDark/UEVR/releases) · [beta.2](https://github.com/PureDark/UEVR/releases/tag/UEVR_AFW_v1.0-beta.2) · [beta.5](https://github.com/PureDark/UEVR/releases/tag/UEVR_AFW_v1.0-beta.5) · [beta.6](https://github.com/PureDark/UEVR/releases/tag/UEVR_AFW_v1.0-beta.6)
- [PureDark/REFramework releases (RE9_AFW, PRAGMATA_AFW)](https://github.com/PureDark/REFramework/releases) · [RE9_AFW beta.2 mirror](https://newreleases.io/project/github/PureDark/REFramework/release/RE9_AFW_v1.0-beta.2)
- [ClarkCheekyKent/UEVR-ACR-AFW](https://github.com/ClarkCheekyKent/UEVR-ACR-AFW)
- [yuk27 RE2_AFW alpha.1 (perf table)](https://github.com/yuk27/REFramework/releases/tag/RE2_AFW_v1.0-alpha.1)
- [Meta — OS Application SpaceWarp](https://developers.meta.com/horizon/documentation/native/android/os-app-spacewarp) · [Meta — native AppSW guide (mobile-asw)](https://developers.meta.com/horizon/documentation/native/android/mobile-asw/)
- [Meta — Developer Guide to ASW 2.0](https://developers.meta.com/vr/blog/developer-guide-to-asw-20/) · [Meta — Introducing ASW 2.0 (metadata only)](https://www.meta.com/blog/introducing-asw-2-point-0-better-accuracy-lower-latency/) · [Meta — Asynchronous Timewarp Examined](https://developers.meta.com/vr/blog/asynchronous-timewarp-examined/)
- [Unity — Application SpaceWarp](https://docs.unity3d.com/6000.2/Documentation/Manual/xr-graphics-spacewarp.html)
- [Meta dev forum — one eye per frame (tomf)](https://communityforums.atmeta.com/discussions/dev-pcvr/update-one-eye-per-frame/156913)
- [Nexus RE9VR posts (user AFW reports)](https://www.nexusmods.com/residentevilrequiem/mods/1017?tab=posts)
- [LunchAndVR — How to use AFW in UEVR](https://www.youtube.com/watch?v=cGlawN7Hag8) (Flat2VR Discord channels `#ue-join`, `#ue-afw-general`)
- Blocked/unreachable this session: Flat2VR X posts, biohazardvr.com RE9/RE4 guides, PureDark repo README, newreleases.io UEVR mirror.