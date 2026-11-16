# Audit: GoTVR "same-frame" stereo renderer (repo `/home/claude/ghostoftsushimavr`, main @ 9d691b6)

Scope read: `mod/src/gotvr.cpp` (the `z0::`, `r1::`, `pub::`, `taa::`, `occ::`, `fov::`, `dlss::` parts), `docs/RENDER_PLAN.md`, `docs/SAME_FRAME_LOD_RESEARCH.md`, `docs/TEST_PLAN_SAME_FRAME.md`, `docs/SAME_FRAME_OTHER_MODS.md`, `docs/SAME_FRAME_RESEARCH.md`, `docs/STEREO_ROUTE.md` (sessions 6-14), `docs/DESIGN_DOC.txt`, `README.md`, `docs/BUGLOG.md` 0.21.0-0.22.76, `docs/research/*.md`. No files were modified.

## 0. Two different "second render" mechanisms exist in the code; only one is the shipping same-frame mode

This matters because the task's keyword list mixes them.

| | **R1 / xr=3 "native stereo"** (0.7.x-0.8.x, dormant) | **Z0 / xr=4 + `vr_same_frame=1`** (0.21.0-, the live same-frame mode) |
|---|---|---|
| Unit re-run | one extra `RV_Post` on a cloned RenderView `V2` inside the same engine frame (`r1::hFvList` 11848-11859, `hRVPostInner` 12974-13020) | the whole **CPU render half of GameTick** (FrameBegin → FrameView → Frame → tail → Parity, 56 steps) run a second time after the game's own Parity (`z0::secondHalf` 15470-15529, hooked in `z0::hParity` 15560-15589) |
| Pass-table masking (`maskSecondRun`, `skipFrom`, `inMask`, `pristine`, BUG-16) | yes: 11704-11786 | **no** – the right render runs all 69 passes incl. UI 60-64 and Streamline 59 |
| Left-eye capture | mid-frame `capPre`/`captureLeft` in pass 0 of run 2 (11935-11939) | not needed: each render half ends in its own Present (BUGLOG 5121) |
| Light-list bank/lend (`resetBetweenRuns`/`afterSecondRun`/`hVcEnd`, BUG-15) | yes: 11635-11681 | not used; instead `kBank` (5 u64 words, 15359-15362) |
| Enabled by | `xr=3` (15825-15827) or the F2 brightness harness (13989/14097) | `xr=4` + `vr_same_frame=1` in `gotvr.ini` (15636-15638; default written **0**) |

`hRVPostInner` runs in xr=4 too, but `r1::thisFrame()` (11613) is only true when `hFvList` appended V2, which needs `r1::on` (11851); in xr=4 `r1::on` is 0 except while the harness runs (14103: `if (!savedOn && g_cfg.xr != 3) r1::on = 0`). `checkPassTable()` is called every RV_Post (12975/12978) but is a no-op until `tabRW` (11771). So the BUG-16 history, the "pristine" repair and the pass census are **R1-only** infrastructure; they are not what the owner is playing on.

Note also: **`README.md` does not document `vr_same_frame` or any `stereo_sf_*` / `stereo_z0_*` key** (render settings table at README 159-164, 199-214 only). The README's "both from the same game tick" (line 12) is true of alternate-eye too. The INI default for `vr_same_frame` is 0 (15636) – same-frame is only "the default" in the owner's INI (TEST_PLAN line 7).

---

## 1. Architecture of the same-frame right eye (Z0, variant N)

