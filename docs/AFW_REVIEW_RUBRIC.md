# AFW review rubric - what the next AFW build is graded against

Written 2026-10-30 by the second Claude thread. Built from a full read of: GoTVR origin/main `0ec67eb` (0.22.64 / host 0.18.6:
`xrafw.h`, `afwmath.h`, `mvfix.h`, `host.cpp` frame(), `gotvr_shared.h`, the AFW glue in `gotvr.cpp`, BUGLOG 0.22.54-0.22.61);
ET's open DIBR/AFW (elliotttate/UEVR `ue57performance`: 9 shaders, DIBRSynthesis.cpp, DIBRDepthTracker, five post-mortem reports);
PureDark's AFW glue (PureDark/UEVR `AFW`: PDAFWPlugin.h, VR.cpp, D3D12Component.cpp) and the DXIL of five of his warp shaders
(ClarkCheekyKent/UEVR-ACR-AFW, plus its cockpit fix and N-2 primitive history); PureDark's beta.1-6 / RE9 release notes; Meta ASW 2.0,
ATW Examined and AppSW docs; Unity AppSW; Schollmeyer 2017, Wissmann 2020, Bowles 2012, Meta SSR. The four source digests are in
`docs/research/afw-refs/` (`et_shaders.md`, `et_reports_web.md`, `puredark_acr.md`, `gotvr_audit.md`) - read those for file:line detail.

**How this will be used.** When the owner pushes the new build I diff it against `0ec67eb`, walk sections 2-4 in order, and report
`PASS / FAIL / NOT CHECKED` per item with the line that decides it. Section 3 lists defects already found on main; the review starts by
checking which of them the new build still has.

---

## 1. The landscape in one table (what "good" looks like)

| Topic | PureDark (closed warp, DXIL read) | ET (open DIBR mode 6) | Meta / papers | GoTVR 0.18.6 |
|---|---|---|---|---|
| Picture source | CombinedWarping: other eye's current + this eye's previous, one depth-keyed target | Other eye warped; AFW history blend to own last render (opt-in, off by default: cost + half-rate alternation) | Schollmeyer: warp current; SnowRunner: DIBR + stale-eye fill | Other eye newest (A) is the picture; own last (B) for holes; history blend 0.4 |
| Splat | `round_ne(uv*size-0.5)`, point, 64-bit `depth<<32 \| y<<16 \| x` (SM6.6) or 32-bit + racy winner re-test | floor x / round y, 2-6 texel adaptive span, 32-bit key, racy colour write on tie | Meta SSR: conservative near depth at edges | `floor(u*sz)`, 1x1, 32-bit `asuint(depth)`, cracks closed in resolve |
| Moving content | Mask (shader 42): `\|mv - camMotion\|` > 2.5/2160, relaxed to 10 under 0.5 m; moving pixels **excluded** from history splat; velocity path takes own-eye previous colour | Depth-gated velocity advection of history (`v - camV`), luma gate `1-8*dLum`, soft depth confidence | Meta: objects without MV stutter at half rate; exclude fast rotation | No motion vectors in the host; history blend gated by depth+luma only |
| Holes | Not published (release notes: outlines fixed beta.2) | One-sided search toward background, 1 px x8 then 4 px to 96; farthest-of-3 census; interior gap repair; vertical probe; keyless fixed-point into stash; persistent background layer; never black (mono fallback) | Schollmeyer: depth-aware low-pass pyramid, background only | 8-neighbour crack/speck rule, row search 128 both sides, `ownIter` 4 steps, `beyondNear` 4R, B unwarped or A at infinity |
| Upscaler | Per-eye FSceneViewState sticky pairing; object MV x2 within 3 m written INTO the DLSS MV input; jitter read but unused; 90-frame warm-ups | n/a (UE TAA per view) | Meta: MV at 1/4 res is enough | Per-eye DLSS features; mvfix x2 within 3 m, gated on far-pixel agreement; eye chain gated |
| Transparents / UI | UI skip + head-stabilised recomposite exists in the DLL but glue disables it; transparents at opaque depth | Translucency forensics only; UI on quad layer | AppSW: opaque only in MV pass; Unity: particles not warped, composition layer workaround | UI on quad layer; transparents at opaque depth (AFW_TRANSPARENCY_PLAN.md) |
| Runtime depth | Synthesized eye's depth submitted too (OpenXR) | Depth layer suppressed in single view | ASW 2.0: D32, same res as colour, projection desc, far at infinity | Both eyes: native scaled up (`dup`), warped `outD` |
| Pacing | One eye per engine frame, both eyes from the same pose; no pacing to the HMD | One synthesis per present, unpaced; no handling of game < HMD rate | ATW: intermediate rates worse than fixed fractions | `afw_pace` ticket wait (Sleep(1) poll), strict alternation, reuse when unchanged |
| FOV | Own asymmetric per eye | Union of both eyes, cropped at submit (replaced 1.12 overscan) | - | Union (`afw_render_union`) |
| Warm-up | 90 frames inject / mode / res change, 30 after pause | history valid flag, 3-frame cooldown, "proven" gate | - | `hasB` age > 4 -> no B; nothing else |

