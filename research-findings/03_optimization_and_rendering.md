# Optimization and rendering research for GoTVR (2026-10-23)

Sources are cited inline. `[Unverified]` marks engineering inference with no primary source; treat it as a lead, not a fact.
Many searches returned thin results, and several mod-specific questions had no public primary source.

## 1. Temporal upscaling in VR (DLSS / FSR / XeSS)

- **UEVR Native Stereo keeps temporal effects intact.** praydog's README says DLSS and FSR2 "usually" work without ghosting in Native
  Stereo; Synchronized Sequential (same-tick AFR variant) shows TAA ghosting/doubling and needs motion blur off.
  https://github.com/praydog/UEVR
  - Matches GoTVR's history: doubling in the sequential/AFR phase went away with a second RenderView per frame.
  - It is not stated whether UEVR uses one DLSS instance or two. Unverified.
- **Streamline supports multiple viewports.** Pass a viewport ID to `slDLSSSetOptions`, `setTag`, `slAllocateResources`,
  `slEvaluateFeature`, `slFreeResources`. Resources are per viewport; `eOff` does not free them (call `slFreeResources` after flushing
  the command list). Jitter offsets must be in pixel space and kept out of the SL matrices. `mvecScale` is {1,1} for [-1,1] motion
  vectors, or {1/renderWidth, 1/renderHeight} for pixel-space ones. The guide does not cover VR, history reset, or inverted depth.
  https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuideDLSS.md
  - **Implication:** the likely fix for the streaks is two viewport IDs (left, right) with fully separate evaluate calls. The guide
    documents per-viewport resources, not per-viewport history, so test it.
- **XeSS jitter/history rules.** Halton sequence, length scaled by (input/target)² (e.g. 8·(input/target)² at 50% scale); offsets in
  [-0.5, 0.5]; set `historyReset` on sudden scene/view changes. Debug motion vectors by setting velocity scale to 0 on a static scene;
  if the image shakes try ±1 scale on velocity and jitter. No VR section.
  https://www.intel.com/content/www/us/en/developer/articles/technical/xess-sr-developer-guide.html
  - **Implication:** "per-eye DLSS measured jittery" is the classic symptom of a jitter sign/unit mismatch or a jitter index shared
    between eyes. Check these before blaming DLSS.
- **Unreal shows the same failure class.** Instanced Stereo + TSR below 100% screen percentage draws a shrunken copy of the scene into
  each eye (internal-resolution ViewRect of the secondary view; at 50% with 2376x2376 eyes the copy is 1188x1188 at (1192, 0)).
  https://forums.unrealengine.com/t/instanced-stereo-tsr-below-100-screen-percentage-draws-a-second-shrunken-copy-of-the-view-into-each-vr-eye/2838321
  - **Implication:** when re-enabling upscaling, make sure each eye's input and output rects are never shared or overlapping.
- **Luke Ross's DLSS fix** reportedly uses "approximations, heuristics and a real-time reconstruction of missing data", works in DLSS
  Performance mode with no extra processing cost, covers 15 titles, toggles per scene. No technical detail public.
  https://mixed-news.com/en/real-vr-mods-dlss-update/