### 1.1 Control flow per game tick
- `hGameTick` 2588-2592: in same-frame, `g_pairPhase = 0; g_zPhase = 0;` then `oGameTick()` – the **left eye is the game's own render**; the right eye is produced *inside* that call. Pacing: `capPace(g_pairCap)` once per tick (2573), cap 58 pairs/s default (138, 446-457).
- `z0::hParity` 15560-15589 hooks `Parity_577820`, but acts only on GameTick's own call site (`__builtin_return_address(0) == g_base + 0x4C5281`, 15564) and only when the frame's mode byte `F[0x80F09] >= minMode(2)` (15567) – i.e. 3D-world frames; menus/videos/loading get no second render. After `oParity(p)` (15569) it sets `g_pairPhase = 1; g_zPhase = 1; g_lockGame = true;` (15582) and calls `secondHalf()`.
- `secondHalf()` 15470-15529, in order:
  1. abort guards: `alloc_() != 0` (15473), skinning items not ready (15474-15480, 0.22.36 – 30 in a row disables the guard);
  2. **clock frozen**: `c[0] = 1e-4f; c[10] = c[12]*1e-4f; c[2]=c[6]=c[14]=c[18]=0` (15483) – same shape as alternate-eye's frozen tick;
  3. **frame counter**: variant I `++*(u32*)G(0x19F1A50)` (15484); **variant N (shipping) keeps it** and instead `rewindStamps()` puts the 6 temporal "last frame I ran" stamps (`kStamp` 15395: TAA AA+0x1C008/0x1C00C/0x1C010, lighting 0x1498820, 0x33B3FEC, 0x34EE988) back to `ctr-1` (15398-15399, 15485);
  4. `runTail()` (3 frame-end calls, `kTail` 15303) + `bankRestore()` (5 words, `kBank` 15359) (15486);
  5. step 0 `FrameBegin 0x577920(…,3)` (15489); abort if `done_() != 0` (15490);
  6. `runPrep()` – 45 render-preparation calls copied from GameTick's head (`kPrep` 15320-15337, 15349-15358), with cond-1 calls (sound system block) always skipped and the frozen branch when `0x1489E18 != 0`;
  7. `rightCut()`, `lodMatchX()` (15492-15493), then steps 1-55 (15494-15524): FrameView (step 20 `0x59CB80` = Cam_TemporalUpdate, step 36 `0x5A07F0` = FrameView, step 42 `0x59FA60` = Frame/RV_Post), FrameEnd (45 `0x643D80`), a spin-wait `done_() != alloc_()` up to 3 s (15516), the frame tail (47-54), the grass release reconciliation (15523) and the engine's Parity again (step 55).
  8. clock restored (15527).
- Audio calls (`0x5B3E60`, `0x5B9980`, prep `0x768BA0`, the `0x141EDBC80` block) are deliberately not repeated (15510, 15513, 15331, 15352).

### 1.2 Camera / view constants per eye
- Both eyes come from **one head-pose sample** taken at `g_pairPhase == 0` (2681-2683); the right eye's pose is `g_pairSample.e[1]`; each eye gets its own asymmetric frustum with a **+3° margin** (`g_fovMarginDeg` 318/630; applied 2688-2689) so cull = render frustum, host crops.
- `hSlot43` 11323-11575 composes CAM-A per render. For the right half (`zRight = g_zPhase == 1`, 11515): **rfix** – the right eye keeps the **left eye's position** and gets right rotation+frustum; the eye offset goes into the relative view-projection `VPrel2 = T(-D)·VP_R` (11516-11522, 11564-11571). Reason (BUGLOG 5113): the simulation half placed skinned characters relative to the camera = the left eye. Consequence: the right eye's **cull/LOD position is the left eye's** (good: no LOD rivalry; see §3).
- Frame id for the mod: `frameCtr() = counter*2 + g_zPhase (+offset)` (770), so every mod subsystem keyed on frame ids (packet ring, publisher, FP pair anchor, occlusion slot owners) sees L,R as consecutive ids (735-739). Present side maps the 1st/2nd Present of an engine id to 2f/2f+1 (`zPresentId` 762-765).

### 1.3 Jitter
- Engine TAA jitter is Halton from the global frame counter (STEREO_ROUTE 157-158) → **variant N gives both renders the same jitter phase by construction** (LOD_RESEARCH line 92). DLSS: `dlss_jitter_pairs=1` → one phase per pair via `jit::project(g_pairPhase,…)` (11552); the per-eye history spacing check expects the counter to move by 1 per pair in same-frame (`want = g_zPhase >= 0 ? 1 : 2`, 2094).