---

## 2. The rubric

Each item: **what to check** -> **reference** -> **pass rule**. Severity in brackets: [B] bug, [G] ghosting/double image, [W] wobble/shimmer,
[F] flicker, [P] performance, [R] robustness, [Q] quality.

### A. Pacing, identity, poses
- A1 [W][P] Exactly one native render per display frame; `AFW/10s new native images` ~= host frames; `same eye twice` == 0; `AFWPACE/s gave up` ~= 0. Ref: AFW_PERF_AND_WOBBLE_HANDOFF 1-2; PureDark `frame_count % 2`. Pass: within 2 %/10 s, zero repeats.
- A2 [W] Game tick rate >= 0.9 x display rate, else a one-line warning every 5 s. Ref: AFW_U0257 1. Pass: warning exists and fires in a slow run.
- A3 [W] Pose lead adapts every tick (`leadNote` on the newest native image), lead error 0 +- 1 frame in `AFWPACE/s`. Pass: never frozen.
- A4 [B] The warped eye is declared with **A's** fov / frame / ticket and the dst pose; B's are not reused for A's content (gotvr_audit 1.6). Pass: `shown[e]` fields come from A except the reuse fence.
- A5 [B] `pick[e].pose` keeps the image's REAL rendered pose; the synthetic `afwDst` lives in a separate `declared[e]` (gotvr_audit 1.10). Pass: B is never a frame with a synthetic pose.
- A6 [B] `S->afwOn` is written once per tick (gotvr_audit 1.1: a 0 is visible between two writes -> one unwarped pair frame = random judder). Pass: single write, or a counter proving `afwWant` never toggles without a flat-flag change.
- A7 [R] Pacer wait: event-based or `Sleep(1)` with a proven 1 ms timer resolution (log `NtQueryTimerResolution` once). Ref: AFW_REVIEW_0_22_56 §4. Pass: average `AFWPACE/s waited` < 2 ms.

### B. Splat (A's depth into the destination map)
- B1 [W] Texel position `round(u*sz - 0.5)` (PureDark `round_ne`), not `floor(u*sz)`. Pass: round.
- B2 [W] Tie-free key: 64-bit `depth<<32 | y<<16 | x` with `InterlockedMax` (SM6.6 typed 64-bit atomics, capability-gated) or 32-bit with the low byte carrying source parity; the resolve fetches **the winning source pixel**, not a re-derived one. Ref: PureDark shader 47; ET audit A2.2. Pass: no two sources with equal depth can both win.
- B3 [W] Sky / infinity handled as a valid covered value with lowest priority (today `1u`); never treated as "25 % nearer than anything" by neighbour rules (gotvr_audit 1.7). Pass: explicit `a == 1u` branch in every neighbour rule.
- B4 [Q] Depth is de-jittered or the jitter offset per slot is applied to the depth lookup (DLSS input depth is jittered, colour is not: +-0.5 render px silhouette crawl, W4). Pass: slot carries jitter, splat subtracts it; or documented as deferred with the measured crawl.
- B5 [Q] Render-size depth rectangle (`depthW/H`), `content[]` letterbox and output size mapped consistently in splat, resolve and `dup` (gotvr_audit 1.4). Pass: AFW refuses with a log line when `content[2] != 0`, or maps through the rect.
- B6 [P] One splat per new native image; no second splat of B (B is sampled backward). Pass: dispatch count in the timestamps.

