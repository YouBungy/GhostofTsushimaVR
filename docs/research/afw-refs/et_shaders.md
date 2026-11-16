I have everything needed. Here is the report.

---

# AFW / DIBR renderer review notes (elliotttate/uevr, branch `ue57performance`)

All paths are under `/home/claude/elliotttate/uevr/`. Shader sources: `src/mods/vr/d3d12/shaders/`. Host: `src/mods/vr/d3d12/DIBRSynthesis.{hpp,cpp}`, `src/mods/vr/D3D12Component.cpp` (`run_dibr_synthesis`, lines 5315-6937), `src/mods/VR.{hpp,cpp}`, `src/hooks/DIBRDepthTracker.{hpp,cpp}`.

**Key framing fact for the reviewer:** "AFW" = `VR::RenderingMethod::SYNTHETIC_AFW = 5` / DIBR mode `6` (`VR.hpp:56-61`, `VR.cpp:2363-2367`). It is `DIBRSynthesis::Mode::YoroScatter` with the reference eye flipping per engine frame (`D3D12Component.cpp:5556-5559`). The history machinery (`temporal_enabled == 2.0`) is **opt-in via `UEVR_DIBR_AFW_TEMPORAL`** and is off by default because it "costs enough GPU/driver time to miss the 120 Hz Meta simulator cadence, and its history reprojection can visibly alternate between two positions" (`D3D12Component.cpp:1576-1587`). Without it, AFW runs the plain scatter chain with `temporal_enabled = 0` (no history at all, since `afw_temporal_history` is false → `set_alternate_history(false)` at 6535 and the `!afw` branch at 6400 is also skipped).

---

## 1. Pipeline order per frame

### Host-side staging (`D3D12Component::run_dibr_synthesis`)
1. Stage the rendered eye's half of the double-wide backbuffer into `m_dibr_source` (eye_width × eye_height, backbuffer format) with `CopyTextureRegion` (5405-5428, 6161). In single-view the lone view always lands in the **left** half regardless of eye (6147-6154).
2. Depth is re-resolved per frame (5859-6098): engine `SceneDepthZ` via pool hook, or DSV-discovery `select_scene_depth` (5903-5908), or AFW sequence-paired depth (5910-6078; see §7).
3. `DIBRSynthesis::synthesize()` records all compute passes into `m_dibr_commands.cmd_list` (6578-6582).
4. Output is either submitted directly to OpenXR (`m_dibr_openxr_submit_source`, 6615-6625) or copied back over the backbuffer (6584-6605).

### Compute passes inside `DIBRSynthesis::synthesize` (DIBRSynthesis.cpp 1118-1680), `Mode::YoroScatter`
All kernels use `[numthreads(DIBR_TG, DIBR_TG, 1)]`, `DIBR_TG = 16` default (env `UEVR_DIBR_TG` = 8|16|32, `DIBRSynthesis.cpp:213-224`). Dispatch groups = `ceil(dim/tg)` (1508-1518).

| # | Pass | PSO / shader | Dispatch space | Writes | Notes |
|---|------|--------------|----------------|--------|-------|
| 0 | (prep) | `dibr_depth_prep.hlsl` | source | u5 prep RGBA16F | **Not run for YoroScatter** ("scatter chain consumes raw device depth, so no prepass", 1166-1170). Only gather modes. |
| 1 | Clear | `ClearUnorderedAccessViewUint/Float` | synth | key←0, color←0 | 1561-1572. Key 0 = "empty, farther than any reversed-Z depth". |
| 2 | ScatterDepth | `dibr_scatter_depth.hlsl` | **source** (`gx_src,gy_src`) | u1 key R32_UINT via `InterlockedMax` | 1574-1578 |
| 3 | ScatterColor | `dibr_scatter_color.hlsl` | source | u2 color RGBA16F (plain store where key matches) | 1580-1584 |
| — | transition | history color UAV→NON_PIXEL_SHADER_RESOURCE (SRV t3) | | | 1588 |
| 4 | Fill | `dibr_scatter_fill.hlsl` | **synth** (`gx_synth,gy_synth`) | u1/u2 (hole pixels + marker-bit keys) | 1609-1615 |
| 5 | Compose | `dibr_yoro.hlsl` with `SCATTER_COMPOSE=1` (lean variant when `params_allow_lean`) | **out** (`gx_out,gy_out`) | u0 packed SBS output | 1622-1627. One thread per output pixel writes both eyes. |
| — | transition | history color back to UAV | | | 1632 |
| 6 | Stash (AFW only) | `dibr_afw_stash.hlsl` | out | u3/u4 history color+key, u6/u7 bg layer | 1635-1654. Runs **after** fill and compose have consumed last frame's stash. |