### 1.4 Temporal histories per eye (what is banked, what is shared) – default same-frame preset 9
- `history_mode_sf` default **9** (638; 0.22.29 owner request): "PER-EYE CULLING + PER-EYE TAA HISTORY + VELOCITY" (`kPresets[8]`, 2411). Preset applied per stereo mode by `presetForMode` (2530-2532).
- **TAA**: per-eye history texture + reprojection matrices + private velocity (taa bits 7); `taa::sameEyeRun` 1328-1356 runs a second Cam_TemporalUpdate on this eye's banked previous camera. Caveat the code itself records: the private velocity "reprojects the PREVIOUS frame's depth from the ring … i.e. the other eye's depth" (2386-2387) – that was BUG-33 in alternate-eye; in same-frame the "previous depth" is the left eye of the same tick.
- **Per-eye camera chain** (`taa_eye_chain`): default **0** since 0.22.31 (537) – so every *other* engine pass measuring motion (grass/tree wind, skinning) still reprojects against the other render's camera (comment 822-825).
- **Shadow mask (pass 25)**: per eye under presets 8/9 with `taa_shadows_per_eye=1` (312, `perEyeShadows` 1460, `p25PatchCam` 1597). Owner still reported moving shadows in 8/9 (BUGLOG 4664, 4847), not resolved (4898, 4678).
- **Volumetric fog/lighting temporal `0x63C130`**: per-eye bank only with `fog_per_eye=1`, default **0** since 0.22.31 (538, `fogWanted` 1726) → **shared cross-eye history in default same-frame**; its noise phase `(frame % 233)*0.618` is identical for both renders (LOD_RESEARCH 196).
- **DLSS**: two features (ngxH0/ngxH1, 2152-2155), eye chosen from `g_camEye` set at Cam_TemporalUpdate (816); `evOtherHalf` counts evaluates that ran while the game thread was in the other half (2146-2151) – a race indicator the mod itself suspects. Same-frame DLSS "has not been run yet" as of 0.22.20 (BUGLOG 4733); owner tested it in 0.22.21-23 and reported ghosting/jitter ("awful", 4647).
- **Exposure**: ruled out by static RE (dt-scaled; right render dt≈0) (LOD_RESEARCH 201).
- **SSR**: no per-eye history; RENDER_PLAN 58-59 "Next RE step: find the SSR pass" – still open.
- **Skin "previous pose"**: `0x5922C0` copies world→prev **once per tick after the right eye** (LOD_RESEARCH 101-105). Both renders see tick n-1→n object motion; consistent with per-eye history (preset 9), inconsistent under engine cross-eye TAA (preset 7).

### 1.5 Occlusion / culling
- GPU HiZ occlusion test: presets 7-9 hand **no occlusion view** to any pass (2396-2404) → no previous-frame GPU occlusion culling at all, for either eye (so no cross-eye pop-in from it, but also no occlusion savings).
- CPU box occlusion (`Occ_TestBox`): `cull_cpu_occlusion` default **1** (505; the comment at 1085 saying "0 (default)" is stale). Since 0.22.37 each eye tests against its **own** last depth and the camera that drew it (`cull_occ_per_eye` 511; design 833-842, BUGLOG 6450-6474), image age 2 renders. Border keep `cull_occ_border=1` (0.22.42).
- Frustum culling: per eye via the injected projection/half-tangents (11555-11561) and the cull-camera copy (11529).
- `fov::` (12203+) is **variable-rate shading foveation**, not FOV culling; it is applied only to depth-bound geometry passes (`geomTarget` 12220) and skips passes 22,25,26,29,30,56 by default (BUGLOG 4598).

### 1.6 Publishing and showing the pair
- Each render half Presents (BUGLOG 5121: "presents = 2 × ticks"). `pub::copyFrame` 13551-13668 copies the back buffer into a shared texture per Present on the game's present queue, signals a fence (13639-13641) and writes `S->slot[eye][b]`; both images of a pair are **tagged with the left eye's frame id** (`tag = … pk.phase == 1 ? frame - 1 : frame`, 13664) so the host shows only complete pairs (BUG-25). Monitor mirrors the left eye only (13618-13627). Depth layer copied per image (13573-13581).

