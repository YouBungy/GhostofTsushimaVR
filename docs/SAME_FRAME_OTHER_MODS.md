# Same-frame stereo research notes for GoTVR (Z0 to Z3), 2026-10-26

Legend: [SRC] = read in source code; [DOC] = docs, commit messages or articles; [INF] = my inference.
Local paths: GOW = /home/claude/adore11s/god-of-war-vr-mod/source/src
            EXT = /tmp/claude-0/-home-claude/59741349-a4e5-500f-a7fd-e604668f0e74/scratchpad/ext (uevr, reframework, cp77vr, vrto3d clones)

## 1. God of War VR (adore11s, D3D11, MIT)

### Re-running the render half: what BetweenEyes does
- The re-run unit is ONE function, the frame-graph kick sub_140426da0 (hk_Kick), called twice per frame
  (GOW/stereo/r1.cpp:491-673). This is not the whole render half. [SRC]
- Between the two kicks, BetweenEyes(mask) (r1.cpp:277-345) runs a hand-picked slice of the engine's own frame tail,
  each piece behind a mask bit. The default VR mask is 0x27e07 (r1.cpp:793). [SRC]
  - 0x800: waits for the render-begin job counters to reach zero.
  - 0x001: waits for the job counters and graphs the kick created, and releases them.
    - It deliberately does NOT do the once-per-simulation-frame memcpy of "previous frame state".
  - 0x002: runs the per-pass end-of-frame vfunc_1. The fog history ping-pong flip is then undone (F-012).
  - 0x004: drops the execution-job reference and waits on it.
  - 0x200: runs the engine's own complete render-frame reset (sub_140478980).
  - EyesSteal: byte-copies kick 1's recorded chunk contexts.
  - 0x400: zeroes the light-server per-frame accumulators.
  - 0x4000: sets render delta-time to 0 for kick 2.
  - 0x1000: runs the engine's render-frame begin (sub_14046c8e0).
  - 0x2000: restores the bank (after BetweenEyes).
  - 0x20000: a sync point before kick 2.
- How the mask was developed [SRC + DOC in comments]:
  - Stage 1 (r1observe): logged ~28 render-frame globals before and after each kick, to see which counters and graphs the kick creates (r1.cpp:1-3, 674-697).
  - Stage 2 (r1double N mask): a zero-delta double kick for N frames with a test mask (r1.cpp:823-829), toggled from cmd.txt at runtime.
  - Findings were numbered F-006..F-013:
    - F-006: waiting for kick 2's async work before the tail self-deadlocks.
    - F-008: graph release needs a null check.
    - F-009/F-013: the particle job cannot be skipped in either kick.
    - F-011: only an explicit whitelist bank works.
    - F-012: fog parity.
    - F-013: the sync point.
- Simulation is not repeated: only the kick is doubled. Time-driven render work gets dt=0 in kick 2 (r1.cpp:333-341, 612-615, 656-660). [SRC]

### Capturing the left eye
- The game records into 0x850-byte chunk contexts indexed by frameIdx. Kick 2 re-records the same contexts.
- After kick 1 drains, EyesSteal memcpys kick 1's contexts into 4 rotating mod-owned slots (GOW/stereo/eyes.cpp:243-266). The packets stay valid because the per-frame packet allocator is reset only when it is reused two frames later (eyes.cpp:3-11). [SRC]
- At end-of-frame submission, a call-site hook submits the stolen eye-0 contexts right before kick 2's chunk 0 (eyes.cpp:180-207). The render thread then executes: main ctx, eye 0 chunks, eye 1 chunks, Present.
  - A submit-serial check drops a steal from a frame that never submitted.
- The render thread hooks the command executor (eyes.cpp:209-227). When the last eye-0 stream has executed, it copies the backbuffer into eye texture 0. The HUD is pasted in first (SharpUiFinish).
- Eye 1 is copied at Present (EyesOnPresent, eyes.cpp:268-326).
- Pair-generation guard: if the eye textures were recreated between the two copies (a resize), the pair is dropped (eyes.cpp:107-131, 365-376). This fixed "one-frame flash of the startup intro".
- EyesRenderEye() tells every render-thread hook which eye is executing now. TAA, DLSS and HUD all key on it.

### Per-eye banking
- r1bank (r1.cpp:362-442):
  - The first attempt was a .data-diff-derived bank (r1bankgen.py output, r1bank.txt).
  - It was REJECTED (F-011, 2026-09-27): the diff also rewound per-frame GPU allocation counters, so kick 2 overwrote eye 0's data before it executed.
  - What shipped is a 6-entry whitelist:
    - reflection parity;
    - volumetric-fog history pointers (restored only if still on the same object: D-117 crash after area load);
    - render-time accumulator;
    - 16-step jitter/sequence index;
    - light-server accumulator (fixes eye-1 emissive/particle lighting);
    - DLSS jitter phase counter (DLSS on only, D-242). [SRC]