### C. Resolve: cracks, holes, fills
- C1 [W] Crack vs hole vs speck decided with sky excluded and an isolation requirement (>= 7 of 8, or both axes), and gated by a disparity-sized depth step, not a 25 % relative step (gotvr_audit 1.7: concave silhouettes and thin far structures fatten every warped frame -> half-rate edge pulse). Pass: rules as stated, with a per-10 s count of speck replacements.
- C2 [W] Hole search is **one-sided toward the background** (ET: `dir = +x` for the right eye, `-x` for the left), seeded from the far side only, with a wrong-side test for thin occluders (ET scatter_fill 610-640). Pass: direction derived from the eye sign; no two-sided "farther of l/r" when the eyes' baseline is horizontal.
- C3 [W][P] Search range derived from the disparity of the nearest found surface (`f_px * IPD / z`), capped, not a constant 128 + 4R=512 (gotvr_audit 2.1). Pass: formula in code; GPU max per 10 s logged and < 1 ms in a hand-in-face test.
- C4 [Q] Interior gap repair for magnified surfaces (ET 517-557: a covered texel between two nearer agreeing flanks takes the nearer colour) and a vertical probe for stalks/fronds. Pass: present or measured unnecessary at this game's magnification (1 x 1 splat at 1.5x res makes it necessary).
- C5 [G] The own-image fallback (`src 3`) is **reprojected**, at least rotation-only, never B at the same uv (gotvr_audit 1.8: ~20 px/frame misregistration beside hands). Pass: `own()`-style mapping with B at infinity for depthless pixels.
- C6 [G] "A at infinity" fallback is counted separately from "stretched background" (it shows the occluder in its own disocclusion). Pass: its own CNT slot and tint.
- C7 [Q] Colour fetch at depth edges is nearest-neighbour / conservative-near (Meta SSR 3-tap min), bilinear elsewhere. Pass: 3x3 depth range test selects the filter.
- C8 [R] Never black, never a hole: `src 3` share < 1 % in play; if it rises the lead is wrong (A3), not the fill. Pass: AFW/10s share.
- C9 [Q] A persistent farthest-surface layer (ET bg layer) as the last-resort fill instead of "B at the same uv" - optional, note if present.

### D. Temporal / history / moving content
- D1 [G] **History blend is gated by object motion**, or default 0 (gotvr_audit 1.9: 40 % of a one-tick-old copy on anything within 6 % depth and similar luminance = the double image on hands, body, enemies, grass; it alternates, so it also wobbles). Ref: ET shifts the fetch by `v - camV`; PureDark excludes moving pixels (mask 10) from history entirely. Pass: a velocity image reaches the host and pixels with `|mv - camMv| > 0.5 px` skip the blend; or `afw_history_blend` defaults to 0 with the brightness problem handled by D4/D5.
- D2 [G] Moving mask semantics follow PureDark 42: object motion = MV minus camera-only reprojection (not raw MV), threshold ramped near the camera (2.5/2160 of frame -> 10 under 0.5 m). Pass: formula.
- D3 [F] Depth-agreement gate at 2x agree AND luminance gate kept; both skipped where transparents cover (AFW_TRANSPARENCY_PLAN §3). Pass.
- D4 [F] Per-eye fog / exposure / bloom history (anything the engine accumulates with one history flips between eye views every tick). Pass: per-eye fog on in AFW; exposure checked (locked or per-eye).
- D5 [F] Brightness alternation measured: a static-scene eye dump pair, per-eye mean luminance over 20 frames, alternation < 1 %. Pass: number in the log or the BUGLOG.
- D6 [W] Nothing animating is shown at the eye's half rate as the *picture* (0.18.0 regression: own-eye history on 95 % of the screen). Pass: A remains the picture.

