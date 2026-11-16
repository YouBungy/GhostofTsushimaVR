# GoTVR native stereo (same-frame, Z0): critique against the other mods, and the pathway

Written 2026-10-31 by the second Claude thread. Sources: a full audit of the same-frame code on main `9d691b6` (`docs/research/afw-refs/
gotvr_sameframe_audit.md`: `z0::secondHalf`, `hParity`, `kPrep/kTail/kBank/kStamp`, `hFade`, `rfix`, `pub::`, presets, BUGLOG 0.21.0-0.22.76,
RENDER_PLAN, SAME_FRAME_LOD_RESEARCH, TEST_PLAN_SAME_FRAME, STEREO_ROUTE); the reference mods read in source (`native_stereo_mods.md`: UEVR
native stereo / synchronized sequential, REFramework's chain re-run, FC2VR, Crysis VR, Far Cry VR, QuakeVR, Doom 3 BFG VR, Vireio, the
Cyberpunk VR Port's stereo R&D docs and pass census, vorpX, Luke Ross, Valve GDC 2015/2016, Croteam, Meta SSR); the playbook (ch17 FC2VR / FEAR
VR / D2R zero-delta elision / Titanfall2VR shared shadows, ch19 shared-shadow profile, STR-008, STR-013). Tags: `[CODE]` GoTVR, `[REF]` another
mod / talk, `[LOG]` the BUGLOG's measurements, `[INF]` inference.

## 0. Verdict

GoTVR's same-frame mode is the **right architecture class** - "render the world twice, simulate once": after the game's own Parity the mod re-runs
the CPU render half of `GameTick` (56 steps, a 45-call whitelisted prep, 3-call tail, 5-word bank, the clock frozen, the frame counter kept, six
temporal stamps rewound, the fade stamp rewound per object) `[CODE secondHalf L15470-15529]`. That is the same family as REFramework's
`WaitRendering..EndRendering` chain re-run, FC2VR's second `RenderViewport`, Crysis VR's `RenderSingleEye(0/1)` `[REF]`, and it is what the
playbook calls rung 1. Its stereo is geometrically correct (one head sample for both eyes, per-eye frusta with a 3 deg margin, rfix keeps skinned
characters right), it never double-ticks audio or the simulation, and it fails closed on a game patch (53 + 45 + 3 verified call sites).

What it has **not** done is the second half of every successful rung-1 mod: **share the view-independent work and isolate the view-dependent
state.** It renders all 69 passes twice - the sun's shadow cascades, the volumetric fog, the light tile lists, the UI passes 60-64, the HiZ readback
nobody consumes - and it leaves the engine's parity-slotted buffers and single temporal histories (fog, SSR) shared between the two renders by
design (variant N). The measured result `[LOG]`: GPU-bound at **~51 pairs/s, the same pair rate as alternate-eye**, so same-frame buys correctness
(one simulation per pair, no AFW warp artefacts) and nothing else, at a game-thread cost of 17-24 ms per pair (the second half 8-10 ms). Three
owner-visible defects are open in it - the left-eye light flicker (0.22.1), shadows moving in presets 8/9 (0.22.12), fewer right-eye particles
(0.22.54) - and the `fadefix` self-test has been red since 0.22.32 without a diagnosis.

The references show the gap is closable: FC2VR's shared sun shadows and one wide culling camera took "busy towns to a solid 90 fps"; the Cyberpunk
port renders its sun cascades once and lends sky / wind / fog from one view; Valve shares the shadow buffer; Croteam renders shadows once. §3 is
the pathway: measure per pass, fix the three defects (two of which are the *same* shared-state class the perf work has to touch anyway), then share.

## 1. Side by side