### Resolutions / formats
- `source_width/height` = staged eye (may be overscan-wide); `out_width/height` = eye_width/eye_height (`D3D12Component.cpp:6528-6529`); `synth_*` = `out_*` × `UEVR_DIBR_SYNTH_SCALE` (0.25-1.0), but **AFW pins synth to full res** because the compose-side history blend reads history at out-space coords (1226-1252).
- Scatter key: `DXGI_FORMAT_R32_UINT`; scatter color: `R16G16B16A16_FLOAT` (ping-pong pair, `ensure_scatter` 533-583).
- AFW history key/color: `R32_UINT` / `R16G16B16A16_FLOAT` single pair (`ensure_afw_history` 585-630); background layer: same formats, ping-pong pair (`ensure_afw_bg` 632-685).
- Prep (gather modes): `R16G16B16A16_FLOAT` (704-706).
- Output: `R8G8B8A8_UNORM` default, caller picks a UAV-store-capable match for the backbuffer (`set_output_format`, `dibr_config::uav_store_format_for` at `D3D12Component.cpp:6122`).
- Velocity SRV: `R16G16B16A16_UNORM` (t4, 1417-1423).
- Depth SRV format mapping (1766-1777): R32_TYPELESS→R32_FLOAT, R24G8→R24_UNORM_X8_TYPELESS, R16→R16_UNORM, R32G8X24→R32_FLOAT_X8X24_TYPELESS.
- Constant buffer: `DIBRStereoParams` is 260×4 + 3×64 bytes, memcpy'd verbatim; `kCbSlotSize` 256-aligned; ring `kRing = 8` slots, no fences (`DIBRSynthesis.hpp:341, 515, 525`).

### Atomics
Only `InterlockedMax(g_scatterKey[uint2(x, ty)], key)` in the depth scatter (`dibr_scatter_depth.hlsl:445`). Color pass has no atomic; it does a racy `if (g_scatterKey == key) g_scatterColor = c` (`dibr_scatter_color.hlsl:460-462`) — ties between two sources with bit-identical keys both write (last-writer wins). Fill pass writes with no atomics; it avoids reading other threads' fill output by skipping keys with the MSB marker bit (`dibr_scatter_fill.hlsl:704-706`).

### How AFW (mode 6) differs from plain scatter (mode 5)
- Reference eye alternates: `get_dibr_reference_eye` returns `(frame / period) & 1` for mode 6, `UEVR_DIBR_AFW_PERIOD` default 1 (`VR.hpp:567-585`).
- Warp baseline pinned to true IPD: `strength = 1.0`, `baseline_sign = 1.0` (Divergence / `UEVR_DIBR_REPROJ_SIGN` ignored) (`D3D12Component.cpp:6229-6239`).
- Optional measured per-frame camera pair replaces the idealized pure-X baseline (`UEVR_DIBR_AFW_MEASURED_BASELINE=1`, 6280-6301).
- If reprojection inputs are missing, AFW returns `nullptr` (mirror mono) instead of falling back to the gather kernel, because "with the reference eye flipping per frame an inexact warp oscillates violently" (`DIBRSynthesis.cpp:1131-1144`).
- With `UEVR_DIBR_AFW_TEMPORAL`: `temporal_enabled = 2.0` (vs 1.0 for plain scatter), history = dedicated real-render stash instead of previous filled scatter pair (1313-1315), stash pass + background layer run, fill **replaces** instead of EMA-blends (`dibr_scatter_fill.hlsl:870-883`), compose runs `ApplyAfwHistoryBlend` over the whole eye, and the compose's `ScreenEdgeGuard` fade is disabled (`dibr_yoro.hlsl:2817-2823`).
- Hybrid near-stereo is explicitly disabled under AFW (`D3D12Component.cpp:6156-6160`, `VR.cpp:2440-2444`).

---

## 2. Splat details (`dibr_scatter_depth.hlsl` / `dibr_scatter_color.hlsl`)

