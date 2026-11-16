# Native (both-eyes-per-frame) stereo in shipped flat-to-VR mods, 2024–2026: technical digest

Scope note: project docs (e.g. `17-teardown-fc2vr-native-stereo.md`, `afw-uevr-comparison.md`) were not readable from this session (no project tool was exposed), so FC2VR is covered only from what fholger publishes about his Crysis/Far Cry ports. Primary sources were cloned and read directly for UEVR, REFramework, Crysis VR, vrperfkit and Quad-Views-Foveated. Everything not traceable to a source is tagged [INF].

---

## 1. How the shipped mods actually get two eyes per frame

### 1.1 UEVR (praydog) — three modes, only one is "engine-native"

UEVR's README defines the three rendering methods ([README](https://github.com/praydog/uevr)):

- **Native Stereo** — "uses the engine's own stereo rendering pipeline for fully synchronized eye rendering ... When it works, it looks the best, performs the best (usually)". TAA stays intact; DLSS/FSR2 "usually work without ghosting". Risk: crashes/graphical bugs in games whose renderer never shipped the stereo path.
- **Synchronized Sequential** — "a form of AFR that renders both eye frames one after the other on the same engine tick. The game world doesn't advance time between them." Cons: TAA ghosting/doubling, motion blur must be off. Sub-options *Skip Draw* (skip the next viewport draw; particles may run at wrong speed) and *Skip Tick* (skip the next engine tick; buggier, sometimes faster).
- **AFR** — one eye per frame, world advances in between; eye desync, nausea.

**Mechanism (from source, `src/mods/vr/FFakeStereoRenderingHook.cpp`):**