| | GoTVR same-frame (Z0) | REFramework (RE Engine) | FC2VR (Dunia) | Cyberpunk VR Port (REDengine 4) | UEVR Native Stereo (UE) |
|---|---|---|---|---|---|
| Second eye produced by | re-running GameTick's render half with a frozen clock `[CODE]` | re-running the app chain WaitRendering..EndRendering with an eye transform; sim / physics / movie / UpdateEffect pruned from the chain | the engine's `RenderViewport` called twice off-screen, per-eye camera / RT / depth | an engine render-to-texture camera view running the frame graph for its own eye | the engine's own 2-view family (`GetDesiredNumberOfViews = 2`) |
| Culling | per render, each eye's frustum; right eye's *position* = left's (rfix) | per render | **one wide head-pose frustum for both eyes** (+ margin; flat FOV kept for LOD) | per view (engine) | per view (engine; whole-scene shadow casters from one selected view) |
| Sun shadows | **twice** ("not done", 0.22.28) | twice | **once** (right eye skips caster cull, gather, clear and draw; samples the left atlas) | **once** (cascade layers copied out of the aliased atlas; MAIN's clear replaced) | once (engine, per family) |
| Fog / volumetrics | twice; history shared by default (`fog_per_eye 0`) | twice; volumetrics force-disabled (known broken per eye) | - | fog grid lent from one view | engine |
| UI | twice (passes 60-64 both renders; UI on its own layer anyway) | PrerenderGUI re-run so both eyes have UI | once | - | engine |
| Particles | right render re-runs the particle steps with dt 1e-4 - **fewer in the right eye**, cause not established | `BeginUpdateEffect/EndUpdateEffect` called, **`UpdateEffect` skipped** ("effects would run at a higher framerate") | - | - | synchronized sequential: skip-tick vs skip-draw trades particle speed |
| Per-eye temporal | TAA history + private velocity per eye (preset 9), pass-25 shadow mask per eye, DLSS two features; **fog, SSR, light tiles shared** | per-eye previous VP written back per eye; distortion type flipped per eye | per-eye DLSS with per-eye prev VP / jitter | per-eye upscaler contexts ("neither eye accumulates the other's history") | per-view `FSceneViewState` |
| Parity / once-per-frame engine state | **shared** (variant N keeps the counter: `frame & 1` slots rewritten by the right render while the left's GPU work may read them; ~12 "stamp == counter" guards skipped) | engine frame advances per chain run | - | sky cache advanced by both views -> 0.4 s flicker; fixed by letting only MAIN advance it | `decrement_frame_count()` so the right eye sees a frame advance |
| Cost | ~51 pairs/s = alternate-eye's rate; second half 8-10 ms CPU | ~2x CPU chain + GPU; async rendering option overlaps the eyes | 90 fps busy towns after sharing | second view 4.3-5.6 ms **CPU** critical path; view-independent GPU work ~12 % of the frame | cheapest of UEVR's modes |
| Open defects | left-eye light flicker, shadows move (8/9), right-eye particles, proxy-set count differs per render, `fadefix` red | volumetrics / lens flares off; light shafts hooked | - | fixed: sky flicker, blinking cascades, jittering vegetation, mirror ceiling | custom passes assuming one view; split-screen fallback on old UE |

## 2. Critique by area

### 2.1 The frozen clock and the right-eye particles (zero-delta render elision)
`secondHalf` sets `c[0] = 1e-4` and zeroes four more clock fields `[CODE L15483]`, then re-runs the particle-side steps 37 / 41 / 44 and FrameEnd 45.
The playbook records exactly this symptom from D2R VR: "butterflies disappearing when delta is zero", so its right pass uses 0.01 ms and the chapter
names it **zero-delta render elision** - "suppressing time can suppress drawing, while a small nonzero delta does not prove simulation-once" `[REF
ch17]`. REFramework's answer is structural: run the effect system's *begin / end* for the second eye but not its *update*. GoTVR's docs admit "whether
that is a sim step, an upload-ring advance (GoW F-013) or idempotent is not established". So: the right eye's missing particles are most likely
**the engine's VFX update early-outing on a near-zero (or zeroed) delta and not refreshing the draw data** (the alternate-eye frozen tick fails the same
way, AFW does not - consistent). Fix class: separate draw admission from update admission - find the VFX update's dt read (one of the four zeroed
fields is the prime suspect) and give *only that consumer* the real dt on the right render while the rest stays frozen (STR-008's "borrow the
engine's own switch": GoT may have a debug flag that freezes particle simulation but keeps drawing). Test: the particle census (passes 45-56, not pass
56 alone) L vs R, then the clock-field bisection - `PARTICLES_RIGHT_EYE_DIAGNOSIS.md` §3.