- **Key packing:** no bitfield packing of coordinates. Key = `asuint(max(d, 1e-7f))` of the raw device depth (reversed-Z float) — full 32-bit float bits (`scatter_depth:420`, `scatter_color:437`). `max(..,1e-7)` keeps 0 reserved as "empty". The fill pass later overloads bit 31 (`0x80000000`) as "filled, not scattered" and the low 2 bits as provenance (`scatter_fill:894-900`); positive floats never set the MSB. Source coordinates are **not** stored; the color pass re-derives the target and writes color where its key matches.
- **Reverse-Z handling:** `InterlockedMax` on the raw float bits; comment "reversed-Z: larger bits = nearer wins" (`scatter_depth:445`). Clear is 0 (far). Positive IEEE floats order identically as uints, so max works. `reverse_depth` cbuffer flag is **not** consulted in the scatter chain (only in gather / hybrid linearization, e.g. `scatter_depth:318`). A standard-Z title would need `depth_value_flip`/other handling that this path does not apply — review point.
- **Target computation:** `ReprojectSourceUv(uv, d, eyeSign)` through `reproj_source_to_{left,right}` with `(ndc, rawDepth, 1)` homogeneous input, `w` clamped to ≥1e-6 (`scatter_depth:354-362`). `tx = tUv.x*synth_width - 0.5`, `ty = round(tUv.y*synth_height - 0.5)` (417-418). `x0 = floor(tx)` (421).
- **Footprint:** adaptive horizontal span, default **2 texels**, up to **6**: if the right neighbour source column agrees in depth (`|dR-d| <= max(0.10*max(d,dR), 1e-3)`), span = `clamp(ceil(|txR-tx|)+1, 2, 6)` in direction `sign(txR-tx)` (429-440). Vertical footprint is 1 row (rounded).
- **Rounding:** floor for x, round-to-nearest for y. No sub-pixel weighting.
- **Tie handling:** exact-equal keys → both writers' colours race (color pass, no atomic). The near-biased depth prefetch (`NearBiasedDepth`, 377-402) adopts the max of ≥4 of 8 neighbours nearer than `d + max(0.10*d, 1e-3)` — intended for dithered-opacity foliage; the color pass mirrors it bit-for-bit and redirects colour to the donor neighbour for ring pixels (`scatter_color:377-431`).
- **Infinity/sky:** reversed-Z sky at device 0 → clamped to 1e-7 so it is still a valid key; unscattered sky (nothing lands there) stays key 0 and is treated as "keyless hole" in fill/compose.
- **Hybrid skip:** `HybridSkipsSourceDepth` always returns false (342-350) — intentionally never punches holes up front.

---

## 3. Hole / disocclusion filling (`dibr_scatter_fill.hlsl` CSMain, 511-901)

Order per synth pixel:

1. **Interleave repair** (517-557): even for *covered* texels — if within ±2 px both flanks are real-covered keys nearer than self by `max(0.10*k, 1e-3)` and the flanks agree within 10%, adopt the nearer column's colour; key = that key with low 2 bits set to provenance 1 and marker bit `0x80000000`. Fixes "see-through striping" of magnified objects.
2. Return if `g_scatterColor.a > 0.5` (already covered) (559).
3. **Two-sided horizontal probe** up to **12 px** each side using `SolidCoverage` (352-374): a hit must be non-filled, covered, and backed by a same-depth (10% tol) covered texel one step further away (rejects stray samples).
   - Both sides same depth (≤10%) → distance-weighted interpolation, provenance 1, return (596-609) ("magnification gap").
   - Far side on the **wrong** side of the warp direction (`revealDir = SynthEyeSign()<0 ? +1 : -1`) → it's a thin occluder crossed horizontally; take the **near** side colour, provenance 1, return (618-630).
   - Otherwise it's a reveal: seed `bx/bkey` from the far side (635-640).