### 1.7 GPU timing of the two renders
- Both halves are recorded on the game thread and submitted by the engine's own job system to the single direct queue; **serialized on the GPU** (left graph → Present → right graph → Present), **overlapped on the CPU** (the second half is recorded while the left half's GPU work is still running). Evidence: the diagnostic `stereo_sf_gpu_sync` (15577-15581, `pub::gpuDone` 13547) waited **7-8 ms per pair** for the left eye's fence (BUGLOG 5086) – i.e. the GPU trails the CPU by ~a render. Same pair rate as alternate-eye at ~51 pairs/s (5085) ⇒ **GPU-bound**; same-frame buys no GPU time, only halves the simulation rate relative to AER's 2 ticks/pair.
- No CPU wait between the halves in the default path (the AER-only `waitPresented` at 2598 is after the SF `return` at 2592). The one CPU spin inside the second half is the frame-end wait (15516), up to 3 s, logging if it would block.
- Pair latency: the left image is held by the host until the right Present (tagging), so display latency ≈ both renders' GPU time.

---

## 2. Measured numbers in the docs

| Quantity | Value | Source |
|---|---|---|
| Second half CPU cost, flat Z0 | **3.4-6.3 ms**; main-view passes/tick 67 → ~135 | BUGLOG 5201 (0.21.2) |
| Second half CPU cost, VR same-frame | 8-10 ms (z1a), ~8 ms (z1g, 0.22.8), **9.5 ms** at 22-24 ms/pair game thread (0.22.42 era) | 5108, 5032, 4984, BUGLOG 6356+~14 ("39-46 pairs/s … 72 Hz") |
| Game thread per pair, same-frame | 17-18.6 ms (u0249) | 6009+4 |
| Pair rate, same-frame | 43 (z1a), 45 (z1g), 48 (0.22.8), **51** (z1c), 50-53 (u0249 = 100-106 eye renders/s), 39-46 (0.22.41, 72 Hz) | 5108, 5032, 4984, 5085, 6013, 6356+ |
| Pair rate, alternate-eye | **51 pairs/s** in the same session (GPU-limited both) | 5085 |
| AFW | 117-118 eye renders/s (0.17), 90-100 (0.18.0), ~58 cap/90 fps host later | 6013-6015 |
| Flat | owner "never below 140 fps normally"; 100 with research FX hooks | 4462 |
| GPU-sync diagnostic cost | 7-8 ms/pair → ~42 pairs/s; 8.7 ms avg on the simulator | 5086, 4633 |
| `perf_lod_scale 0.4` | −1.2 ms game thread/pair (22.9→21.7), ~+6 % pairs, GPU still ~95 % | 4581 |
| `perf_fast_memcheck`, `stereo_sf_prep_grass 0` | no gain above noise | 4580 |
| VRAM | 3.2-3.4 GB of 23.4 GB (14 %), equal with second render on/off/variant I; 4.4 GB in 0.22.31 | 5131, 4450 |
| What dominated | **GPU** (same pair rate as AER; GPU 92-98 % on the simulator either way) | 5085, 4454 |
| Identical-eyes capture | right render ends with 1607 vs 1627 visible proxy sets, 50,154 vs 53,620 temp-fade instances | 4876-4882 |
| hdiff | SF changed 12,085 pages, AER 11,867, 9,781 common; 464 pages only the SF right render writes; 44 pages behind 0x339BD38 (foliage/light-tile code) | LOD_RESEARCH 135-145 |
| LODCUT probe | camera cut byte set in **0** of ~600k proxy-set evaluations/eye/s | 4850 |
| Experiment 2 (right render does no proxy-set work) | ~620k evaluations/s skipped, **left eye still popped** → proxy sets ruled out | 4791 |
| Prep/tail/bank counters | ran every pair ("tail 3 calls and bank ran every pair") | 5032 |

Skeptical notes: the 3.4-6.3 ms figure is **flat, same camera, no prep/tail/fade hook**; the VR second half roughly doubles it (prep adds 45 calls, hFade runs on every object twice, rfix). No doc gives a GPU time per eye render or per pass; "GPU % is not logged" (6016).

---

## 3. Correctness issues (known or visible in the code)