### 2.2 Shared parity-slotted buffers: the left-eye light flicker (open since 0.22.1)
Variant N keeps the frame counter, so every engine buffer indexed by `frame & 1` (spot / tile shadow records at `0x1433B3310`, AA instance streams,
the HiZ readback, List2 light tiles; LOD_RESEARCH §12) is **written by the right render into the slot the left render's GPU work is still reading** -
the CPU runs about one render ahead of the GPU (`stereo_sf_gpu_sync` waited 7-8 ms for the left fence `[LOG]`). Two slots cannot serve two renders
per tick with a one-render lead: if the right wrote the other slot, the next tick's left would overwrite it while the right's GPU reads it. That is why
GoW F-013 inserted a sync (too costly here: 7-8 ms) and why CP2077 stopped the second view from advancing the sky cache. The fix class is **twin the
view-dependent buffers for the right render** (the pass-25 shadow-mask bank already does this for one producer `[CODE p25PatchCam]`): the `hdiff`
tool found 464 pages only the right render writes - the writers of the `frame & 1` records among them get a right-eye twin (allocate once, redirect
the right render's writes and the matching binds, the FC2VR "twin the targets, twin the depth too, mirror the Clear" recipe `[REF ch17]`). Variant I
(advance the counter) is not the answer - it re-runs the once-per-frame guards and flickered bright lights `[LOG 0.21.2]`.

### 2.3 Shadows moving in presets 8 / 9 (open since 0.22.12) - probably the cascades, and the perf win is the same fix
Each render refits and re-renders the sun's cascades from **its own eye's camera**: the cascade splits, texel grid and fit depend on the camera, so the
two eyes sample the sun shadow from two slightly different atlases - shadow edges that differ per eye read as "moving" shadows when the eyes
alternate attention, and they shimmer when the fit jumps `[INF - the pass-25 per-eye bank was verified running yet did not fix it, which points
past the mask to the atlas]`. Every reference that solved shadows did the same thing: **one shadow producer for both eyes** - FC2VR (fit to the wide
camera; the right eye's sun passes only reset, no clear, no draw), CP2077 (cascade layers copied out of the aliased heap before MAIN's clear), Valve
("Shadow buffer is shared by both eyes"), Croteam, Crysis VR (`ShouldRenderShadowMaps() { return eye != 1; }`), Titanfall2VR (combined two-eye
frustum fit; second eye suppresses the cascade draws **and their clear**) `[REF]`. The playbook's contract: share only when the coverage contains both
views, light / caster / cascade state agrees, and the resource survives the whole pair; keep screen-space shadow evaluation per eye `[REF ch19]`.
For GoT: fit the cascades to the **union** of both eyes' frusta (the AFW union-FOV code exists `[CODE g_afwUnion]`), render them in the left render
only, skip the right render's cascade passes' clear and draws (the R1 pass-table masking is the mechanism - it is dormant in Z0 but the pass bodies
are visible per render through `hPassBody` `[CODE L11715]`), keep the atlas alive across the pair (CP2077's aliasing lesson: check the atlas is a
committed resource or copy it out). Per-eye shadow *mask* (pass 25) stays per eye. Gate: shadows identical between eyes in a static scene (a L/R
difference image of the shadow mask), and the moving-shadow complaint gone.

### 2.4 Everything else rendered twice that need not be
UI passes 60-64 (the UI is published on its own layer - the right render's are wasted), the HiZ readback and occlusion setup (presets 7-9 never
consume them), the volumetric fog volume (view-dependent froxels, so per eye is *correct* - but its single temporal history is advanced twice per
tick and shared: `fog_per_eye 0` by default since 0.22.31 for cost), the light tile lists (view-dependent, keep), the prep's 45 calls (grass prep
measured "no gain" when skipped - the others not measured), `hFade` on every object twice. The Cyberpunk census is the honest ceiling: ~12 % of
command lists are view-independent in a deferred renderer; FC2VR's experience says the sun shadows alone can be "over half of the main thread's
time in a busy town" `[REF]`. GoT's forests and villages are shadow-heavy; expect the sun cascades to be the one big win, the rest 2-5 % each.