- .data diff instrument (r1.cpp:444-486, `r1diff 1|2`). [SRC]
  - Mode 1 snapshots the whole .data section (0x4064bd8 bytes) at three points: before kick 1, after kick 1, and after BetweenEyes.
  - It writes r1diff_between.txt (what BetweenEyes changed) and r1diff_k1_between.txt (pre-kick-1 vs pre-kick-2).
  - Mode 2 is the control: pre-kick N vs pre-kick N+1 of a normal frame.
  - Output is "va len before= after=" with 16 bytes each.
- dlssfind (GOW/stereo/dlsseyes.cpp:86-135): finds a counter by value-stepping. [SRC]
  1. Snapshot every 32-bit word of the writable sections.
  2. Keep the words that moved by exactly the observed jitter-phase step.
  3. Re-filter across evaluations until 12 or fewer remain.
  - dlssfindj (dlsseyes.cpp:137-169) finds where the jitter float pair lives.
  - Together these located 0x14506c5c8, the jittered-projection builder's phase counter.
- Per-eye previous camera (GOW/stereo/mutate.cpp:867-891). [SRC]
  - The RenderView builder derives "previous" matrices from the OLD contents of the RenderView.
  - Before each eye's build, the mod writes THIS eye's last projection/view (+0x00..+0x7f, +0xc0..+0xff) into it.
  - Live evidence before the fix: motion vectors eye0 -5.6 px, eye1 +5.7 px, with 97% of pixels over 0.5 px while the head was still.
- Skin palettes (r1.cpp:207-231, 703-752): previous = renderObject+0x1a8 if it was stored one frame id ago. [SRC]
  - Kick 2 therefore saw kick 1's current palette as "previous", so animated characters had no motion in eye 1.
  - Fix: copy kick 1's previous palette per render object, double-buffered by frame parity, and hand it to kick 2.
- TAA per eye (GOW/stereo/taaeyes.cpp). [SRC]
  - Detours the executor's Dispatch site and identifies the 12 TAA compute shaders from the pass object.
  - Before a TAA dispatch, copies this eye's last output into any bound input that a TAA dispatch wrote. After it, saves the output per eye.
  - Uses a 200 ms freshness rule and resets on the 2D/3D switch.
  - SHIPPED OFF by default (D-189: owner "everything moves like shifting").
- DLSS per eye (GOW/stereo/dlsseyes.cpp:486-533). [SRC]
  - NGX is wrapped via GetProcAddress. CreateFeature creates a twin with the same params.
  - EvaluateFeature swaps in the twin while EyesRenderEye()==1. Release/Shutdown handle the twin.

### Frame counters, jitter, pacing, pose
- Frame id 0x141227b04 is NOT advanced between kicks; r1fid showed it equal in both kicks (r1.cpp:224-226, 337-340). [SRC]
- Jitter phase is restored for kick 2, so both eyes share one phase and it steps once per frame (r1.cpp:399-405). [SRC]
  - Phase count raised to 8*(out/in)^2, clamped 8..64 (dlsseyes.cpp:171-178, 694-718).
  - DLSS sharpness forced to 0 in VR.
- Pacing: xrWaitFrame/xrBeginFrame/xrLocateViews run on the render thread at Present (GOW/vr/xr.cpp:2098-2140), and desktop vsync is forced off (GOW/frame/d3d_hooks.cpp:151-158). [SRC]
- Pose: one HeadcamPrepare per frame (GOW/stereo/headcam.cpp:154-241). [SRC]
  - Located for displayTime + 1 period.
  - Both eyes come from this one sample.
  - Frustum: one symmetric frustum covering both eyes (+5 deg margin).
  - The views travel with the stolen eye-0 slot to the render thread, so the submitted pose is the one rendered.
- Sync point (r1.cpp:624-642). [SRC]
  - Before kick 2, it spins until the render thread has presented every submitted frame (completed == submitted), with a 200 ms timeout.
  - The average and maximum wait are logged.

### What broke [SRC comments]
- D-221: the particle job rotates 3 deferred-free lists per CALL, so in VR nodes were freed after ~1.5 frames. That corrupted the heap in a cutscene (six crashes on 2026-10-15). Hardware watchpoints (D-222) found the writer.
- D-223, the actual cause:
  - A per-frame render-object record array is appended twice per frame and has no capacity check. The memset overran the pass objects behind it.
  - Fix: at the frame reset, point the base at a mod array 3x the size. The peak count is logged.