### E. Upscaler (DLSS) interplay
- E1 [G] Object-motion correction actually runs in the owner's configuration: `DLSSMV/s ON`, passes ~= ticks; not silently idle because `dlss_eye_chain=0` (gotvr_audit 3.2). Pass: log line "motion fix idle: <reason>" exists; owner's INI checked.
- E2 [G] Correction range >= 10 m or depth-adaptive (PureDark's 3 m is a UE hand heuristic and "breaks far trees" only because of x2 on WPO foliage noise); enemies at 3-10 m otherwise keep half-length vectors. Pass: range setting and a reason.
- E3 [G] Gate does not flap: robust statistic (median residual of low-|mv| far pixels), hysteresis, never suspends mid-play without a log; transitions per minute counted (gotvr_audit 3.4). Pass.
- E4 [F] DLSS history never reset on an eye switch (`DLSSEYE/s resets = 0`), warm-up skips after resolution / mode change (PureDark 90 / 30 frames). Pass: resets 0; a skip window exists.
- E5 [W] Jitter: each eye walks the full sequence (`pair++` on eye 0) - confirmed OK; both eyes of a display pair at the same phase is optional. Note.
- E6 [G] Corrected MVs are what DLSS consumes (PureDark writes into the DLSS MV input). GoTVR swaps the parameter per evaluate - OK; check the swap covers RR as well as SR if ray reconstruction is ever on.

### F. Transparents, UI, fog, sky (see AFW_TRANSPARENCY_PLAN.md)
- F1 [Q] No colour-based particle classification. Pass: none in code.
- F2 [Q] `cover` mask from pass 56 before/after (or Plan B's engine-drawn layer) published beside the depth; composite from the eye's own last render re-aimed by rotation; union of A's and B's cover; 1-texel dilation; bilinear mask edge. Pass per plan §2-3; `afw_debug` magenta only on effects.
- F3 [Q] Depth layer under cover > 0.5 = background depth (or infinity vs sky), never an invented particle depth. Pass.
- F4 [R] UI stays on the quad layer; nothing of the HUD in the warped image (Unity: composition layers never warped, by design). Pass: a HUD-visible screenshot pair.

### G. Depth layer and the runtime
- G1 [W] Depth submitted for **both** eyes every AFW frame (native: `dup` of render-size depth; warped: `outD`), reversed-Z with far at infinity, near from the SAME `nearM` the warp used (gotvr_audit 1.2: `depthNear[tex]` read twice, can differ). Pass: one read; `depthW/H/Near/Frame` inside the slot seqlock.
- G2 [W] Runtime does positional timewarp: `hostDepthOk` 1, no "not built" in AFW/10s. Pass.
- G3 [B] Declared fov == rendered fov for each submitted image (union on; margins logged). Pass.

### H. Performance
- H1 [P] Warp GPU avg AND max per 10 s (timestamps exist; add max). Target: avg < 0.5 ms, max < 1.5 ms at 2560^2 output on the owner's GPU. Pass: both logged.
- H2 [P] Whole host AFW path timed, not only the warp: `dup`, outT/outD/outN copies, native colour copy (~105 MB/frame at 90 Hz). Pass: a second timestamp pair, or the resolve renders straight into the swapchain image when the key changes.
- H3 [P] Reuse works: `nReused` ~= host frames - new native images when the game is slower than the HMD; `afwDst` float noise does not defeat `lastKey` (quantise or key on source pose + rounded IPD offset). Pass: numbers from a headset log.
- H4 [P] No duplicate depth copies per tick (`dep::scratch` and `mvfix::zT` copy the same plane). Pass: one copy.
- H5 [P] Game-side cost per tick under AFW vs same-frame: `AFWTIME/s` game tick, `TICKWAIT/s` blocked time; GPU % at the same spot; VRAM delta (PureDark: ~500 MB; expect less here). Pass: table in the BUGLOG.
- H6 [P] Host priority vs game: host queue HIGH is fine; verify the warp does not starve the game (game tick time unchanged with AFW on/off, as 0.22.60 measured 15.5 ms both ways). Pass.
- H7 [P] No per-frame allocations, descriptor churn or barriers issued one at a time in hot paths (ET audit A2.7-8). Pass: review.

### I. Robustness
- I1 [B] Generation change: `afw::gpuIdle()` (or all ring fences) before `dropShared()` releases shared textures the in-flight list still reads (gotvr_audit §4). Pass.
- I2 [B] A's depth transitioned to a state valid for both the compute splat and the PS resolve (`NPSR | PSR`), or a dummy SRV when `!hasB` (gotvr_audit 1.5). Pass.
- I3 [B] sRGB handling: `lin()` applied only when the RTV is `_SRGB`; format logged next to "warp ready" (gotvr_audit 1.3: a non-sRGB swapchain makes the warped eye darker -> 45 Hz brightness flicker). Pass.
- I4 [R] Flat / menu / cutscene transitions: no mixed-eye frames; theatre decision uses both eyes; `hasB` age logic does not depend on pair-style tags silently. Pass: a transition test in the simulator.
- I5 [R] Tracking lost, pose invalid, host missing frames, VD 72 vs runtime 90 (`xr_display_hz` consistent; VD SSW Off). Pass: handled + documented.
- I6 [R] Resolution change / dynamic resolution: `depthW/H` per image, `dup` scales, mvfix skips; a warm-up window after the change. Pass.
- I7 [R] Fence-less texture reuse (game overwrites `tex[ti]` every 3rd publish with no host fence) is acknowledged; a host stall > 60 ms would tear - acceptable, note only.

### J. Instrumentation and tests (what must exist before a headset verdict)
- J1 `AFW/10s`: src shares incl. trans / A-at-infinity / specks / blend pixels + mean weight; GPU avg + max; reused vs expected; ticket next/same/missed.
- J2 One-line AFW config log at start: swapchain format (sRGB?), `content[]`, union, `dlss_eye_chain`, `afw_history_blend`, mvfix state, display Hz, timer resolution.
- J3 `afw_debug` tints: red A, green B-hole, blue stretched, yellow B-unwarped, magenta trans composite, cyan A-at-infinity, white history-blend weight view.
- J4 Consecutive-frame dump (4 frames, same tick native + warped) - alternation bugs are invisible in single captures (ET RenderDoc guide §8).
- J5 Static-scene invariance: feature on, head still -> warped eye pixel-identical to its previous output (ET velocity report A4.8).
- J6 Eye-dump pair statistics: R/L mean-abs-diff and hot-pixel ratios (ET achieved 0.94 / 0.92 synthesized vs rendered).
- J7 Self-tests with mutations for every pure part (`afwmath`, `mvfix`, `afwpace`) - the mod's own standard.

---

## 3. Defects already found on main `0ec67eb` (checked first in the next review)

| # | Sev | Where | Finding | Fix |
|---|---|---|---|---|
| 1 | B/W | gotvr.cpp ~2448 & ~2457 | `S->afwOn` written 0 then 1 each tick; host may read the 0 -> one unwarped pair frame | single write |
| 2 | R | gotvr.cpp ~13100 vs host.cpp ~547/637/661 | `depthW/H/Near/Frame[ti]` outside the slot seqlock, `depthNear` read twice | move into `GvSlot`; read once |
| 3 | F | xrafw.h ~141, host.cpp ~107-118 | `lin()` unconditional; swapchain may be non-sRGB / 10-bit -> warped eye gamma differs from native | flag from format |
| 4 | B | xrafw.h ~84/53, host.cpp ~693 | `content[]` letterbox ignored by the warp | map or refuse + log |
| 5 | Q | xrafw.h ~249/266 | A's depth in NPSR state read by the PS when `!hasB` | state `NPSR\|PSR` |
| 6 | Q | host.cpp ~651 | warped eye declared with B's fov/frame/ticket | use A's |
| 7 | W | xrafw.h ~95-97 | speck/crack rule fattens concave silhouettes and treats sky (`1u`) as infinitely far neighbour | isolation + sky exclusion + disparity gate |
| 8 | G | xrafw.h ~117-118 | `src 3` = B unwarped at the same uv | rotation-only reprojection |
| 9 | G | xrafw.h ~138-139 | history blend 0.4 ungated by motion -> double image at half rate | motion gate or default 0 |
| 10 | R | host.cpp ~539/651 | `pick[e].pose` carries `afwDst` into the next frame as B's pose | separate declared pose |
| 11 | G | gotvr.cpp ~1982/1805 | mvfix gated on `dlss_eye_chain` (INI default 0) with no log when idle | run under AFW regardless; log |
| 12 | G | mvfix.h ~38 | 3 m range | >= 10 m / adaptive |
| 13 | G | mvfix.h ~49-58 | gate flaps near 30/50 % thresholds | median, hysteresis, never-suspend |
| 14 | P | xrafw.h ~107-123 | row search 2R=256 + beyondNear 4R=512 loads per hole pixel; no max logged | disparity-derived range; log max |
| 15 | P | host.cpp ~547-549, xrafw.h ~241 | `lastKey` reuse may never hit because `afwDst` is recomputed with float noise | quantise |
| 16 | R | host.cpp ~163-169 | `dropShared()` frees textures without a GPU idle | idle first |
| 17 | P | gotvr.cpp ~1801, mvfix.h ~166 | two depth copies of the same plane per tick | one |
| 18 | Q | gotvr_shared.h ~185 | `afwDebug` comment describes old semantics | fix |

Plus the open design items: transparents (F), jitter in depth (B4), per-eye exposure (D4).

## 4. Headset acceptance protocol (owner runs; logs + 4 video clips)

1. Spot A (building 10-20 m, open ground): stand still 10 s, walk toward it 10 s, head sweep +-30 deg. Watch: breathing / wobble of the
   building, brightness alternation. Logs: AFW/10s, AFWPACE/s, AFWTIME/s, DLSSMV/s.
2. Spot B (hands in face, katana drawn, wave both hands slowly then fast; then a fight): black outlines, slivers beside hands, double
   image on hands / enemies, grass shimmer. Log the warp GPU max.
3. Spot C (brazier 1 m in front of a wall; a torch against sky): close one eye then the other - flame on the brazier, not the wall.
4. Spot D (menu -> game -> cutscene -> game; quit to title): no mixed-eye frames, title flat.
Then: `vr_afw=0` same spots for the A/B, and `afw_history_blend=0` vs default if D1 is not done.

## 5. For the owner - paste to the main thread
> Read `docs/AFW_REVIEW_RUBRIC.md` (and `docs/research/afw-refs/*.md` for the sources). Before the next AFW push, go through §3 (18
> defects found on main 0ec67eb - the first six are small and definite: single `afwOn` write, depth metadata inside the slot seqlock,
> `lin()` only for sRGB targets, `content[]` rect, depth state for the PS, A's fov/ticket for the warped eye) and §2 D1 / E1 (history blend
> ungated by motion; mvfix idle when `dlss_eye_chain=0`) - those two are the most likely remaining double-image sources. Then §B/C
> (round-not-floor, tie-free splat, one-sided search, reprojected src-3, sky-safe speck rule). Log what §J asks for so the headset run
> can be graded. Push, and I review the diff against this rubric.