1. **LOD crossfade snapped by the second render – fixed in 0.22.17 (`hFade`, 15431-15441) but with residue.**
   - Mechanism quoted at 15419-15426: `(stamp + 1) != frame id → fade SNAPS`. Fix: right render evaluates with the stamp rewound (`*w = (saved & 0xFF000000) | ((f-1) & 0xFFFFFF)`) and restores `*w = saved` afterwards.
   - Residue (a): the right eye's fade output is **one step ahead** of the left's for the same object (self-test 17918/17920: left 64, right 68) – a per-eye fade mismatch of X/126 per frame.
   - Residue (b): the fix only covers `0xAFFD20`; `0xB004D0` also writes `(frame | fade 0x7E)` inline (~`0xB01209`) "which hFade does not cover" (LOD_RESEARCH 211).
   - Residue (c): **the `fadefix` self-test has been failing since 0.22.32** and is attributed to Wine without diagnosis (BUGLOG 6535, 6585, 5974 "fadefix fails under Wine with 0.22.57 too"). Nobody has shown whether the game's `0xAFFD20` still behaves as the hook assumes.
   - Residue (d): `hFade` writes/restores a shared word from worker threads; if two right-render views (main + a cascade view) evaluate the same object concurrently the restore can race the other job's write. Not proven, not tested.
2. **Proxy sets (trees/rocks) still differ per render**: identical cameras gave 1607 vs 1627 visible sets / 50k vs 53k temp-fade instances (4876-4882); the right render's fade step X is **1** (frozen clock) vs the left's `round(dt·126)` (4885). Experiment 1 (`lodMatchX`, 15447) exists but is off; the discrepancy is unexplained and shared state (`+0x30D0 + (frame&1)*8` double buffer written by both renders, 4925). Open.
3. **Particles fewer in the right eye** – reported 0.22.54 ("the right eye has less particles"), **also with same-frame off** (6111, 6195 region "Open: fewer particles in the right eye (also with same-frame off – so not the same-frame second render)"). PARTICLES/s census added (11714-11728, 16274), default off (`debug_particle_census`). No result recorded. In same-frame the right render re-runs the particle-side steps 37/41/44 (`0x665F90`, `0x665E90`, `0x6332B0` on `0x33B40B0`) with dt=1e-4 – whether that is a sim step, an upload-ring advance (GoW F-013) or idempotent is **not established** in any doc.
4. **Left-eye light / black flicker in same-frame (TAA only)** – open since 0.22.2 (5097, 4658, 4664). Static candidates: `frame & 1`-selected buffers rewritten in place by the right render while the left eye's GPU work may still read them (spot/tile shadow records `0x1433B3310`, AA instance streams; LOD_RESEARCH 190-194); `stereo_sf_gpu_sync` test "inconclusive" (4629-4634). Variant N shares the parity → the right render writes the slot the left eye's GPU is reading. Not fixed; the proposed third slot not built.
5. **Shadows moving in presets 8/9** (grass in 8, trees in 9) – open (4664, 4847, 4898, 4678). Pass-25 per-eye bank verified running "92/92" yet shadows still move → cause elsewhere.
6. **Sun shadow cascades**: rendered **per eye from each eye's camera** (the whole render half re-runs; the view-list census shows cascade views are per-frame views). So no "missing shadows at the right edge" class, but double cost; 0.22.28 "Not done: sharing the sun's shadow cascades between the eyes" (4582-4583).
7. **Fog/volumetric lighting history cross-eye** in the default (fog_per_eye 0 since 0.22.31, 538) – each eye blends the other's fog; the owner saw per-eye fog differences under AFW (research afw-artifacts 32); in same-frame it is a half-IPD fog ghost at 0.95 blend.
8. **Engine TAA preset 7 in same-frame is self-inconsistent for moving objects** (LOD_RESEARCH 100-107): right eye's history = left eye of the same tick, but object MVs span a whole tick. Mitigated by preset 9 default, but the `taa_eye_chain` default 0 (537) leaves non-TAA motion consumers on the other eye's camera.
9. **DLSS in same-frame**: two evaluates/tick (per-eye features), jitter phase shared; `evOtherHalf` race counter exists because eye selection is by a game-thread global (`g_camEye`) read on whatever thread evaluates (2150-2151). `dlss_eye_chain` default 0 without AFW (README 209). Owner's same-frame DLSS reports: ghosting/"awful jitter" (4647, 4664); the 0.22.54 root cause (unjittered pass got the paired jitter) is fixed, but `dlss_jitter_pairs 1` still "leave[s] a 0.3-0.6 px jitter error in the motion vectors" (README 212). Not re-tested in same-frame since.
10. **Variant I vs N**: I = counter advanced (15484) runs all "== counter" once-per-frame guards again (list at 15533-15535) and step 19 `0x618D30` (15500); its known cost is bright-light flicker from `counter & 1` buffers (5203). I made no LOD difference (5008) and is out of the hotkey cycle (15552) but the code path remains and `g_zVarI` toggles the id space (750, 2578).
11. **What else keys on the kept frame counter (variant N)**: the second render **skips** every "stamp == counter" once-per-frame guard – per-frame registration lists `0x59F720/0x59F920`, prev-transform copy `0x93F8D0`, `0x57A030`, `0x57B190`, `0x57E0A0`, `0x7A7C00`, `0x9BC430`, `0xB378F0`, `0xC2BDF0`, `0x752178`, `0x99FF66` (5139); parity-slotted buffers (`0x64D150`, `0x6648D7`, `0x787310`, `0x6177E0`, `0x608EF0`, `0x6074D0`, `0x6660D0`, 5102); HiZ readback double buffer alternates per render regardless (LOD_RESEARCH 138-140); List2 light-tile round-robin advances per render (145); world sim `0x141805EC0` current/previous by parity (197). None of these has a per-render fix; which are harmless is "not identified" for most.
12. **Occlusion per eye**: GPU HiZ test off (preset 7-9); CPU test per eye with a 2-render-old own image; right eye's position = left's (rfix) so the right eye's own-depth reprojection is from a camera offset by only the rotation – fine, but the owner's last word on culling (0.22.41-0.22.44) was "better but not perfect … lights/shadows from the sun flicker in near the edges" (6358-6360), and `cull_occ_border` was added; no later report.
13. **Flat contexts / menus / cutscenes**: second render gated on mode byte ≥ 2 (15567) and `!g_flatRender` (2577); ids kept monotonic across switches (`zSwitch` 756-760, 0.22.1 menu bug 5114-5115). Stereo camera cutscenes are 3D-world frames → same-frame runs with the game camera held (`g_lockGame`). A right-eye Present that never comes (abort) is handled on the present side (test 17114 "102's right eye never presented") – the right eye "keeps its last picture" (15475).
14. **Dynamic resolution**: F2 size change goes through `rsz::applying` (11326) and `pub` texture rebuild (13562-13565); TAA bank `sameShape` checks exist (LOD_RESEARCH 122-123). No same-frame-specific hazard found, none tested.
15. **Skinning hang**: a model made during the left render leaves the right render's skinning job spinning forever (0.22.36/0.22.42) – mitigated by abort (15474-15480) + SKIN RESCUE watcher (14955-14987) + HANG BREAK (15053-15059). Root cause ("the tick's simulation had already done once and does not again") is intrinsic to re-running the render half without the sim.