4. **Vertical probe** (642-679) if one horizontal side missing: up to **8 px** up/down, same-depth → vertical interpolation (for fronds/stalks).
5. **Directional background search** (681-717): only if `central` (`length(holeUv-0.5) <= 0.65`) and no seed yet. Direction is **one-sided toward the background** (`dir = +x` when synthesizing the RIGHT eye, `-x` for LEFT). `FindBackgroundNeighborhood` tries rows 0, −1, +1, −2, +2; `FindBackgroundOnRow` (453-487): fine 1-px steps for first `kFineSearch=8`, then `kCoarseStep=4`, up to `kMaxSearch=96` px; census of up to 4 solid hits (hop `i += 6` after each) and keep the **farthest** (smallest reversed-Z key) — "farthest surface layer".
6. Colour from `SampleBackgroundRunRows` (429-451): rows 0/±1/±2 weighted 4 / 1.5 / 0.75, each a `kRunTaps = 4` run stepping away from the hole with weights `1/(1+t)`, stopping at uncovered, fill-marked, or foreground-jump (`asfloat(k) > refDepth + max(0.05*refDepth, 0.01)`) (407-427).
7. **Fallback when nothing found:** source colour at the hole's own UV (overscan-cropped) — "flat mono fill" (725-731). **Never black.** (Hybrid compose, not AFW, can lerp toward black via `HybridScatterFallbackColor` 2460-2472 in yoro.)
8. **Temporal reuse** (`temporal_enabled > 0.5`, 742-891):
   - Reproject at `estDepth = fillKey` or `0.0` (far plane) if keyless. Keyless holes run a **2-iteration fixed-point**: reproject at `lookupD`, read `g_historyKey` there, if `|key - lookupD| > max(0.05*lookupD, 5e-4)` set `lookupD = key` and repeat once (756-774).
   - `allowKeylessHistory = near_field_strength < 0.5 || haveKey` (780).
   - Depth validation: AFW (`>1.5`) accepts anything farther than the occluder/background midpoint `acceptCeil = 0.5*(occluderDepth+estDepth)` (or unconditionally if no occluder found); plain scatter uses `|hk - estDepth| <= tol`, `tol = max(0.15*estDepth, 2e-4)` (782-800).
   - 3×3 ring probe if direct tap fails and key exists (801-825).
   - **Persistent background layer** fallback (AFW only, 826-865): same 2-iteration lookup into `g_bgKeyPrev`/`g_bgColorPrev` at the remembered depth; same acceptCeil gate; provenance 3.
   - Apply: AFW → `c.rgb = h.rgb` (replace); plain → `lerp(c, h, saturate(temporal_blend))` (870-883). Keyless bands adopt the history key (884-888).
9. Commit: colour with alpha 1; if `fillKey != 0`, key = `(fillKey & ~0x3) | prov | 0x80000000` (893-900). Keyless, history-less pixels are left with key 0 (compose treats as "no warp data at all").

---

## 4. `ApplyAfwHistoryBlend` (`dibr_yoro.hlsl:2483-2642`, SCATTER_COMPOSE only)

Called on the synthesized eye after fill (2826, 2863). Gate: `temporal_enabled >= 1.5`.

- Inputs: `skRaw = g_scatterKey[px]`; `wasFilled = skRaw & 0x80000000`; `estDepth = asfloat(skRaw & 0x7FFFFFFF)`.
- **Keyless (`sk == 0`) path** (2497-2532): 2-iteration fixed-point into `g_historyKey` via `reproj_target_to_prev` starting at depth 0; convergence `|key - lookupD| <= max(0.05*lookupD, 5e-4)`; if a key is found, **return the history colour outright** (bilinear SRV sample), else return `c`.
- **Keyed path:** reproject `(ndc, estDepth, 1)` → `histUv` (2533-2543). Optional MV advection (§5) shifts `histUv`.
- Bounds check: `fx,fy` in `[0, out-1]` else return `c` (2604-2608).
- **Depth confidence** (2620-2623): nearest-tap key `hk`; `tol = max(0.15*estDepth, wasFilled ? 2e-3 : 2e-4)`; `depthErr = |asfloat(hk) - estDepth|`; `depthConf = saturate((2*tol - depthErr) / (1.5*tol))` → full weight when `depthErr <= 0.5*tol`, zero at `2*tol`. Requires `hk != 0`.
- **Luminance gate** (2637-2638): `lumDiff = dot(|h - c|, (0.299,0.587,0.114))`; `gate = wasFilled ? 1.0 : saturate(1 - 8*lumDiff)` → history rejected for luma differences ≥ 0.125 on non-fill pixels; fill bands bypass.
- **Weight:** `c = lerp(c, h, saturate(temporal_blend) * gate * depthConf)` (2639). `temporal_blend` = UI slider `DIBR_TemporalBlend` default **0.85**, range 0-0.95 (`VR.hpp:1629`), **not** motion-scaled in AFW (`D3D12Component.cpp:6398`; the pose-delta fade at 6415-6428 is the non-AFW path only).
- **Purpose** (2474-2482): the warp and a native render of the same eye differ in resampling/disocclusion character; alternating them per frame flickers at half rate; blending validated real history into the whole eye collapses the difference ("CombinedWarping"). Bilinear fetch chosen because nearest snapping under the ~1/1.12 overscan mapping read as whole-screen micro-shake (2536-2542). Soft confidence rather than binary because hard thresholds made pixels toggle between history/warp under 6DOF motion (2615-2619).