### 2.5 CPU: the second half is the critical path on this PC
17-24 ms per pair on the game thread (sim ~9-13 + second half 8-10) `[LOG]` = 42-58 pairs/s before the GPU is even asked. The AFW rate problem
(58 ticks/s, CPU-bound) is the same wall seen from the other side. CP2077's second view costs 4.3-5.6 ms CPU; GoT's 8-10 includes visibility jobs,
proxy-set evaluation (~620 k evaluations/s per eye), draw recording for 69 passes, `hFade` per object, and a frame-end wait. Sharing culling
(§2.6) and skipping the shared passes' recording are the CPU wins; REFramework's "asynchronous rendering" (overlap the two eyes' recording) is the
structural one.

### 2.6 Culling: one union frustum, not two per-eye passes
GoT culls per render (each eye's frustum, rfix position). FC2VR culls once with a wide head-pose frustum (+ margin, flat FOV kept for LOD) and
renders both eyes from that list; Unity single-pass does the same `[REF]`. For GoT this (a) removes the right render's visibility and proxy-set
work (CPU), (b) ends the **per-render proxy-set discrepancy** (1607 vs 1627 visible sets, 50 k vs 53 k fade instances `[LOG]`) because both renders
draw the same list, and (c) is a precondition for shared cascades (one caster list). Cost: a few percent more draws per eye at the margins. The
playbook's STR-013 warning (per-view culling engines prefer two views) applies to engines that cull per view *for free*; GoT's second render pays
for its culling in full, so the union is the right trade here.

### 2.7 Temporal state the references keep per eye and GoTVR shares
Fog history (default shared), SSR history (not started), light-tile round robin, the volumetric noise phase (same for both renders - good), the
engine's non-TAA motion consumers when `taa_eye_chain 0` (grass / tree wind, skinning reproject against the other render's camera). Per-eye
DLSS exists but same-frame DLSS has not been re-tested since the 0.22.54 jitter fix, and `evOtherHalf` (an evaluate running while the game thread is
in the other half) is counted but never asserted. REFramework and CP2077 both treat "no history shared between eyes" as a rule, not a preset.

### 2.8 Robustness and hygiene
- `fadefix` self-test **red since 0.22.32**, attributed to Wine, never shown; `hFade` also misses the inline writer at `0xB004D0` and races across
  worker threads (restore vs another job's write) `[CODE L15431-15441; LOD_RESEARCH 211]`.
- No vectored exception logger for the Z0 half (`r1::onFault` keys on `r1::inSecond`, which Z0 never sets) - a crash inside the second half gives no
  step attribution beyond `g_crumb`.
- Hard-coded data addresses (clock, counter, frame object, scheduler, stamps, bank, grass) are protected only indirectly by the call-site checks.
- `vr_same_frame` and the `stereo_sf_*` keys are not in the README; same-frame silently falls back to alternate-eye on a failed check with no
  in-headset signal.
- The install checks themselves are exemplary (53 call sites as `E8 rel32` to expected targets, 45 prep sites with constants) - keep that standard
  for every new patch below.

## 3. Pathway (each step has a gate; the order is deliberate - defects first, because two of them are the shared-state class the sharing must touch)

**P0 - measure per pass per eye (a day).** GPU timestamps around each pass body for the left and the right render (`hPassBody` sees every body;
the host's per-phase timer pattern) -> a table "pass : L ms / R ms / items L / R" every 10 s, plus the particle census extended to passes 45-56.
Gate: the table exists for a village and a forest; the sun cascade passes, fog, UI and HiZ have numbers. Without this every "share X" claim is a guess.

**P1 - the three defects.**
1. Particles (§2.1): clock-field bisection on the right render; separate draw admission from update admission; gate = equal census L/R and equal
   smoke in both eyes at a campfire.
2. Left-eye light flicker (§2.2): list the `frame & 1` writers the right render touches (hdiff's 464 pages, `0x1433B3310` first), twin them for the
   right render (the pass-25 bank pattern); gate = no flicker at a camp at night with TAA, `stereo_sf_gpu_sync` no longer needed as a test.
3. Shadows moving in 8/9 (§2.3) - solved by P2.1, so do P2.1 next rather than hunting it separately.
Also: make `fadefix` green or explain it (one session), add the VEH for the Z0 half, document the keys.

**P2 - share the view-independent GPU work (two to four days).**
1. Sun cascades once: fit to the union frustum, render in the left half, mask the right half's cascade passes (clear + draws) via the pass bodies,
   keep the atlas alive (check committed vs aliased; CP2077's copy-out as the fallback). Gate: identical shadow masks L/R in a static scene; GPU per pair
   down by the right cascades' cost from P0; the moving-shadow complaint gone.
2. UI passes 60-64 and the HiZ readback / occlusion setup skipped in the right half (small, safe).
3. Fog: keep the per-eye volume (view-dependent), but give it a per-eye history (`fog_per_eye 1`) once P2.1 has paid for it, or share the volume at the
   head pose if the census shows it is expensive and the per-eye difference is invisible (A/B in the headset).
Gate overall: pairs/s up by >= 15 % in the forest with the same picture.

**P3 - one culling frustum (two days).** Union frustum for visibility and proxy-set evaluation in the left half; the right half reuses the lists
(skip its visibility steps; the prep list shrinks). Gate: proxy-set counts identical L/R; second-half CPU down by the visibility share from the
Z0S step timer; no popping at the eye margins (the 3 deg margin may need to grow to the union).

**P4 - CPU overlap (optional, after P2/P3).** Record the right half while the left half's jobs run (REFramework's async rendering); the frame-end wait
becomes the only sync. Gate: game-thread ms per pair <= 13.9 at 72 Hz in the village.

**P5 - per-eye temporal hygiene.** SSR history per eye (the pass-25 pattern), `taa_eye_chain` decided by measurement (the AFW DLSS work's hands /
object-motion findings apply), `evOtherHalf` asserted, same-frame DLSS re-tested with `dlss_jitter_pairs 3` (row-only) once that exists.

**Strategic note.** At the owner's GPU, same-frame and AFW end at the same ~50-58 renders/s because both are CPU-bound on the same game thread.
P2 + P3 are the only path that lowers the per-pair cost of *either* mode's render half; AFW's late warp hides the rest. Do P0 first - it decides whether
the sun cascades are the 20 % the references suggest for this game or not.

## 4. For the owner - paste to the main thread
> Read `docs/NATIVE_STEREO_REVIEW.md` (sources: `docs/research/afw-refs/gotvr_sameframe_audit.md`, `native_stereo_mods.md`). Same-frame is the
> right architecture (render half twice, sim once) but shares nothing on the GPU and leaves engine parity-slot buffers and fog/SSR histories
> shared between the renders - that is where the left-eye light flicker, the moving shadows and the right-eye particles come from, and why it runs
> at alternate-eye's pair rate. Pathway: P0 per-pass GPU timestamps per eye (+ the particle census over passes 45-56); P1 the three defects
> (particles = zero-delta render elision, clock-field bisection, separate draw from update; light flicker = twin the right render's `frame & 1`
> buffers, pass-25 bank pattern; fix or explain the red `fadefix` test; VEH for the Z0 half); P2 share the sun cascades (union-frustum fit, left
> half renders, right half's cascade clear + draws masked, atlas kept alive) - this is also the moving-shadow fix - plus skip UI 60-64 and HiZ in
> the right half; P3 one union culling frustum, right half reuses the lists; P4 overlap the halves; P5 SSR / fog history per eye. Gates per step
> are in the doc.