---

## 4. Performance issues

**Rendered twice that need not be (nothing is masked in the Z0 path):**
- all 69 passes per eye incl. **UI passes 60-64** and the engine UI composite (both renders draw the UI; the UI layer publishes per frame id, 13635-13644);
- **sun shadow cascades** (per eye; sharing listed as "not done", 4582);
- the **Streamline/TAA resolve** (pass 59) per eye – needed for per-eye history, fine;
- volumetric fog/lighting temporal `0x63C130` per render (shared history, double advance);
- light tile lists / List2 clipmap per render (LOD_RESEARCH 145);
- particle-side steps 37/41/44 and FrameEnd 45 re-run (15509-15515) – unknown whether that is simulation work;
- GPU HiZ readback / occlusion setup per render (step 36 `0x5A07F0`), even though presets 7-9 never consume it;
- `runPrep()` re-runs 45 preparation calls incl. grass prep `0x7984E0` (skippable via `stereo_sf_prep_grass 0`, 15339 – measured "no gain", 4580) and instance/LOD managers;
- `hFade` runs on **every object twice** with an atomic per call unless `perf_fast_memcheck` (15435-15436).

**What is masked/skipped already (the real "mask" for this mode):** audio calls (15510, 15513), prep cond-1 sound block and `0x768BA0` (15331-15333, 15352), tail reduced to 3 calls (15303), `stereo_z0_skip` bitmask for steps (15276, 15386 – bisection only; group skips crashed, 5174), proxy-set evaluation skip (experiment 2 only).