---

## 5. Moving-object handling

- **Velocity source:** UE SceneVelocity snapshot, `R16G16B16A16_UNORM` (or `R16G16_UNORM`), identified at RTV bind by format + extent == a scene-depth extent + width≥1024, height≥256, non-square (`DIBRDepthTracker.cpp:835-883`); copied inside the game's command list at the first post-opaque SceneColor+read-only-DSV bind so it is *this* frame's velocity (`copy_velocity_snapshot` 890-983). Opt-in `UEVR_DIBR_VELOCITY=1` (823-832). Optionally `r.Velocity.ForceOutput=1` via `UEVR_DIBR_FORCE_VELOCITY=1` for full-screen motion (`VR.cpp:4775-4791`).
- **Decode** (`dibr_yoro.hlsl:2563-2575`): `invDiv = 1/(0.499*0.5)`; `linV = enc.xy*invDiv - (32767/65535)*invDiv`; `v = linV*|linV|*0.5` (SM5+ gamma). Prev device depth from zw: `hi = round(z*65535)<<16`, `lo = round(w*65535) & 0xFFFE`. Zero xy texel = unwritten/static sentinel. Double-wide velocity target: `vUv.x *= 0.5` when `vw >= srcWidth*2`.
- **Decode flavor calibration** (`DIBRSynthesis.cpp:749-967`): 2 strips × 16 texels read back; needs 128 samples with predicted camera displacement `pred_len` in [1.5e-3, 0.25]; median relative error chooses gamma vs linear; >0.75 both → inconclusive, default gamma. Note: the shader always uses the gamma decode; the verdict is logged only.
- **Camera-only motion reconstruction** (2586-2600): `camV = srcNdc - project(reproj_target_to_prev * reproj_source_to_target * (srcNdc, vdepth, 1))`; `objV = v - camV`; `histUv -= objV * (0.5, -0.5)`.
- **Gate:** velocity texel must belong to this surface: `|vdepth - estDepth| <= max(0.2*estDepth, 1e-3)` (2586) — added because at reveals the disparity-blind lookup hit the occluder's velocity and dragged background into fill bands.
- **Exclusions:** misadvected objects fail depth/luma gates (status quo). No explicit near-range ramp; thresholds are relative (10%/15%/20%) with absolute floors (1e-3, 2e-4, 2e-3, 5e-4). Rest detection on host: `dtrans < 0.2` UE units and `drot < 0.1°` (`D3D12Component.cpp:5806-5809`); dump trigger `dtrans > 0.4 || drot > 0.15°` (6380).

---

## 6. Transparent / particle / fog / UI / skybox

- **No translucency-aware path.** Depth is the opaque depth (captured at the SceneColor + read-only-DSV signature, "opaque depth is complete there", `DIBRDepthTracker.cpp:1006-1009`); colour is the final post-processed backbuffer. Translucents/particles are warped at the depth of whatever opaque surface is behind them. The repo has translucency *forensics* only (bind census `UEVR_DIBR_BIND_CENSUS`, pretrans probe `UEVR_DIBR_PRETRANS_DUMP`, `DIBRDepthTracker.hpp:47-70`).
- **Dithered foliage:** the near-biased 3×3 depth (§2) is the only material-specific heuristic.
- **Sky:** reversed-Z device 0 → key 1e-7 (stash and scatter) so sky validates as history (`dibr_afw_stash.hlsl:361-367`, fixed "laddered" bands). Unscattered sky areas are keyless and go through the keyless fixed-point history lookup.
- **Fog:** none in the DIBR path; the SN2 fog hooks (`src/hooks/Sn2UweFogMirrorHook.cpp`) are title-specific and unrelated to the warp.
- **UI:** the compose has `ui_alpha_mask_*` / `ui_auto_mask_*` depth masks but in SCATTER_COMPOSE these are only evaluated in debug views (`dibr_yoro.hlsl:2744-2755`); the scatter chain uses raw depth. UEVR's UI is a separate OpenXR quad layer (`D3D12Component.cpp:4300-4321`), so game UI drawn into the scene is warped like geometry.
- Output alpha = `centerColor.a` (2825, 2862).