- F-013: advancing the particle upload rings (3 slots) twice per frame reused a slot while the GPU could still read it. Fixed by the sync point.
- D-117: banked fog pointers dangled after an area load.
- D-108/dlss-vr: shimmer from the jitter-phase split (eye0 odd phases, eye1 even), the shared NGX history, and the per-eye prev camera.
- Startup-intro flash: stale per-eye TAA history and eye-texture recreation.
- D-275: canted (Pimax) displays.
  - The game builds shadows/lighting once from view A, so canted eye views disagreed with it.
  - Fix: render both eyes parallel along the head and widen each frustum.
- D-225: lens flares were turned off (screen-space).
- Debugging tools:
  - cmd.txt runtime commands (r1observe, r1double, r1mask, r1diff, r1fid, dlsslog, dlssfind, eyeshot, wobble, rvprobe).
  - The crash log with kick phase (R1KickPhase).
  - Hardware watchpoints.
  - "wobble" gives both eyes the same sideways motion, to test temporal history.
  - dlsscmp compares eye0/eye1 DLSS input and output pixel by pixel. This separates "game drew different things" from "DLSS instance differs".

### Timing (from comment dates; the git history is squashed, with the first commit on 2026-10-17)
| Date | Milestone |
|---|---|
| 2026-09-27 | Double kick + whitelist bank verified (F-011) |
| 2026-10-04/05 | Sharp HUD, render-thread crash fixes (D-104..D-117) |
| 2026-10-15 | Cutscene heap-corruption investigation (D-221..D-223) |
| 2026-10-17 | Public release v0.1.0 |
| 2026-10-18 | DLSS correct in VR, v0.2.3 (jitter / prev camera / skin) |
| 2026-10-19 | AFR fallback mode, v0.2.6 |
| 2026-10-21 | Canted displays, v0.2.7 |

When R1 work started is unknown (before 09-27). [DOC/INF]

### GoW Ragnarok mod (rvseam.cpp)
- Mentioned only in mutate.cpp:868 ("as the GoWR mod's rvseam.cpp"). No public repo was found by web search.
- No local copy outside the excluded GoTVR folders (grep of /home/claude).
- Not found. Treat as unpublished. [DOC]

## 2. Other mods
- UEVR (EXT/uevr, src/mods/VR.hpp:27-41, src/mods/vr/FFakeStereoRenderingHook.cpp)
  - Synchronized Sequential (2514-2549). [SRC]
    - At the start of the next engine tick it re-calls FViewport::Draw before the world ticks.
    - It then either skips the next engine tick or the next viewport draw ("Skip Tick" / "Skip Draw").
    - That means one Present per eye: the frozen-tick model GoTVR already ships.
  - Native Stereo Fix (3296-3433), added 2025-02-08. [SRC]
    - Calls BeginRenderingViewFamily TWICE in one frame with the view count forced to 1, swapping views[0]/views[1].
    - The second call renders into a SEPARATE render target (scene capture). The comment says reusing the game's target "causes a 90% FPS drop because the engine is still working on the old render target".
    - Calls scene->decrement_frame_count() for the second render ("fixes motion vectors in the right eye").
    - Clones the OpenXR pipeline state (pose) from the last frame slot to the next.
    - D3D12 composite: left half from the game texture, right from the scene capture (D3D12Component.cpp:149-190).
  - Commit trail: 02-08 initial (D3D12) through 02-26 thread safety, about 18 days. Fixes were gamma, UI flicker, ghosting, UE5, level-change crash, black right eye, 2D mode, spectator. [DOC]
  - Ghosting fix for synced/AFR: per-eye FSceneViewState swap (3180-3190). UE keeps all temporal history in that object, so swapping one pointer banks everything. [SRC]
  - D3D12 copies use a ring of CommandContexts indexed by backbuffer index. Each has its own fence and waits before reuse (D3D12Component.cpp:196-215, d3d12/CommandContext.cpp:65-68, 348-350). [SRC]
- REFramework VR (EXT/reframework, src/mods/VR.cpp)
  - Default mode re-runs the application entry chain "WaitRendering".."EndRendering" a second time in on_end_rendering (3094-3200), with a removal list:
    - physics character controller, telemetry, UpdateMovie ("movies play twice as fast"), SpeedTree;
    - dynamics/cloth ("a cloth physics step in the right eye"), DrawWidget;
    - UpdateEffect is deliberately NOT called ("effects would run at a higher framerate").
    - BeginUpdateEffect/EndUpdateEffect ARE called, to avoid a fluid-sim crash. [SRC]
  - Each render presents. OpenXR eye = frame_count % 2. On the left-eye interval it waits for a present-finished event (3215-3232). [SRC]
  - TAA:
    - Initially forced off.
    - From 2022-04-01 (c23f592) the scene layer's old_view_projection_matrix is set from the pre-update view_projection, and RenderOutput DistortionType is set to Left/Right per eye (2048-2070).
    - DistortionType is the engine's own PSVR stereo path. [SRC; that it selects per-eye history is INF]
  - Timeline: [DOC: git log]
    - AFR on 2021-08-24.
    - "both eyes render at once" on 2021-09-18, with a toggle on 09-19.
    - "Fix many of synchronized rendering's crashing and rendering bugs" on 2021-10-01.
    - TAA fix on 2022-04-01.