**CPU:** the second half is ~8-10 ms of game-thread time per pair on top of ~9-13 ms (17-24 ms/pair, 6013, 6356+) – the tick is **not** CPU-bound at 50 pairs/s on the owner's PC but it is on the simulator (4454-4455 "its game is CPU-bound"). List building, visibility jobs, draw recording all run twice; the second half's job graph is waited for on the game thread (15516).

**GPU idle gaps:** none designed in; the GPU sync wait (7-8 ms) shows the GPU is continuously behind, so gaps are unlikely – but **no GPU timestamps exist** for the game (only the host's warp, 6023). The pacing cap (58) and host-driven cap (0.22.31) can idle the GPU deliberately.

**Memory:** no measurable VRAM delta (5131). Shared textures: 3 per eye + depth (13186, 13219-13230).

---

## 5. Robustness

- **Fail-closed install checks:** 53 Z0 call sites verified as `E8 rel32` to the expected targets (15645-15654); 3 tail sites + `lea` args (15304-15307); 45 prep sites + singleton-check bytes and constants (15340-15348); signatures for `ProxySet_Evaluate` (15410), `Vis_ObjectFade` (15429), camera constants (15254); the foliage release call chain (15691-15693); `visOccPatch` only on exact bytes (1086-1091). A game patch almost certainly fails one of these → **same-frame silently falls back to alternate-eye** (install returns before `g_zSF = vrsf`, 15654/15698) – logged, but there is no in-headset signal besides the preset squares.
- **Unverified hard-coded data addresses** used at runtime anyway: clock `0x1489DF0`, counter `0x19F1A50`, frame object `0x1EBD2C0`/`+0x80F09`, scheduler `0x1A0AB50+0x2B5C60/64`, `kStamp`, `kBank`, `0x34A2BB0`, `0x1EDD630/8`, grass `0x34B66A0`. These are only safe because the code checks above would trip first on a rebuild – an assumption, not a check.
- **Hang guards:** `z0.armed` file (15641-15643, cleared after 3000 halves 15606-15608); `Z0S` step timer >50 ms logging and `g_crumb` for the hang report (15386-15387); 3 s frame-end wait log (15516-15517); skin abort / rescue / hang-break; `drainFirst` 40 ms timeout (R1 only). **No vectored exception logger for the Z0 half** (the VEH `r1::onFault` 11684-11698 keys on `r1::inSecond`, which Z0 never sets).
- **Self-tests** (quick tests, 18311): `z0` (foliage defer/release, stamp rewind, same-frame ids/presents), `fadefix` (**failing since 0.22.32**, undiagnosed), `lodexp`, `lodcut`, `hdiff`, `hdiffw`, `taashadow`, `taachain`, `fogeye`, `presetmode`, `modecut`, `occeye`, `occsafe`, `occborder`, `skinready`, `skinrescue`, `perfopts`, `pacehost`, `visocc`, `fovskip`, `dlssjit`, `unjit`. Nothing tests the tail/prep/bank in situ (they "need the game", 5069, 5081), nor the second half's abort/`releaseRemade` path (5180 "The abort-path release has no test").
- **R1 pass-table self-repair** (`checkPassTable` 11770-11775, pristine copy 11752-11769) is real but only guards the xr=3 path.

---

## 6. Open items and owner-reported same-frame symptoms (BUGLOG), with status

| # | Symptom / item (owner quote where available) | First | Status |
|---|---|---|---|
| 1 | Foliage flicker / see-through grass with Z0 | 0.21.3 | **Fixed** 0.21.5 (grass buffer release deferred to step 55; confirmed 0.21.6) |
| 2 | Pop-in / noisier distant objects with the second render | 0.21.6 | Stamp rewind added 0.21.7; **not the cause** (0.21.8); VRAM ruled out (0.21.9 result); later subsumed by #6 |
| 3 | "Jin's body doesn't have any depth" | 0.22.1 | **Fixed** (rfix 11512-11522) |
| 4 | "The menus are huge and don't display in the right eye" | 0.22.1 | **Fixed** (monotonic ids, zSwitch) |
| 5 | "Light flickers when moving around" / "lighting bug only in same frame" / "black flickering in the left eye … distant lights from fires" (TAA only) | 0.22.1 → 0.22.22 | **Open.** GPU-sync test inconclusive (0.22.2, 0.22.25); static candidates in LOD_RESEARCH §12; no fix built |
| 6 | "LOD swaps do not blend … incredibly obvious" (both eyes) | 0.22.2 | **Fixed** 0.22.17 (`hFade`); owner not quoted confirming after 0.22.17 in the sections read; `fadefix` test fails since 0.22.32 (unexplained); proxy-set per-render discrepancy still unexplained |
| 7 | "pixelated ghosting" around moving things in both modes | 0.22.2 | Attributed to cross-eye TAA preset 7; presets 8/9 "fixed the TAA ghosting" (0.22.12); preset 9 made the same-frame default (0.22.29) |
| 8 | Shadows move in presets 8/9 (grass in 8, trees in 9) | 0.22.12 | **Open** (pass-25 per-eye bank verified running yet not fixing; 0.22.14, 0.22.22 "not fixed") |
| 9 | Body lag / hands late / snap-turn delay | 0.22.5-0.22.30 | Not a renderer issue; successive fixes (0.22.18, 0.22.30), still mentioned at 0.22.42 ("body keeps jittering") |
| 10 | Same-frame DLSS "awful jitter", semi-transparent doubled trees | 0.22.22-0.22.23 | Jitter root cause fixed 0.22.54 (unjittered pass); doubled trees "needs a recheck in the headset" (4635-4637); residual 0.3-0.6 px MV error with `dlss_jitter_pairs 1` (README 212) |
| 11 | "extremely laggy and unplayable" after t6 settings | 0.22.30/31 | Mitigated: t6 defaults reverted (`fog_per_eye 0`, `taa_eye_chain 0`, `cull_cpu_occlusion 1`), host-driven pace; cost = those fixes are off |
| 12 | Z0 turned off by `z0.armed` after a Steam-forced close | 0.22.33 | **Fixed** 0.22.34 (guard cleared after a minute) |
| 13 | "Occlusion is still broken in the right eye – objects pop in and out constantly" | 0.22.34-0.22.36 | Reworked 0.22.37 (per-eye CPU occlusion); 0.22.41 "better but not perfect – sun light/shadow flicker at the edges" → border rule 0.22.42; no later verdict |
| 14 | Freeze/crash on bomb hit; Heavenly Strike freeze (right render stuck in step 38) | 0.22.32-0.22.42 | Guarded (skin abort 0.22.36, SKIN RESCUE 0.22.42); root cause intrinsic to re-running the render half |
| 15 | "objects appear when snap turning" (proxy-set fade-in after a snap) | 0.22.44 | Mitigated (`snap_turn_instant_ms`, 15449-15460) |
| 16 | "the right eye has less particles playing than the left" (TAA too, same-frame off too) | 0.22.54 | **Open**; census tool only, default off |
| 17 | Variant I (counter advanced) as LOD test | 0.22.6/7 | No effect on LOD; flicker; removed from cycle, code kept |
| 18 | Sync point before the right eye (GoW F-013), per-eye skin palettes, per-eye skin/object motion | 0.22.0 "Not yet" | Still not done (sync exists only as a diagnostic, default 0) |
| 19 | Sharing sun shadow cascades between eyes; occlusion clamp fix | 0.22.28 "Not done" | Not done |
| 20 | SSR per-eye history | RENDER_PLAN 58-59 | Not started |
| 21 | README documentation of `vr_same_frame` / `stereo_sf_*` keys | – | Missing |

### Bottom line
The shipping same-frame mode is a faithful "render half twice, sim once" re-run with a hand-whitelisted prep/tail/bank (the GoW BetweenEyes pattern), not a pass-graph re-entry; the pass-table masking machinery belongs to the dormant xr=3 route. Its one proven state bug (the fade stamp) is fixed with a hook whose self-test is currently red. It is GPU-bound at the same pair rate as alternate-eye, renders UI, cascades, fog and the particle/light passes twice, keeps several parity-slotted and once-per-frame-guarded engine states shared between the two renders by design (variant N), and still carries three owner-visible open defects (left-eye light flicker, moving shadows in 8/9, fewer particles in the right eye) plus the un-reconciled proxy-set discrepancy.