- Native Stereo installs a fake `IStereoRendering` device: hooks `AdjustViewRect`, `CalculateStereoViewOffset`, `GetStereoProjectionMatrix`, `RenderTexture_RenderThread`, plus `ISceneViewExtension` callbacks for UE5 ([DeepWiki architecture page](https://deepwiki.com/praydog/UEVR/3.1-vr-class-and-stereo-rendering-hook)). Unreal's `FSceneRenderer` then renders a two-view `FSceneViewFamily` into one double-wide target, exactly as a shipped UE VR title would. UEVR does **not** touch `r.InstancedStereo` anywhere in its source (grep confirms), so native stereo runs Unreal's *multi-view, non-instanced* path unless the game shipped ISR shaders. [INF] That path is where Unreal's own sharing lives: one scene renderer, one `InitViews`, shadow setup once per family (directional cascades set up for the primary view and projected into both), per-view light grids and post.
- Synchronized Sequential is literally "call `FViewport::Draw` again at the start of the next engine tick before the world ticks":
  ```cpp
  // This is how synchronized AFR works. it forces a world draw
  // on the start of the next engine tick, before the world ticks again.
  // that will allow both views and the world to be drawn in sync with no artifacts.
  if (in_engine_tick && vr->is_using_synchronized_afr() && g_frame_count % 2 == 0) { ... viewport_draw(viewport, true); ... }
  ```
  followed by setting `m_ignore_next_engine_tick` (Skip Tick) or `m_ignore_next_viewport_draw` (Skip Draw). This is the same shape as GoTVR's same-tick re-render: the whole game-thread render submission (`FViewport::Draw` → `UGameViewportClient::Draw` → `BeginRenderingViewFamily`) is run twice, so CPU cost scales ~2×. Praydog reports no numbers.
- **"Native Stereo Fix"** (`VR_NativeStereoFix`, with `UseSameStereoPass`) is a hybrid for UE5 games where true native stereo breaks: `begin_render_viewfamily_real` sets `views.count = 1`, calls `BeginRenderingViewFamily`, then swaps `views[0]/views[1]`, swaps the render target for UEVR's own scene-capture target ("re-using the existing one ... causes a 90% FPS drop because the engine is still working on the old render target") and calls it **again** — two one-view scene renderers per tick, i.e. render-twice at the view-family level with the game tick shared. It also calls `scene->decrement_frame_count()` "because it fixes motion vectors in the right eye" — the right-eye scene renderer must believe it is on the same frame number so TAA/TSR/DLSS velocity and history indexing line up.
- **Ghosting Fix** (`VR_GhostingFix`) for sequential/AFR modes: in the `FSceneView` constructor hook it swaps the `FSceneViewState` ("scene state") so each eye gets its own temporal history object (`set_scene_state(other_state)`), rather than both eyes sharing one history. That is the per-eye-history solution to TAA doubling. The VRto3D UEVR wiki warns it "can crash some games" ([VRto3D UEVR page](https://oneup03.github.io/VRto3D/wiki/UEVR)).
- Upscalers: UEVR exposes `r.TemporalAA.Algorithm`, `r.TemporalAA.Upsampling`, `r.ScreenPercentage` (10–150) and `r.Upscale.Quality` via its CVar manager (`CVarManager.hpp`). Community guidance (VRto3D wiki, 2025): DLSS 4 transformer (preset L/M via DLSS Swapper, 310.5.x) is usable down to 50%/Performance per eye; Frame Generation must be off (UEVR cannot distinguish DLSS from DLSS-FG); only one of XeSS/DLSS/FSR/TSR tends to be glitch-free per game.

### 1.2 REFramework VR (RE Engine) — same-tick render-chain re-run

REFramework's VR is the closest published analogue to GoTVR's approach. `src/mods/VR.cpp` `on_end_rendering`: on left-eye frames it immediately re-executes the engine's application-entry chain from `WaitRendering` to `EndRendering` for the right eye, with simulation entries removed from the replayed chain: `UpdatePhysicsCharacterController`, `UpdateMovie` ("causes movies to play twice as fast"), `UpdateSpeedTree`, `UpdatePuppet`, all `*Dynamics`/`EndPhysics` ("causes a cloth physics step in the right eye"), `DevelopRenderer`, `DrawWidget`; `UpdateEffect` is skipped so particles don't run at 2× ("we manually call BeginUpdateEffect and EndUpdateEffect which somehow solves the crash"). It also raises `via.Application.set_MaxDeltaTime` to 10 so the engine doesn't slow time when the doubled frame is long. "Use AFR" is the fallback (one eye per frame). CPU implication: the entire primitive-update/render-recording chain runs twice per tick on the game thread, and the issue tracker shows CPU-bound users (80% CPU on a 7700K with 50% GPU, [issue #143](https://github.com/praydog/REFramework/issues/143)). Mitigation: "Enable Asynchronous Rendering" toggles RE Engine's `DelayRender` so the render step overlaps (D3D12 only; "Causes crashes on D3D11"), and `WaitRendering` waits for present only on left-eye intervals "because we need the right eye to start render work as soon as possible".

Temporal handling: `on_pre_scene_layer_update`/`on_scene_layer_update` capture the five `SceneInfo` structs (scene, depth-distortion, filter, jitter-disable, z-prepass) and overwrite `old_view_projection_matrix` per eye so each eye's reprojection uses *its own* previous VP — a "temporal fix" that gives correct per-eye motion vectors without separate engine histories. There is also a "Force Disable TAA" switch. No shadow sharing is implemented: RE Engine's shadow passes run in the replayed chain [INF].

### 1.3 Crysis VR / Far Cry VR / HL2VR (fholger) — render twice, share shadow maps once

Crysis VR (`Code/VR/VRRenderer.cpp`) hooks `ISystem::Render` and calls `RenderSingleEye(0)` then `RenderSingleEye(1)` per frame with modified `CCamera`s, and hooks `CryD3D10Render::Shadows`:

```cpp
// only execute this function for the first eye, as shadow maps do not need to be regenerated for the second eye
// should save a small bit of performance
if (gVRRenderer->ShouldRenderShadowMaps() || !g_pGameCVars->vr_shadow_optimization) CallOriginal(...)
```
It also disables particle-system update on eye 1. The README is explicit about the cost: "the method I'm using to implement stereoscopic rendering [is] not the most efficient one ... On the CPU side, expect even the most powerful CPUs to struggle and cause reprojection! I'd recommend ... 5800X3D or Intel 12th gen or up" ([README](https://github.com/fholger/crysis_vrmod)). Far Cry VR and HL2VR use the same "full stereoscopic rendering" with a custom dxvk build ([frydrych.org](https://frydrych.org/)); the Aug 2026 HL2VR update added eye-tracked foveated rendering and frame-timing work specifically to pass Steam Frame verification, with "significantly improved" low-end CPU performance but no figures ([GamingOnLinux](https://gamingonlinux.com/2026/08/half-life-2-vr-mod-gets-a-big-upgrade-ready-for-the-steam-frame)). fholger's older *vrperfkit* adds VRS fixed-foveation and FSR/NIS upscaling to any D3D11 VR game ([README](https://github.com/fholger/vrperfkit)).

### 1.4 Luke Ross R.E.A.L. (Cyberpunk 2077, RDR2, Hogwarts, Indiana Jones, SW Outlaws, Elden Ring, HZD, KCD2) — no native stereo

Every R.E.A.L. title uses Alternate Eye Rendering: legacy AER renders one eye per frame and reprojects the other; AER v2 (Dec 2022/Mar 2023) adds frame interpolation with "1/2 rate"/"1/3 rate" modes (Quest 3 @72 Hz → 72 or 48 game fps) ([Patreon AER v2 post](https://www.patreon.com/posts/152398605)). Ross states the 11 ms budget at 90 Hz "must cover two eye renders", that NVIDIA frame-gen cannot be used because interpolated frames stay in the driver, and that >97% GPU load causes judder. The late-2024 "DLSS fix" reconstructs approximate per-eye stereo motion vectors from what the engine already hands to the DLSS library ("no measurable performance cost", lets DLSS Balanced/Performance be used) but "AER is still required" ([Patreon DLSS post](https://www.patreon.com/posts/118426847)); v19.0.0 (Apr 2025) adds DLSS Ray Reconstruction for four titles, mutually exclusive with the DLSS fix ([MIXED](https://mixed-news.com/en/real-vr-mod-dlss-ray-reconstruction/)). User reports: 3K×3K per eye, DLSS Balanced, ghosting/haloes if resolution is too low; one user avoids all upscalers under AER v1 because they "rely on previous frames" ([review thread](https://redlib.ssps.io/r/virtualreality/comments/1ew8j12/luke_ross_cyberpunk_vr_mod_review/lixxpym/?context=3)). So there is no "Luke Ross native stereo option" to learn from; the lesson is the inverse — AER is the CPU-side answer, bought with ghosting.

### 1.5 VRto3D (oneup03)

Not a stereo generator: an OpenVR/OpenXR driver that takes a side-by-side frame from UEVR/3D-fixed games and repacks it for 3D displays; it notes "DLSS, TAA, and other temporal based settings can create a halo" and that half-SbS render size halves cost ([README](https://github.com/oneup03/VRto3D)).

---

## 2. Sharing techniques and what they save

| Technique | Who ships it | Mechanism | Saving | Risks |
|---|---|---|---|---|
| Shared sun shadow maps | Crysis VR (`vr_shadow_optimization`); Unreal native stereo [INF] | Skip the shadow-depth pass on eye 2; cascades from eye 1 (fit to a frustum ~6.5 cm away) are reused | fholger: "a small bit"; shadow depth is typically a few % to 10–20% of GPU frame in open-world deferred renderers [INF] | Cascade fit must cover the union of both frusta or the right-eye edge loses shadow; cascade selection per pixel uses view depth so no visible mismatch [INF] |
| Union-frustum culling once | Unreal ISR path [INF]; NVIDIA broadcast SLI | Compute visibility for a frustum enclosing both eyes; second eye reuses the list | NVIDIA GDC 2016: draw calls per frame "roughly in half", second eye costs "hardly any more CPU" ([VRWorks GDC16](https://developer.download.nvidia.com/gameworks/events/GDC2016/cem_vrworks.pdf)) | Slight over-draw at the lateral edges (union frustum is wider by IPD/near) |
| Single-pass instanced stereo / D3D12 View Instancing | Engines, not injected mods | Tier 3 VI: everything not dependent on `SV_ViewID` runs once; only per-view work repeats ([D3D12 tiers](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ne-d3d12-d3d12_view_instancing_tier)) | CPU: halves draw/recording cost. GPU: not free — one UE4 report of GPU time +257% with ISR on ([UE forum](https://forums.unrealengine.com/t/instanced-stereo-rendering-increases-gpu-time-up-to-257-why-such-a-huge-performance-decrease/64034)); it is a CPU/draw-call optimisation | Requires shader permutations; no injected mod enables it post hoc; GoT's shaders would need `SV_ViewID` paths [INF] |
| Hybrid mono far-field | UE4 4.15–4.21 mobile (removed 4.22); HybridVR paper | Stereo near pass → mono occlusion mask → mono far pass → depth composite; split plane default 7.5 m ([UE doc](https://docs.unrealengine.com/4.26/en-US/SharingAndReleasing/XRDevelopment/VR/DevelopVR/MonoFarFieldRendering)) | Paper: primitive count "to nearly 50%", real savings only for split ≥ 8 m; near-zero/negative below ([HybridVR, IEEE VR 2019](https://www.lgdv.tf.fau.de/files/2019/07/HybridVR-reduced.pdf)) | "Kink" on lines crossing the plane, blur in far region, straddling objects drawn twice, transparency/post still stereo; users preferred hybrid only 29–41% of the time |
| Per-eye temporal history | UEVR Ghosting Fix (separate `FSceneViewState`), REFramework (per-eye prev-VP), Luke Ross (reconstructed stereo MVs) | Each eye needs its own history **and** its own previous-frame VP/jitter; the frame counter must be identical for both eyes (UEVR's `decrement_frame_count`) | Removes doubling/ghosting; Luke Ross: lets DLSS Perf/Balanced work | Two histories = 2× history memory and 2× upscaler cost; a shared history produces 6.5 cm disparity ghosting |
| Shared SSAO/SSR/volumetrics | None of the mods share them | — | — | Screen-space effects are view-dependent; sharing them produces wrong parallax [INF] |

Light binning/clustered lists: no mod reuses them across eyes; in Unreal the light grid is built per view [INF].

---

## 3. Resolution and upscaler strategies

- **DLSS 4 transformer per eye** — UEVR community standard in 2025 (preset L/M, 50% or Performance) ([VRto3D UEVR wiki](https://oneup03.github.io/VRto3D/wiki/UEVR)); R.E.A.L. v19 adds RR per eye. Each eye runs its own DLSS evaluation with its own history, jitter and MVs; the shared requirement is consistent frame index and correct per-eye previous VP.
- **Dynamic resolution via runtime** — `XR_META_recommended_layer_resolution` lets the runtime suggest a per-layer size each frame; Unity's implementation is documented for Quest 2/3 + Vulkan, floor 0.5 ([Unity docs](https://docs.unity3d.com/Packages/com.unity.xr.openxr@1.17/manual/features/automaticdynamicresolution.html)); whether Link/VDXR expose it on PC is not documented [INF: assume no].
- **Quad views (`XR_VARJO_quad_views` + `XR_VARJO_foveated_rendering`)** — app renders four projection views (two small high-res insets, two low-res wide); mbucchia's layer composites them on Quest Pro/Crystal with eye tracking ([Quad-Views-Foveated README](https://github.com/mbucchia/Quad-Views-Foveated)); Pimax states it "directly lowers the resolution in the non-focus areas" vs VRS which keeps pixel count, with VRS "typically 10 to 40%" and quad views "huge" but un-numbered ([Pimax](https://pimax.com/quad-views-foveated-rendering-for-pimax-crystal/)). Cost: four scene renders per frame — the worst possible fit for a game-thread-bound mod [INF].
- **VRS fixed/eye-tracked foveation (OpenXR Toolkit, vrperfkit)** — shading-rate texture per 16×16 tile, up to four elliptical regions, D3D12-Ultimate or NVIDIA D3D11; the only published figures are "20%" in one Varjo example and "+15 FPS" in MSFS when combined with NIS; the Toolkit docs state flatly "FFR will not help if you are limited by your CPU" ([Varjo/Toolkit blog](https://varjo.com/blog/dynamic-foveated-variable-shader-rate-with-openxr-toolkit-and-aero-a-k-a-foveated-rendering), [OpenXR Toolkit FR page](https://mbucchia.github.io/OpenXR-Toolkit/fr)).

---

## 4. CPU-side: how shipped mods cut the second eye's CPU cost

Measured numbers are essentially absent from the public record; what exists is qualitative:

1. **Nobody replays command lists.** UEVR, REFramework and Crysis VR all re-enter the engine's high-level render entry (`FViewport::Draw`, `WaitRendering→EndRendering` chain, `ISystem::Render`) and re-record. No shipped injected mod re-submits the first eye's D3D12 command lists with patched constants [INF, from code review of the three].
2. **Skip non-render subsystems on the replay** — REFramework's entry-chain pruning and Crysis VR's particle-update disable are the concrete examples; the saving is whatever simulation-ish work hides inside the render chain (cloth, movies, SpeedTree, effects).
3. **Share shadow-map recording** — Crysis VR's shadow hook removes the shadow-depth draw recording for eye 2 (CPU and GPU).
4. **Overlap render with the next tick** — REFramework's "Asynchronous Rendering" (`DelayRender`) and UEVR's `r.OneFrameThreadLag` CVar exposure; UEVR's Skip Tick variant trades sim correctness for throughput.
5. **Engine-native path** — UEVR Native Stereo delegates to Unreal's two-view scene renderer, where `InitViews` work is per-view but scene traversal setup, shadow gathering, GPU-scene updates and RDG setup happen once; this is why praydog calls it "performs the best (usually)". With ISR-compiled shaders the base/pre-pass draw recording itself halves (NVIDIA: draw calls "roughly in half").
6. **AER** — the only approach that genuinely halves CPU, and it is exactly the approach R.E.A.L. is criticised for.

Relevance to GoTVR's 22 ms/pair: the shipped render-twice mods (REFramework, Crysis VR) sit in the same regime and document it as CPU-bound; their mitigations are (2)–(4) above. The only mods that escape it either reuse an engine-native two-view renderer or give up same-frame stereo.

---

## 5. Runtime-side features

- **`XR_KHR_composition_layer_depth`** — UEVR requests it, submits a reverse-Z depth swapchain per view (`nearZ = FLT_MAX`, `farZ = near·depth_scale`) under the toggle "Enable Depth-based Latency Reduction" (`OpenXR.cpp` ~L1832–1864). On the Meta PC runtime, depth feeds positional timewarp/ASW; a Meta forum thread shows block artifacts from an outdated runtime when depth was submitted ([Meta forum](https://communityforums.atmeta.com/discussions/dev-openxr/asw-is-broken-with-openxr/858659)). Cost: one depth copy per eye per frame; benefit: better reprojection when the pair misses frame budget — directly useful for a 27-pair/s mod.
- **Virtual Desktop quirk** — UEVR pushes a *dummy* projection layer first "if we don't do this, timewarp does not work correctly on VD ... VD composites all layers using the top layer's pose" (`OpenXR.cpp` L1758).
- **VDXR** — ggodin claims "up to 10% improved performance" over SteamVR path ([VD dev post](https://lr.eu.psf.lt/r/OculusQuest/comments/17pymqo/virtual_desktop_update_rift_store_games/k8a5l9j/?context=3)). SSW (Synchronous Spacewarp) is a half-rate extrapolation — turn it off when measuring, since it masks a 27-pair/s mod as 54+ fps with its own artifacts [INF on the masking].
- **`XR_FB_foveation` / `XR_FB_space_warp`** — Quest-standalone extensions; not exposed by Link/VDXR on PC [INF]. UEVR requests only depth and cylinder layers.
- **`XR_VARJO_quad_views`** — see §3; requires the app to render four views.
- **`XR_META_recommended_layer_resolution`** — spec exists (ext 255) ([Khronos](https://registry.khronos.org/OpenXR/specs/1.1/man/html/XR_META_recommended_layer_resolution.html)); PC exposure undocumented.

---

## Bottom line for GoTVR

1. Same-tick re-render is the industry-standard injected approach (UEVR Synchronized Sequential, REFramework, Crysis VR); all of them are CPU-heavy and none publish fixes beyond pruning the replayed chain, sharing shadow maps, and overlapping the render thread.
2. The documented wins that apply to a D3D12 deferred engine without engine source: skip sun-shadow cascade rendering for eye 2 (Crysis VR), prune sim/update work from the replay (REFramework), per-eye temporal history with equal frame index and correct per-eye previous VP (UEVR/REFramework), submit depth layers (UEVR), dummy-layer trick for VD.
3. Nothing shipped reuses eye-1 visibility with a widened frustum or replays command lists; those remain GoTVR-specific experiments. VRS foveation helps only once GPU-bound.

## Sources

- [UEVR README](https://github.com/praydog/uevr); UEVR source read locally at `/home/claude/praydog/uevr/src/mods/vr/FFakeStereoRenderingHook.cpp`, `.../runtimes/OpenXR.cpp`, `.../CVarManager.hpp`, `src/mods/VR.hpp`
- [UEVR architecture (DeepWiki)](https://deepwiki.com/praydog/UEVR/3.1-vr-class-and-stereo-rendering-hook)
- [VRto3D UEVR settings wiki](https://oneup03.github.io/VRto3D/wiki/UEVR); [VRto3D README](https://github.com/oneup03/VRto3D)
- REFramework source read locally at `/home/claude/praydog/REFramework/src/mods/VR.cpp`; [REFramework issue #143](https://github.com/praydog/REFramework/issues/143)
- Crysis VR source at `/home/claude/fholger/crysis_vrmod/Code/VR/VRRenderer.cpp` and [README](https://github.com/fholger/crysis_vrmod); [vrperfkit](https://github.com/fholger/vrperfkit); [frydrych.org](https://frydrych.org/); [HL2VR Steam Frame update](https://gamingonlinux.com/2026/08/half-life-2-vr-mod-gets-a-big-upgrade-ready-for-the-steam-frame)
- Luke Ross: [AER v2 post](https://www.patreon.com/posts/152398605), [DLSS fix post](https://www.patreon.com/posts/118426847), [MIXED on v19 RR](https://mixed-news.com/en/real-vr-mod-dlss-ray-reconstruction/), [user review thread](https://redlib.ssps.io/r/virtualreality/comments/1ew8j12/luke_ross_cyberpunk_vr_mod_review/lixxpym/?context=3)
- [Quad-Views-Foveated README](https://github.com/mbucchia/Quad-Views-Foveated); [Pimax quad views](https://pimax.com/quad-views-foveated-rendering-for-pimax-crystal/); [Varjo quad view blog](https://varjo.com/blog/make-the-best-out-of-your-varjo-experience-update-on-varjo-quad-view-eye-tracked-foveation-and-varjo-base-settings); [OpenXR Toolkit FR](https://mbucchia.github.io/OpenXR-Toolkit/fr); [Varjo/Toolkit VRS blog](https://varjo.com/blog/dynamic-foveated-variable-shader-rate-with-openxr-toolkit-and-aero-a-k-a-foveated-rendering)
- [NVIDIA VRWorks GDC 2016](https://developer.download.nvidia.com/gameworks/events/GDC2016/cem_vrworks.pdf); [D3D12 view instancing tiers](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ne-d3d12-d3d12_view_instancing_tier); [UE4 ISR +257% thread](https://forums.unrealengine.com/t/instanced-stereo-rendering-increases-gpu-time-up-to-257-why-such-a-huge-performance-decrease/64034); [UE4 VR performance doc](https://docs.unrealengine.com/4.26/en-US/SharingAndReleasing/XRDevelopment/VR/DevelopVR/VRPerformance/)
- [UE4 Monoscopic Far Field](https://docs.unrealengine.com/4.26/en-US/SharingAndReleasing/XRDevelopment/VR/DevelopVR/MonoFarFieldRendering); [HybridVR paper](https://www.lgdv.tf.fau.de/files/2019/07/HybridVR-reduced.pdf)
- [XR_META_recommended_layer_resolution](https://registry.khronos.org/OpenXR/specs/1.1/man/html/XR_META_recommended_layer_resolution.html); [Unity automatic dynamic resolution](https://docs.unity3d.com/Packages/com.unity.xr.openxr@1.17/manual/features/automaticdynamicresolution.html); [Meta ASW/OpenXR depth thread](https://communityforums.atmeta.com/discussions/dev-openxr/asw-is-broken-with-openxr/858659); [VD dev on VDXR](https://lr.eu.psf.lt/r/OculusQuest/comments/17pymqo/virtual_desktop_update_rift_store_games/k8a5l9j/?context=3)

Unreadable/unfetched: Meta "Hybrid Mono Rendering in UE4 and Unity" blog (metadata only), Qualcomm SSW blog (metadata only), UEVR docs site (`docs.uevr.io` blocked), Quad-Views wiki page (blocked), mbucchia Toolkit sub-pages beyond the FR page.