---

## 7. Submission, poses, depth layer, warm-up, pacing

- **Poses:** both eyes are submitted as a normal 2-view projection layer using the runtime's per-eye `pipelined_stage_views[i].pose/fov` (`OpenXR.cpp:3243-3245`); the synthesized eye is treated as a real render at the target eye's pose. The engine renders a single view at the **union frustum** (`HORIZONTAL_SYMMETRIC`/`VERTICAL_SYMMETRIC`, `VR.hpp:1093-1119`) and per-eye `view_bounds` crop at submit (`OpenXR.cpp:3261-3270`). The union override supersedes the overscan slider (`VR.cpp:2492-2533`; overscan factor returns 1.0 whenever the symmetric override is active — so the `UEVR_DIBR_OVERSCAN`/1.12 default is effectively a no-op in single-view).
- **Depth layer:** suppressed for single-view ("only writes the reference view's half of SceneDepthZ", `D3D12Component.cpp:3644-3651`; fetch skipped entirely at 3604).
- **Eye identity:** authoritative submitted-frame naming via ECL hook (`get_afw_submitted_frame`, default on, `UEVR_DIBR_AFW_NAME=0` disables; 5677-5707) → `AfwViewRecord` ring of 16 (`VR.hpp:602-685`) keyed by ViewFamily frame; fallbacks: fused counter (5596-5654), `latest-1` (5737-5743), parity arithmetic. Backward key clamp (5714-5732). Per-run **parity anchor** from pixel SAD of two consecutive frames (±60 px, metric > 8 px → inverted) at ≥60 frames post-engagement when at rest, forced at 240 (6641-6789).
- **Depth phase:** sequence-paired depth (`UEVR_DIBR_AFW_DEPTH_SEQ`, default on): stride measured over ≥32 presents (ratio within 0.02 of integer), anchored after 24 consecutive agreeing at-rest votes, invalidated after 30 disagreements or lag drift > 4×stride (5910-6078). Per-frame depth snapshot path is opt-in and documented as currently harmful (`UEVR_DIBR_AFW_DEPTH_SNAP`, 5862-5891).
- **Warm-up:** `temporal_enabled` forced to 0 until `m_afw_history_valid` / `m_scatter_history_valid` (`DIBRSynthesis.cpp:1177-1181`); buffers recreate on any size change, resetting validity (544, 596, 644). Background layer read-half is null until first update. Single-view engages only after `m_dibr_synthesis_proven` + kernels ready (`VR.cpp:2675-2683`); before that the engine renders both eyes and DIBR overwrites. `m_dibr_single_view_cooldown = 3` frames of right-half mirror after single-view flips off (5347-5353). Kernel compile is async with disk cache (`DIBRSynthesis.hpp:376-383`).
- **Pacing:** one synthesis per game present; unpaced single-view OpenXR submit by default (`UEVR_SINGLE_VIEW_OPENXR_UNPACED`, `D3D12Component.cpp:1516-1528`), optional submit-rate cap `UEVR_SINGLE_VIEW_OPENXR_SUBMIT_HZ` (1642-1686). Synthesis skipped if OpenXR frame not renderable (5481-5492). **No handling of the game running slower than the headset** beyond runtime reprojection — if the game drops a frame, that eye simply keeps the compositor's last image; there is no repeated warp.
- Direct OpenXR submit (`UEVR_DIBR_DIRECT_OPENXR_SUBMIT`, default on) avoids the backbuffer copy (6607-6632).

---

## 8. Bugs recorded in comments and their fixes