- Other reports: UE 5.6 DLSS smearing in VR blamed on TSR + deferred rendering, no fix
  (https://forums.developer.nvidia.com/t/dlss-plugin-in-unreal-engine-5-6-causing-smearing-and-ghosting-in-vr/337856); MSFS right-eye-only
  DLAA jitter, cause not stated (https://forums.flightsimulator.com/t/dlss-artifacts-right-eye-only/746527). "One eye is worse"
  usually means asymmetric handling of jitter or history.
- Epic docs: fixed foveated rendering (VRS) is not compatible with DLSS.
  https://dev.epicgames.com/documentation/en-us/unreal-engine/xr-performance-features-in-unreal-engine

## 2. Application SpaceWarp, Virtual Desktop, SteamVR motion smoothing

- **Meta ASW requirements** (https://developers.meta.com/horizon/documentation/native/android/mobile-asw/):
  signed 16-bit float motion-vector swapchain (RGBA16F); a depth swapchain the compositor samples; neither needs full resolution
  (query `XrSystemSpaceWarpPropertiesFB`); attach `XrCompositionLayerSpaceWarpInfoFB` incl. `appSpaceDeltaPose` to the layer's next
  chain; only one layer, must be a projection layer; Meta reports up to 70% extra compute; can toggle on any frame by attaching or
  detaching the struct; motion-vector pass should render opaque objects only; `appSpaceDeltaPose` fills background motion for pixels no
  draw touched and disables extrapolation on teleports/camera cuts. Not specified: MV units, reversed-Z handling, PC Link support.
- **Best practices** (https://developers.meta.com/horizon/documentation/unity/os-app-spacewarp/): put UI/HUD on a separate full-rate
  compositor layer (fits GoTVR's 16:9 UI layer); transparent pixels cannot carry two motion directions, so exclude them (fast near-field
  transparents such as controllers are the problem case); for hard-to-compute animation pass current position as previous position
  (small vertex judder, but smooth head/whole-object motion); stutter/stretching means a material is not writing MVs or they are wrong;
  enable late latching; debug with RenderDoc or Meta's MV overlay.
- **SteamVR** strongly recommends submitting depth and motion: `XR_KHR_composition_layer_depth` for depth, `XR_EXT_frame_synthesis` or
  `XR_FB_space_warp` for depth + motion. A missing depth layer only warns.
  https://partner.steamgames.com/doc/steamhardware/steamframe/compat/perf_criteria
  - **Implication:** a depth layer is cheap and runtime-agnostic: a good first step.
- **Virtual Desktop:** Synchronous SpaceWarp runs on the headset using the Snapdragon XR2 motion-estimation feature, so it does not need
  app MVs (article describes Quest 2; depth/MV needs not stated). https://uploadvr.com/virtual-desktop-synchronous-spacewarp/
  **Unverified whether VDXR exposes `XR_FB_space_warp`**; test with `xrEnumerateInstanceExtensionProperties` on the real setup.
  Streaming limits: H.264+ up to 500 Mbps on Quest 3, HEVC up to 200 Mbps, AV1 up to 200 Mbps (Quest 3 only); Godin claims VDXR is ~10%
  faster than SteamVR. https://www.uploadvr.com/virtual-desktops-vdxr-runtime/

## 3. Frame pacing

Meta (https://developers.meta.com/horizon/blog/a-vr-frames-life/): do not add manual waits, `xrWaitFrame` paces and may block; use
`predictedDisplayTime` for poses and sample as late as possible (locate views after render-side work); Quest default 72 FPS; profile
with GPU traces, not FPS; keep individual draws short so the compositor can preempt. NVIDIA: keep draws under ~1 ms; a single 5 ms draw
can block timewarp. https://www.thegamesmachine.it//wp-content/uploads/pdf/nvidia_vr_2.pdf

**Implication:** GoTVR logs 57-58 pairs/s on a 72 Hz headset (~20% missed). Check whether `xrWaitFrame` runs on a different thread
from game render submission, and whether the host re-predicts the pose at submit.

## 4. Stereo cost reduction

- **Cull once for both eyes.** NVIDIA VR SLI guidance: one visible-object list covering both eyes, per-eye constants per object; names
  duplicated shadow-map generation as a scaling loss (same NVIDIA pdf). A JCGT paper on single-pass stereo instancing measured 20-23%
  lower frame time in interiors, up to 27-52% in exteriors with frustum culling only; one occlusion query per bounding box serves both
  eyes. https://jcgt.org/published/0005/03/01/paper-lowres.pdf (different engine, rough guide only).
- **Reduce shading.** NVIDIA multi-resolution shading saves 25-50% of pixels (needs Maxwell-class HW). D3D12 VRS Tier 2 is the modern
  equivalent; Unreal's fixed-foveation example uses 1x1 centre, 2x2 mid, 4x4 edges. No speedup numbers on NVIDIA's page.
  https://developer.nvidia.com/vrworks/graphics/variablerateshading
- **Quad views:** MSFS 2024 offers fixed and eye-tracked foveation; GPU gain grows with resolution, some CPU cost; Quest Pro eye tracking
  works through Virtual Desktop's VDXR. https://www.uploadvr.com/microsoft-flight-simulator-2024-now-has-foveated-rendering/
  Needs four views per frame, which conflicts with a two-view design: long-term option.
- Sharing screen-space work between eyes (reuse eye 1 SSAO/SSR for eye 2): no source found. Unverified.

## 5. D3D12 handoff between game and host process

- Heaps, committed resources and fences are shareable via `CreateSharedHandle`; fences open as `ID3D12Fence` in D3D12 or via
  `OpenSharedFence` in D3D11.
  https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12device-createsharedhandle
- A GStreamer capture merge request replaced a CPU wait with a shared fence between D3D11 and D3D12 (no numbers; capture thread no
  longer blocks). https://gitlab.freedesktop.org/gstreamer/gstreamer/-/merge_requests/6733
- No benchmark comparing keyed mutex vs fence vs copy was found. Unverified recommendation: one shared fence with monotonically
  increasing values and a GPU-side wait on the host queue; avoid CPU waits.
- NVIDIA quotes ~1 ms to move one eye view over PCIe 2.0 x16 (8 GB/s, older multi-GPU context): avoid unneeded cross-device copies.

## 6. Near-field artefacts (arms, held items)

No source from another VR mod documents fixes for AO/SSR/shadow/MV ghosting on held objects. Engineering inference, Unverified:
- Render arms and held objects in a separate pass with their own depth range, or write a stencil mask.
- Mask SSAO/SSR/shadows by that stencil instead of disabling them near the hands.
- Write correct motion vectors for the edited pose by feeding the same edited previous-frame bone matrices.
Meta's guidance supports the third point: ghosting/stutter comes from MVs that do not match on-screen motion
(https://developers.meta.com/horizon/documentation/unity/os-app-spacewarp/). Grass over arms and the 10 cm near clip have no source;
a stencil-tagged arm pass that clears or reprojects depth would address both.

## 7. Shader cache and logging

No source found. Unverified: logging via a single-writer ring buffer flushed asynchronously, per-frame logs off by default.

## Ranked ideas for GoTVR

1. Per-eye DLSS with two Streamline viewport IDs plus a jitter audit (M): each eye gets its own viewport, history, jitter index and
   output rect; verify jitter sign/units against the XeSS and Streamline rules; test the velocity-scale-0 static case; reset history on
   camera cuts.
2. Submit a depth layer (`XR_KHR_composition_layer_depth`) and enumerate extensions for `XR_FB_space_warp` on VDXR and SteamVR (S).
3. Stencil-mask arms/held objects, then mask SSAO/SSR/shadows by stencil (M): re-enables those effects near the hands and removes
   grass-over-arm with a clean near clip.
4. Fix arm motion vectors using the same edited previous-bone matrices (M): attacks the see-through ghost copy of the arm directly.
5. Frame-pacing audit (S): `xrWaitFrame` on the right thread, late view location, `predictedDisplayTime` at submit, cap game rate to
   headset rate in menus; targets the 57-58 pairs/s result.
6. Single combined-frustum cull for both eyes plus shared shadow-map generation (L): sizeable but engine-dependent savings.
7. Fixed foveation through VRS Tier 2 (L): reported incompatible with DLSS in Unreal, check that first.
8. Async logging and a shader-cache warm-up pass (S): low risk.