- Luke Ross R.E.A.L. VR: AER (alternate eye) and AER v2.
  - The "DL(S)SS" fix reconstructs stereo motion vectors from the data the engine already hands DLSS, so one DLSS history survives alternating eyes. NVIDIA only.
  - Integrating it into a game is described as taking "days instead of weeks". [DOC: Patreon 152398440, mixed-news]
  - No same-frame mode found.
- Cyberpunk 2077 VR port (dariulone, EXT/cp77vr, D3D12, closed binary) [DOC: docs/*.md, commit messages]:
  - D3D12 in-place command replay: HANG. Scene batches use FrameGraph transient/aliased memory shared with async compute.
  - End-of-frame replay: DEVICE_REMOVED. Transient heaps and descriptors are reassigned.
  - RTV/DSV are baked at record time, so recorded passes cannot be redirected.
  - Non-transient batches (frame begin/end, prep) re-executed for free (docs/stereo-rnd.md).
  - Re-invoking the scene driver: AV. It re-invokes at node level (WRITE AV, docs/cp2077-node-replay-not-viable.md) and at driver level (READ AV on a single-use per-frame index).
  - Re-invoking the view-level orchestrator was a FALSE POSITIVE: it survived only because it did no rendering. The actual work is async jobs queued once per frame, and was measured as not doubled (docs/cp2077-renderview-orchestrator-reexec.md).
    - Lesson: verify that the second run really doubles the GPU work.
  - Geo-11-style GS injection works for geometry only. A deferred renderer's lighting/post stays mono.
  - What shipped (0.1.0, 2026-08-02): the second eye is a real engine view, a render-to-texture camera (holocall camera template).
  - Then per-view fixes (0.1.6, 2026-09-01):
    - clustered light culling binned over MAIN's frustum with the wrong near plane, so the second view lost its lights;
    - environment overrides applied per view through the engine's own producer under its critical section;
    - composition dispatched for MAIN only, so composition state is lent, and the eye copy is taken at the node epilogue;
    - views named by camera-name hash.
  - 0.1.8 (2026-10-19): one DLSS-G feature per eye; fog history refused across different frusta; sun cascades fitted to the union of both frusta.
  - Timeline: R&D dead ends in June 2026; RTT view proven 06-24; shipped 08-02.
- 3D Vision Automatic (driver) [DOC: docs.nvidia.com nv3dva_stereoscopic_issues]:
  - Duplicates draws per eye with heuristics. Square render targets (shadow maps) and small non-square ones stay mono, and a NULL Z means a 2D blit stays mono.
  - Breaks: post-process/deferred unprojection, scissor, HUD depth.
- VRto3D (EXT/vrto3d README): an OpenVR driver that consumes side-by-side output (it relies on geo-11/3D Vision/ReShade producing the SBS). It does not render the eyes itself. [DOC]
- BotW BetterVR (Cemu): patches the game to "render two frames before updating all of the game's systems". This is engine-level synchronized sequential. [DOC README]
- Bloodborne VR (shadPS4 fork, local /home/claude/bldbrne-vr) [SRC headers]:
  - Native stereo at the emulator level: right-eye "twin" resources, paired transfer barriers.
  - VrStereoQueue publishes pairs and shows the newest pair whose GPU work is done.
  - VrTemporalPair: "both eyes as one transaction", one upscaler context per eye.

## 3. D3D12 facts used
- Ring-buffer upload heap: track each frame's start offset plus its fence. When full, block on the oldest frame's fence. Size for the worst case. [DOC learn.microsoft.com fence-based-resource-management]
- PRESENT == COMMON (value 0). The back buffer must be in COMMON at Present.
- Implicit promotion to COPY_SOURCE/COPY_DEST is allowed for non-simultaneous-access textures from COMMON.
- Decay to COMMON happens at the end of an ExecuteCommandLists, not between lists in the same call. [DOC learn.microsoft.com using-resource-barriers...]
- Streamline: features are per sl::ViewportHandle. slSetConstants/slSetTagForFrame/slEvaluateFeature take (FrameToken, ViewportHandle). [SRC /home/claude/deps/sl/sl_core_api.h:55-70,141-262]