| Symptom | Fix | Location |
|---|---|---|
| Whole-screen micro-shake alternating with real frames | Bilinear history fetch via SRV alias instead of nearest | `dibr_yoro.hlsl:2536-2542` |
| Half-rate shimmer while moving (pixels toggling history/warp) | Soft `depthConf` ramp instead of binary accept | 2614-2623 |
| Double image from misadvected animation | Luma-agreement gate `1 - 8*lumDiff` (bypassed in fill bands) | 2626-2638 |
| Half-rate shimmer on swaying plants/fish | MV advection with camera-motion subtraction | 2544-2553 |
| Woven band of displaced logo/water in reveals | Depth-gate the velocity texel (20%) | 2576-2586 |
| Leftmost/rightmost edge flicker (ghost outline at outward edge) | Keyless band fetches stash; edge guard disabled under AFW | 2497-2532, 2817-2823 |
| Eaten outer-edge geometry alternating | 2-iteration fixed-point lookup at found depth | `dibr_scatter_fill.hlsl:751-774` |
| Laddered/shredded reveal bands | Key sky at 1e-7 not 0; AFW acceptCeil instead of symmetric tol | `dibr_afw_stash.hlsl:361-367`, `scatter_fill:785-799` |
| 1-px ghost contour of last frame's silhouette drifting into water | Key 3×3 ring of strong depth edges at nearest depth in stash | `dibr_afw_stash.hlsl:369-393` |
| Object-coloured ghost band swapping sides with eye alternation | Directional (one-sided) background search | `scatter_fill:681-693` |
| "No filling" look at thin-object reveals | Farthest-of-3-surfaces census | 707-716 |
| Boiling two-sided gradient when head moves | Seed reveal from far side only | 631-640 |
| Teal specks blooming while turning head (background painted into fronds) | Wrong-side far test + vertical same-surface probe | 610-630, 642-679 |
| Water/logo stripes inside foreground objects, ladder bands | Interior same-surface gap repair before reveal machinery | 561-609 |
| See-through dashes / striping on magnified silhouettes | Adaptive 2-6 px span + interleave repair | `scatter_depth:422-428`, `scatter_fill:517-557` |
| Glowing fronds against water (dither holes) | ≥4-of-8 near-biased depth | `scatter_depth:370-401` |
| Ghost outline tracing every wisp | Conditional (not unconditional) max | 380-383 |
| Faint background-tinted outline hugging edges | Dilation ring borrows donor colour | `scatter_color:370-376` |
| Stale wrong-parallax blue strip in hybrid debug view 9 | `allowKeylessHistory` gate | `scatter_fill:775-780` |
| Occluder smeared across reveal | Background run averaging | 400-406 |
| Whole-image ±80 px oscillation (eye label inverted) | Key by render frame not latest record; parity anchor | `D3D12Component.cpp:5568-5578`, 6641-6764 |
| IPD-scale warp misregistration / "looking at objects" jitter (±5 px) | Sequence-paired depth | 5910-5922 |
| ±20 px alternation on near content (snapshot tag race) | Depth snapshot made opt-in | 5871-5877 |
| Fore/aft pumping when looking sideways | Measured per-frame camera pair baseline (opt-in) | 6267-6283 |
| Two-position oscillation at half refresh | Baseline pinned to true IPD; stale key clamp | 6229-6239, 5709-5732 |
| Mislabeled eye once per second (counter jitter) | Fused raw-counter + depth-seq advance | 5596-5654 |
| Depth phase slipping when water pass appears/vanishes | Stride-break watchdog | 6030-6051 |
| "3 edges" look (gather path) | First-sign-change search instead of global best error | `dibr_yoro.hlsl:2312-2317` |
| Whole eye blurred by far-side guard (gather) | Asymmetric 4× far threshold | 2373-2384 |

---

## 9. GPU cost notes

- No measured timings are recorded in the code. Instrumentation exists: per-pass timestamp queries (`prep, clear, scatter_depth, scatter_color, fill, compose, stash`), logged every 5 s as `[DIBR][gpu] per-pass avg ...` when `UEVR_ENABLE_D3D12_GPU_TIMESTAMPS` is set (`DIBRSynthesis.cpp:1044-1074`, 1276-1298, 1663-1668).
- Qualitative cost statements: AFW temporal history "costs enough GPU/driver time to miss the 120 Hz Meta simulator cadence" (`D3D12Component.cpp:1581-1583`); `UEVR_DIBR_SYNTH_SCALE` trades softness for ~1/scale² cheaper scatter passes but is disabled for AFW (`DIBRSynthesis.cpp:1226-1244`); lean PSO variants compile out optional output features (1146-1149, `params_allow_lean` 1076-1116); prepass avoided re-running the conditioning chain "up to ~100x per output pixel" in gather modes (`dibr_depth_prep.hlsl:5-8`).
- Dispatch sizes: source-space passes `ceil(src/16)²`, synth-space `ceil(synth/16)²`, out-space `ceil(out/16)²`; AFW adds one extra out-space pass (stash) with 9 depth taps + 2 bg-layer lookups per pixel, and the fill does up to 5 rows × 96 px directional walks plus 3×3 ring probes per hole pixel. Descriptor writes are hashed per ring slot to avoid churn (1317-1356).