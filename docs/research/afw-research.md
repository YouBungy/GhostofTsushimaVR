# PureDark AFW (Alternate Frame Warping): how it works and how to build an equivalent for D3D12 + OpenXR

Tags used below:
- **[CODE]** read directly in source. Paths are relative to the repo root.
- **[REL]** taken from PureDark's release notes.
- **[INF]** my own inference. It is not verified, because the warp DLL (`PDAFWPlugin.dll`) is closed and only its header and a dummy stub are public.

Repos examined:
- **RE9:** `/home/claude/puredark/reframework` (branch RE9AFW, commit 0811a8a, the same commit as tag RE9_AFW_v1.0-beta.6).
- **UEVR-AFW:** `/home/claude/ext/uevr_afw` (PureDark/UEVR branch `AFW`, commit fc8de10, 2026-08-20). This is a new find: it is a second, generic AFW integration for Unreal, and its header is newer than the RE9 one.
- **RE4R:** `/home/claude/ext/refw_re4r` (REFramework branch RE4RAFW, commit 6f4dc46).
- **pd-upscaler:** `/home/claude/ext/refw_pdupscaler` (REFramework branch `pd-upscaler`, commit 17f00c8). It contains `pd-perfmod/PDPerfPlugin.h` and no AFW code.
- **UEVR master:** `/home/claude/ext/uevr_pd` (= tag UEVR_AFW_v1.0-beta.6, 74b76bc). No AFW sources are on master. AFW lives only on the `AFW` branch.
- Remote listing: PureDark/UEVR has branches `AFW`, `Joey-Merged` and `master`, and tags `UEVR_AFW_v1.0-beta.1` to `beta.6`. PureDark/REFramework also has a `pd-upscaler` branch.

---

## 1. The idea in one paragraph

The game runs at the full headset rate, for example 90 fps. Each engine frame renders **one** eye at full quality, and the eyes alternate L, R, L, R. On every present, the plugin builds the eye that was not rendered and submits **both** eyes to OpenXR, with one `xrEndFrame` per engine frame.

The missing eye is synthesised from two sources:
- **AlternateEyeWarping:** the eye rendered this frame, reprojected through depth from its own eye pose (src) to the other eye's pose for the *same* head pose (dest). This is a spatial, stereo reprojection.
- **PreviousFrameWarping:** the other eye's own native frame from one frame ago, warped forward in time using its stored depth and motion vectors.
- **CombinedWarping** (the default) merges the two [CODE: mode names, default; INF: what each mode does internally].

Each eye keeps its own temporal-upscaler history, either through two DLSS/FSR contexts or a per-eye UE view state. The upscaler's motion vectors are also corrected to point to the *same* eye's previous frame, which was rendered two engine frames earlier. This is the "DLSS wobble fix" [CODE].

Cost: about 500 MB of extra VRAM [REL]. Claimed speedup: about 60–80% [REL]. PureDark positions it as a replacement for ASW/SSW/Motion Smoothing that keeps the engine at full rate, so input stays current [REL].

---

## 2. How RE9 drives the plugin (REFramework fork, branch RE9AFW)

### 2.1 Plugin API [CODE] `dependencies/pd-afwmod/include/PDAFWPlugin.h`

- `InitDevice(DeviceParams{d3d12Device, d3d12Queue})` returns a `D3D12RendererAPI*`. This object provides helper blits, sharpening, `CorrectMotionVectors`, `ExtractUI`, VRS, foveated composite, and creation of the hidden-area-mesh vertex buffer.
- `InitFrameWarp({hmdW, hmdH, eyeFormat})` returns `EyeFrameBuffers`: **2 × {color, depth, motionVectors}** owned by the plugin.
- `EvaluateFrameWarp(FrameWarpEvaluateParams&)` takes:
  - the input framebuffer (color, depth, MV of the rendered eye);
  - Mode, EyeIndex, CameraData (dest/src/cam matrices), MVType, `InMotionScale`;
  - `IgnoreMotionThreshold`;
  - optional UI (`InUIColorAlpha`, `IsHudlessColor`, `InUIPos`/`InUIScale`, default UI quad at (0,0,-1));
  - `ClearBeforeWarping`, `Debug`, and foveated rect.
- `CameraDataMVCorrection` adds a "Prev" matrix set, used by `CorrectMotionVectors` with `CorrectMVType` = SwapCameraMotion / ExtractObjectMotion / ScaleObjectMotion.

### 2.2 Which eye is rendered each frame [CODE]

- Eye parity is `nEye = (m_render_frame_count % 2 == m_left_eye_interval) ? Left : Right`, and `nEyeOther` is the opposite (`src/mods/vr/D3D12Component.cpp:73-74`, `src/mods/VR.cpp:2993-2994`).
- In AFW, the game camera and HMD pose are updated **every** frame, not only on left-eye frames:
  - `update_hmd_state()` runs when `is_using_afw()` (`VR.cpp:3998-4000`).
  - `should_update_camera = is_left_eye() || is_using_afw() || ...` (`VR.cpp:4002`).
  - The engine never renders a second pass in AFW: `on_end_rendering` returns early (`VR.cpp:4093-4097`).
- The projection override gives the engine only the current eye's projection (`VR.cpp:282-294`).
- Max FPS is forced to 600 (`VR.cpp:2593-2600`).

### 2.3 Frame pacing [CODE]

- `on_wait_rendering` waits on `m_present_finished_event` (333 ms timeout) every frame in AFW (`VR.cpp:4204-4234`).
- `on_present` resets the event at the start (`VR.cpp:3073-3079`) and sets it at the end (`VR.cpp:3237-3245`).
- `on_pre_end_rendering` calls `synchronize_frame()` (xrWaitFrame) and `begin_frame()` every frame in AFW (`VR.cpp:4028-4036`).
- `D3D12Component::on_frame` calls `end_frame()` every frame: the condition `frame_count % 2 == right_interval || is_using_any_afw()` is true on every frame in AFW (`D3D12Component.cpp:442-471`).
- Result: one xrWaitFrame/xrBeginFrame/xrEndFrame per engine frame, two eye images per xrEndFrame, and one natively rendered eye per frame.

### 2.4 Camera matrices passed [CODE] `VR::update_camera_data`, `VR.cpp:2985-3030`

Called from `on_present` (`VR.cpp:3194`).

- `src`: what was rendered this frame, for this eye.
  - `srcViewToWorld = m_render_camera_matrix * eyes[nEye]`
  - `srcViewToClip = reverseZ(afw_projections[nEye])`
- `dest`: the other eye, at the **same** head pose and the same frame.
  - `destViewToWorld = m_render_camera_matrix * eyes[nEyeOther]`
  - `destViewToClip = reverseZ(afw_projections[nEyeOther])`
- `cam`: the original game camera **without** HMD rotation or position (`m_original_camera_matrix`), with src projection. The header says this is used so the UI stays attached to the original camera orientation.
- All the inverse matrices are filled as well.
- `afw_projections[i]` are the symmetric full-FOV OpenXR projections (`XrMatrix4x4f_CreateProjection(GRAPHICS_D3D, tanL, tanR, tanU, tanD, near, far)`, `runtimes/OpenXR.cpp:399`). They are built before an optional edge-extension that widens the *rendered* projection toward the other eye in foveated mode (`OpenXR.cpp:401-415`).
- `to_reverseZ` (`VR.cpp:2971-2981`) left-multiplies by a matrix giving z' = w − z. That turns a D3D [0,1] projection into a reverse-Z one, so **the plugin expects reverse-Z clip matrices**.
- Conventions:
  - View space is the OpenXR convention: right-handed, −Z forward, Y up, meters.
  - `eyes[i]` is the OpenXR eye pose relative to the head (`OpenXR.cpp:425-427`).
  - The UEVR integration converts UE coordinates into the same convention, (y, z, −x) / worldToMeters (`FFakeStereoRenderingHook.cpp:5136-5150`).

### 2.5 Inputs to `EvaluateFrameWarp` (non-foveated path) [CODE] `D3D12Component.cpp:141-180`

- `InEyeFrameBuffer.color`: the swapchain **backbuffer**, at the HMD eye size because the game window is resized to the HMD per-eye size (`VR.cpp:152-158`). If sharpening is on, the plugin first sharpens it into `eyeFrameBuffers[nEye].color` (`D3D12Component.cpp:176-179`).
- `InEyeFrameBuffer.depth`: the engine scene-layer depth-stencil (`depthTex[0]`, grabbed in `on_pre_end_rendering`, `VR.cpp:4040-4051`). This is the DLSS render-resolution depth.
- `InEyeFrameBuffer.motionVectors`: an R16G16_FLOAT copy of the **DLSS/FSR motion-vector input**, copied inside the hooked `NVSDK_NGX_D3D12_EvaluateFeature` / `ffxDispatch` (`VR.cpp:877-886`, `VR.cpp:960-971`).
- `InMotionScale = (colorW, colorH)` (`D3D12Component.cpp:159-160`). RE engine MVs are in UV units, and this scale converts them to output pixels.
  - RE4R uses `(W/2, −H/2)` instead, for NDC MVs with Y flipped (`refw_re4r/src/mods/vr/D3D12Component.cpp:240-241`).
  - UEVR uses NGX `MV_Scale × outputW / mvW` (`uevr_afw/src/mods/VR.cpp:81-85`).
  - So the convention is that MVs end up in **output-pixel units**, and depth and MVs may be at render resolution while color is at output resolution.
- `MotionVectorsType = is_fix_dlss() ? Normal : FromOtherEye` (`D3D12Component.cpp:158`).
  - With the wobble fix, engine MVs point to the same eye's previous image, two engine frames ago.
  - Without the fix, they point to the other eye's last image.
- `Mode = m_framewarp_mode` (default CombinedWarping), `EyeIndex = nEye`, `CameraData = &cameraData[nEye]`, `IgnoreMotionThreshold` (slider 1–100, default 2.5 px), `ClearBeforeWarping`, `Debug` (`D3D12Component.cpp:161-168`).
- `OutEyeFrameBuffer` is not set. The plugin writes into its own `eyeFrameBuffers[]`.
- In `setup()`, those plugin-owned color textures **are** the OpenVR/OpenXR source eye textures (`D3D12Component.cpp:660-692`). So after Evaluate, `eyeFrameBuffers[nEye].color` holds the native eye and `eyeFrameBuffers[nEyeOther].color` holds the warped eye. UEVR shows this explicitly (§3.3).
- The engine is not given the plugin's output depth or MVs. They are internal history for PreviousFrameWarping [INF, but strongly implied by `EyeFrameBuffers` holding depth and MV per eye].

### 2.6 UI [CODE]

- The RE engine draws UI into a separate overlay buffer. The mod captures it per scene layer in `on_pre_overlay_layer_draw` (`VR.cpp:474-485`).
- With "Enable Framewarp UI Fix" on (the default), the plugin is called with `InUIColorAlpha = uiBuffer[0]` and `IsHudlessColor = false` (`D3D12Component.cpp:171-174`). That tells the plugin the color already contains UI and that UI pixels must not be depth-reprojected. The plugin re-composites the UI into the warped eye as a quad using the `cam` matrices, which have no HMD motion. Defaults are `InUIPos=(0,0,-1)` and `InUIScale=(1,1)` (header comments).
- After use, the UI buffers are cleared every frame (`D3D12Component.cpp:277-291`). Beta.4 fixed "smearing UI" [REL], which fits this clear.
- A world-space prompt fix (`Gui_ui2010`) places that UI at the *current eye* camera position to avoid double vision (`VR.cpp:3686-3691`).
- "Fix Item Inspection" restricts projection overrides to the main cameras (`VR.cpp:279-281`).
- Release advice: untick "Allow Engine Overlay" if the menu appears doubled [REL].

### 2.7 The "DLSS wobble fix" (per-eye upscaler histories) [CODE]

Two changes together:

1. **Duplicate the upscaler instance.**
   - The `NVSDK_NGX_D3D12_CreateFeature` hook creates a **second** DLSS/RR feature with the same `InParameters` the first time one is created (`VR.cpp:820-835`). Release is mirrored (`VR.cpp:837-858`).
   - In `EvaluateFeature`, when the fix is on, the hook evaluates with handle[0] on left frames and handle[1] on right frames (`VR.cpp:890-905`).
   - The FSR3 `ffxCreateContext` / `ffxDispatch` hooks do the same (`VR.cpp:917-999`).
   - Each eye's DLSS therefore accumulates only its own eye's frames.
2. **Make the engine's motion vectors point to the same eye's history.**
   - In `on_scene_layer_update`, the mod overwrites `scene_info->old_view_projection_matrix` with `projection[eye] * old_view_matrix[eye]`. That is this eye's own previous view, from two frames ago (`VR.cpp:717-735`). It keeps `old_view_matrix[eye]` per eye (`VR.cpp:733-734`).
   - The engine's camera-motion MVs, which DLSS also consumes, become "curr eye curr frame → curr eye prev frame": MVType **Normal**.
   - Without the fix, TAA is effectively disabled by setting old VP = current VP (`VR.cpp:729-731`).
- Side effect [REL + INF]: a volumetrics artifact between the eyes. Engine-internal temporal effects such as volumetric fog keep a single history that now alternates eyes and is reprojected with mismatched matrices. Mitigations [REL]:
  - "Disable Volumetric Fog" (`VR.cpp:2150-2157`);
  - or turn the fix off and use DLAA.
- Release notes mention "Fix DLSS may cause extra jitter" [REL]. My explanation [INF]: each instance sees only every other jitter phase of the engine's sequence.

### 2.8 Foveated / Quad-views AFW (RE9 only, optional) [CODE]

- A duplicated camera renders a gaze-centred inset at `foveated_ratio` FOV, using the same pixel count as the low-resolution full-FOV pass.
- The inset color is captured with a "clear to red, alpha = eye" marker trick: a hooked `ClearRenderTargetView` copies the target out (`VR.cpp:574-626`, `VR.cpp:1002-1048`).
- It is composited onto the up-scaled full-FOV image with `FoveatedComposite` and tonemapping (`D3D12Component.cpp:181-235`).
- MVs are then corrected with `CorrectMotionVectors(ExtractObjectMotion)` using `cameraDataForMV` (src = current foveated, srcPrev = previous foveated, dest = src, which cancels camera motion). The warp is then run with `MVType = ObjectOnly` and `isFoveated` / `foveatedArea` (`D3D12Component.cpp:238-275`; matrices at `VR.cpp:3016-3029`).
- This is probably not needed for Ghost of Tsushima, but it shows **ExtractObjectMotion** (object-only MVs) as a first-class input.

### 2.9 OpenXR submission [CODE]

- Each frame, both plugin eye textures are copied into the two OpenXR swapchains (`D3D12Component.cpp:339-345`, `D3D12Component.cpp:363-369`). `end_frame` then submits one projection layer whose views use `stage_views[i].pose` / `.fov` from the latest `xrLocateViews` (`OpenXR.cpp:1534-1560`).
- The warped eye was built for the same head pose as the rendered eye, so both views carry the same timestamp's poses.
- RE9 submits no depth layer. UEVR-AFW also copies the plugin's **warped depth** for the synthesised eye into the depth swapchain (§3.3).

### 2.10 Settings and hotkeys [CODE `VR.hpp:670-702`, `VR.cpp:3040-3192`, UI at `VR.cpp:4790-4800`; REL]

- **Settings:**
  - Rendering Technique (Two Frame Sequential / AFW, default AFW)
  - Framewarp Mode (None / AlternateEye / PreviousFrame / Combined, default Combined)
  - Clear Before Framewarp (off)
  - Debug Framewarp
  - Enable Framewarp UI Fix (on)
  - Enable Sharpening (on, sharpness 0.6)
  - Fix Upscalers Wobbling (on)
  - Fix Item Inspection
  - Disable Volumetric Fog
  - Ignore Motion Threshold (2.5)
  - Foveated options
- **Numpad hotkeys:**
  - 1 / 2 / 3: debug toggles
  - 4: wobble fix
  - 5: foveated
  - 6: AFW debug view, which tints moving objects
  - 7: AFW ↔ Sequential
  - 8: force fixed foveated
  - 9: UI fix
  - `*`: sharpening
  - `+` / `−`: sharpness ±0.05
- **Release advice [REL]:**
  - Target 90 Hz rather than 72; you need about 45–50 fps before AFW.
  - Disable ASW/SSW/Motion Smoothing.
  - Turn off Hair Strands, which causes ghosted hair edges.
  - DLSS (or FSR with the FSR4 DLL) is required.
  - Beta.6 reduced first-person hand and gun artifacts.

---

## 3. UEVR-AFW branch (the generic Unreal version, newer API) [CODE]

### 3.1 Extra API compared with RE9

`dependencies/pd-afwmod/include/PDAFWPlugin.h` adds:
- `CorrectMVType::FixUEObjectMotion` with the parameters `InUEVelocityPrev`, `InDepthPrev`, `FixUEObjMotionRange` (default 3 m; the header comment says "breaks far trees, use 0.5 for first person") and `IgnoreMotionThreshold`.
- `FrameWarpEvaluateParams` gains `InUEVelocityBuffer` (for "fix moving object brightness flickering"), **`UseUINT64`**, and **`ShadingRate`** ("to reduce computation time for older GPU"; the UI exposes it only for CombinedWarping, `VR.cpp:3020-3022`).
- `CameraDataMVCorrection` gains `dest*Prev` matrices.

### 3.2 Finding the buffers without engine knowledge

This is directly reusable for a game like Ghost of Tsushima.

- **DLSS hook** (`VR.cpp:54-160`):
  - Grabs `Color`, `Depth`, `MotionVectors`, `Output`, `MV_Scale`, and the jitter offsets.
  - Computes `mvScale = MV_Scale × outputW / mvW`.
  - Copies depth into `depthDesc[nEye]` (per-eye copies) and MVs into `motionVectorsDesc[nEye]`.
  - If object-motion correction is enabled, it runs `CorrectMotionVectors(FixUEObjectMotion, ObjectMotionScale = 2.0)` **in place on the engine's MV texture before DLSS evaluates**, then copies the corrected MVs.
  - It waits 30 frames after a pause and 90 frames after a resolution change before running AFW (`VR.cpp:86-110`; `VR.hpp:516-527`).
- **`ResourceBarrier` hook** (`VR.cpp:172-268`):
  - Identifies the UE velocity buffer by its signature: R16G16B16A16_UNORM, at render size, transitioning RENDER_TARGET → NON_PIXEL_SHADER_RESOURCE.
  - Identifies the MV buffer in no-DLSS mode: R16G16_FLOAT, transitioning UAV → ALL_SHADER_RESOURCE.
- **`ClearDepthStencilView` hook** (`VR.cpp:279-320`): identifies scene depth from a stencil-only clear whose size ratio matches a typical screen-percentage (0.333, 0.5, 0.58, 0.666, 0.777, 1.0).
- **"Ghosting fix"**: UE's per-eye view-state swap in AFR (`FFakeStereoRenderingHook.cpp:3203-3220`). It gives each eye its own TAA/DLSS history, which is the UE equivalent of RE9's dual NGX handles. With it, MVType = Normal; otherwise FromOtherEye (`D3D12Component.cpp:539`).

### 3.3 Matrices and output

- **Matrices** (`VR.cpp:2476-2527`):
  - The `src` / `dest` view-to-world matrices come from UE's stereo-offset hook. That hook computes **both** the current eye's view and the other eye's view for the same head pose: other location = location + sep(this) − sep(other), with the other eye's rotation (`FFakeStereoRenderingHook.cpp:5090-5156`).
  - Projections are per eye (`FFakeStereoRenderingHook.cpp:5307-5318`).
  - `cameraDataForMV`: srcPrev = the same eye's last `src`; dest = the other eye's last `src`.
- **Output** (`D3D12Component.cpp:513-552`, submit at `595-610` / `715-735`):
  - The rendered eye is cropped into `eyeFrameBuffers[nEye].color`, and Evaluate is called.
  - The **backbuffer** goes to the rendered eye's swapchain.
  - `eyeFrameBuffers[nEyeOther].color` goes to the other eye's swapchain.
  - `eyeFrameBuffers[nEyeOther].depth` goes to the other eye's **depth swapchain**. So the plugin also produces a warped depth for the synthesised eye.
- **Settings** (`VR.hpp:1019-1050`): Use UINT64 (hidden), Clear Before Framewarp, Fix Object Motion Vector (on), Fix Object Motion Range (3), Ultra Responsive (disables UObjectHook lerp), Fix Moving Object Brightness Flickering, sharpening, Debug, Ignore Motion Threshold (0.1–100, default 2.5), Framewarp Mode, Shading Rate (1×1 to 4×4).

### 3.4 Older and related PureDark code

- **RE4R branch** (`refw_re4r`): AFW plus PureDark's TemporalUpscaler (`PDPerfPlugin.h`: DLSS/FSR2/XeSS behind ids). It creates **two upscaler ids, one per eye** (`TemporalUpscaler.cpp:680-702`), and MVType is Normal when that upscaler is active (`vr/D3D12Component.cpp:239`). This is the same per-eye-history principle without hooking NGX.
- **`pd-upscaler` branch:** only `PDPerfPlugin.h`, an upscaler wrapper (`InitUpscaler` / `EvaluateUpscaler` per id, jitter helpers). There is no warp code.

---

## 4. Reconstructed algorithm for an equivalent mode (per frame)

This section describes a design to build. It is not PureDark's code. [INF] marks the parts of the mapping to PureDark's modes that I inferred; the math is standard.

**Per-eye state, double-buffered by eye:**
- C_e: color, at output resolution.
- D_e: device depth, reverse-Z, render resolution is acceptable.
- M_e: MVs in pixels, current → previous.
- Camera matrices of that eye at its last native render: V_e (world→view), P_e (view→clip, reverse-Z).
- Optionally, an object-motion texture O_e.

Total cost is about 2 × (RGBA8/10 + D32 + RG16F) at the HMD resolution, plus temporaries. That is consistent with "≈500 MB".

**Frame n, rendering eye a (b = the other eye):**

1. **Before rendering.**
   - xrWaitFrame, xrBeginFrame, xrLocateViews, giving the head pose H and eye offsets E_a, E_b.
   - Drive the game camera with H·E_a and P_a. Prepare H·E_b and P_b for the warp only.
   - Set the engine's "previous view-projection" to eye a's own VP from frame n−2. If that is not possible, correct the MVs afterwards (step 3).
2. **Upscaler.**
   - Hook DLSS/FSR/XeSS evaluate, and route to instance[a]. Create instance[b] as a clone at creation time.
   - Snapshot depth, MVs and MV scale from the evaluate parameters. These are render resolution and jittered; jitter is sub-pixel and can be ignored for warping.
3. **MV correction**, only if you cannot override the engine's previous VP.
   For each pixel with UV u and depth d:
   - X = reconstruct(u, d) with the current inverse VP.
   - Camera-only MV: m_cam(prevVP) = project(prevVP, X) − u.
   - Object part: m_obj = m_engine − m_cam(enginePrevVP).
   - **SwapCameraMotion:** m' = m_obj + m_cam(sameEyePrevVP). This is what DLSS[a] needs.
   - **ScaleObjectMotion:** m' = m_cam(sameEyePrevVP) + k·m_obj. Use k = 2 when the engine's object motion covers one frame but the history is two frames old. UEVR uses ObjectMotionScale = 2.0. UEVR's FixUEObjectMotion additionally uses the other eye's previous velocity and depth, probably to obtain the missing middle-frame motion instead of plain doubling [INF], and it is range-limited to near objects.
   - Write the result into the engine's MV texture **before** the upscaler reads it. UEVR does this in place.
4. **Spatial warp (AlternateEyeWarping): rendered eye a → eye b, same time.**
   - For each source pixel u_a with depth d:
     - ndc = (2u − 1, 1 − 2v, d, 1)
     - X_view = srcClipToView · ndc; divide by w
     - X_world = srcViewToWorld · X_view
     - clip_b = destViewToClip · destWorldToView · X_world
     - u_b = ((clip_b.x / clip_b.w)·0.5 + 0.5, 0.5 − (clip_b.y / clip_b.w)·0.5)
     - d_b = clip_b.z / clip_b.w
   - The shift is almost purely horizontal (the IPD baseline). Parallax in pixels ≈ f_px · IPD / z, plus any asymmetric-FOV term, which the full matrices handle.
   - Implementation choices:
     - **Forward splat** (scatter). Pack (reverse-Z depth in the high 32 bits, source pixel index or color in the low 32 bits) into a 64-bit value and `InterlockedMax`, so the nearest surface wins. Then a resolve pass gathers color from the winning source index. Splat a 2×1 or 2×2 footprint, or fill single-pixel cracks in the resolve. The hidden "UseUINT64" toggle in UEVR-AFW strongly suggests PureDark has a 64-bit-atomic splat path [INF].
     - Or **backward search**. Because the warp is a 1D horizontal shift, for each destination pixel search along the row in the source for the x whose warped position lands on the destination pixel. Use fixed-point iteration: x_{k+1} = x_dst − disparity(x_k), seeded toward the foreground, 3–4 iterations (Bowles et al. 2012). Or march the row with a depth test.
   - **Disocclusions** are the destination pixels with no source. For left→right they appear on the right side of foreground objects, and vice versa. They also appear at the outer screen edge of the destination eye. Mark them invalid (alpha = 0 or depth = 0).
5. **Temporal warp (PreviousFrameWarping): eye b's own native frame from n−1 → now.**
   - For each pixel of C_b, D_b, M_b:
     - X = reconstruct with eye b's matrices at n−1.
     - Object displacement: from M_b, take the object-only part (step 3), convert it to world space or treat it as a screen-space delta, and **negate and scale** it to extrapolate one frame forward. With MVType Normal (history two frames old) the scale is ½ per frame; with FromOtherEye, strip the camera term first.
     - Pixels with |m_obj| below `IgnoreMotionThreshold` (2.5 px) are treated as static, which suppresses noise from imperfect camera-motion removal.
     - Then project with the current dest matrices (H·E_b, P_b).
   - This source has the correct per-eye viewpoint and view-dependent shading, and it has **no stereo disocclusions**. It is one frame stale, so moving objects can be wrong, and it has its own temporal disocclusions.
6. **Combine (CombinedWarping)** [INF, modelled on published work]. Per destination pixel:
   - If both candidates are valid and their depths agree within a tolerance: prefer the spatial one for "moving" pixels (|m_obj| > threshold, which is what the debug tint marks) and the temporal one, or a blend, for static pixels.
   - If only one is valid, take it.
   - If neither is valid: fill holes from a depth-aware pyramid, using the background (farther) neighbours only. Alternatively, keep the old content of the output buffer, which is the eye's last native frame. That is what `ClearBeforeWarping = false` allows.
   - The per-pixel cost of this pass is why UEVR exposes a VRS-like shading rate for Combined mode.
7. **UI.** Never depth-warp UI. Either:
   - feed the hudless color plus a separate UI RGBA, and composite the UI into **both** eyes as a head-locked or camera-locked quad (PureDark's `cam` matrices, quad at z = −1); or
   - submit the UI as an OpenXR quad layer, which is simplest.
   If you only have the color with UI baked in, extract UI = final − hudless (`ExtractUI` exists in the API).
8. **Submit.**
   - Eye a: its native image. Eye b: the warped image. Optionally warped depth via `XR_KHR_composition_layer_depth`.
   - Both views use the poses from this frame's `xrLocateViews`. Call one xrEndFrame.
   - Store C_b (warped) **only as the output**. Keep the per-eye native history (C_a, D_a, M_a, V_a, P_a) for the next frame's temporal source.

---

## 5. Known artifacts and mitigations

| Artifact | Cause | Mitigation |
|---|---|---|
| DLSS "wobble" / shimmer between eyes | One upscaler history alternating between eyes, so its MVs carry stereo parallax | Two upscaler instances plus same-eye-previous MVs [CODE RE9/UEVR/RE4R] |
| Extra jitter with the wobble fix [REL] | Each eye gets every other jitter phase [INF] | Use an odd phase count or a per-eye jitter sequence if you control jitter; or DLAA |
| Volumetric fog differs between eyes [REL] | The engine's own temporal volumetrics history is single and alternates eyes | Disable volumetric fog, give the volumetrics per-eye history, or accept it |
| Ghosted hair edges [REL] | Hair strands / alpha not in depth or MVs | Disable hair strands, or mask translucent pixels and prefer the spatial source there |
| First-person hands and guns smear [REL beta.6] | Large object motion relative to camera; near-plane parallax | Strong object-motion handling, prefer the spatial source for near or moving pixels, IgnoreMotionThreshold |
| Double or smeared UI [REL] | UI reprojected with scene depth | Hudless color plus a separate UI layer; clear the UI buffer every frame |
| Disocclusion holes at object edges and screen borders | No source data | Temporal source from the other eye, depth-aware background fill, keep stale output (no clear) |
| Specular / reflections inconsistent between eyes | Spatial reprojection is Lambertian | Prefer the temporal (native per-eye) source for static pixels |
| Transparent and particle effects | No depth or MV | Treat as zero-depth or far, or composite after the warp |
| Far foliage (WPO) noise in object motion | Velocity noisy at distance | Range-limit object-motion fix (UEVR `FixUEObjMotionRange`, 3 m; 0.5 m for first person) |
| Resolution change or pause | Stale or mismatched buffers | Skip AFW for about 90 frames after a resolution or mode change and for 30 frames after a pause [CODE UEVR] |
| VRAM | About 500 MB of per-eye history [REL] | Half-res depth and MVs; RG16F MVs |
| Runtime ASW/SSW | Halves engine fps and defeats AFW [REL] | Tell users to disable it |

---

## 6. Sources

**PureDark code (read for this report):**
- https://github.com/PureDark/REFramework, branches RE9AFW / RE4RAFW / RE4AFW_CPPVRMod / pd-upscaler, tags RE9_AFW_v1.0-beta.1–6 and PRAGMATA_AFW_v1.0-beta.1
- https://github.com/PureDark/UEVR, branch **AFW** (generic Unreal AFW), tags UEVR_AFW_v1.0-beta.1–6

**PureDark release notes** (mirrors of the GitHub release pages):
- https://newreleases.io/project/github/PureDark/REFramework/release/RE9_AFW_v1.0-beta.1
- https://newreleases.io/project/github/PureDark/REFramework/release/RE9_AFW_v1.0-beta.2
- https://newreleases.io/project/github/PureDark/REFramework/release/RE9_AFW_v1.0-beta.3
- https://newreleases.io/project/github/PureDark/REFramework/release/RE9_AFW_v1.0-beta.4
- https://newreleases.io/project/github/PureDark/REFramework/release/RE9_AFW_v1.0-beta.6

**Community pages** (no technical detail found):
- RE9VR Nexus page: https://www.nexusmods.com/residentevilrequiem/mods/1017
- r/virtualreality snapshot: https://reddit.sentinel-team.org/posts/1tn2wpd/snapshots/2026-05-25T22%3A09%3A32.191255Z

**Closest published analogue** (alternate one eye per frame, synthesise the other eye from the other eye's current frame plus the same eye's previous frame):
- Yang, Zhuge, Ji, Zhu, Jin, "Accelerating Stereo Rendering via Image Warping and Spatio-Temporal Supersampling": https://mob-fgsr.github.io/VRPage
- Its code snapshot was cloned to `/home/claude/ext/mobfgsr_vr`. `multiplex.frag` does a per-pixel depth-checked choice between the "previous same-eye via MV" and "other-eye via projection vector" candidates, with a luminance and motion-magnitude tie-break. `Dilate.comp` does a 3×3 nearest-depth dilation. `filter.comp` and `hole_filling.frag` do a depth-aware pyramid hole fill. This variant assumes the target eye's depth is available.

**Stereo and image warping:**
- Schollmeyer, Schneegans, Beck, Steed, Froehlich, "Efficient Hybrid Image Warping for High Frame-Rate Stereoscopic Rendering", IEEE TVCG 23(4), 2017 (IEEE VR 2017). https://www.uni-weimar.de/de/medien/professuren/medieninformatik/vr/research/real-time-rendering/3d-image-warping-and-multi-frame-rate-rendering-techniques/efficient-hybrid-image-warping-for-stereoscopic-rendering
  - Preprint: https://www.uni-weimar.de/fileadmin/user/fak/medien/professuren/Virtual_Reality/documents/publications/2017_IEEE_TVCG_Efficient_Image_Warping_Preprint.pdf
  - DOI: https://doi.org/10.1109/TVCG.2017.2657078
  - Content: adaptive grid proxy, low-pass hole filling, A-buffer transparency.
- Bauhaus-Uni Weimar multi-frame-rate and image-warping project index (Smit, Springer, Kurz et al., 2007–2010): https://www.uni-weimar.de/de/medien/professuren/medieninformatik/vr/research/real-time-rendering/3d-image-warping-and-multi-frame-rate-rendering-techniques/
  - Smit et al. 2009 PDF: https://www.uni-weimar.de/fileadmin/user/fak/medien/professuren/Virtual_Reality/documents/publications/2009_imwarp_cag.pdf
- Wißmann, Misiak, Fuhrmann, Latoschik, "Accelerated Stereo Rendering with Hybrid Reprojection-Based Rasterization and Adaptive Ray-Tracing", IEEE VR 2020: https://downloads.hci.informatik.uni-wuerzburg.de/2020-ieeevr-stereo-rendering-preprint.pdf
  - Content: forward grid warp with the matrix invVP_left·VP_right; tessellation driven by a parallax-angle threshold; Sobel depth-gradient discard; DXR hole fill; right eye in under 1 ms at HD.
- Bowles et al., "Iterative Image Warping", EG 2012: https://la.disneyresearch.com/wp-content/uploads/Iterative-Image-Warping-Paper.pdf
  - Content: fixed-point-iteration backward warp for stereo and temporal use; 0.85 ms on PS3, under 0.2 ms on GTX 580.
- Didyk et al., "Adaptive Image-space Stereo View Synthesis", VMV 2010: https://resources.mpi-inf.mpg.de/AdaptiveStereoViewSynthesis
- Mark, McMillan, Bishop, "Post-Rendering 3D Warping", I3D 1997: https://www.cs.unc.edu/~ibr/pubs.html
- Yang, Tse, Sander, Lawrence, Nehab, Hoppe, Wilkins, "Image-based Bidirectional Scene Reprojection", SIGGRAPH Asia 2011: https://hhoppe.com/proj/bireproj/
- Nehab et al., "Accelerating Real-Time Shading with Reverse Reprojection Caching", GH 2007: https://gfx.cs.princeton.edu/pubs/Nehab_2007_ARS/NehEtAl07.pdf
- Meta, "Stereo Shading Reprojection" (backward right-from-left with a depth-match mask and conservative 3-tap min depth): https://developers.meta.com/horizon/blog/introducing-stereo-shading-reprojection-for-unity/
- Stereo-by-reprojection discussion, Crytek-era S3D (background-repeat hole fill, ghosting at near edges): https://forum.beyond3d.com/threads/stereoscopic-3d-using-reprojection.51601/

**Runtime-side frame synthesis (inputs and conventions to mirror):**
- `XR_FB_space_warp` / `XrCompositionLayerSpaceWarpInfoFB`:
  - https://registry.khronos.org/OpenXR/specs/1.1/man/html/XR_FB_space_warp.html
  - https://registry.khronos.org/OpenXR/specs/1.1/man/html/XrCompositionLayerSpaceWarpInfoFB.html
  - Content: MV = CurrNDC − PrevNDC in RGB16F; depth with near/far in meters, reverse when near > far; `appSpaceDeltaPose`.
- `XR_EXT_frame_synthesis`, the cross-vendor successor (adds MV scale/offset, a 2D-MV flag and a relaxed-frame-interval flag): https://developer.android.com/develop/xr/openxr/extensions/XR_EXT_frame_synthesis
- Meta Application SpaceWarp guide (opaque-only MV pass, background MV derived by the runtime, reduced-resolution MV/depth): https://developers.meta.com/horizon/documentation/native/android/mobile-asw/
- Meta, "Introducing Application SpaceWarp": https://developer.oculus.com/blog/introducing-application-spacewarp
- Oculus ASW and ASW 2.0 (depth-aided positional timewarp):
  - https://developer.oculus.com/blog/asynchronous-spacewarp
  - https://developers.meta.com/horizon/blog/developer-guide-to-asw-20/
- AMD FidelityFX Frame Interpolation: https://gpuopen.com/manuals/fidelityfx_sdk/techniques/frame-interpolation/
  - Pass list: estimate interpolated depth, game-MV field, inpainting pyramid, disocclusion mask, inpainting. A practical reference for forward-scatter plus pyramid inpainting.
- Schütz et al., compute-shader point rasterization with 64-bit atomics (pattern for depth+payload `InterlockedMax` splatting):
  - https://arxiv.org/pdf/2104.07526
  - https://github.com/m-schuetz/compute_rasterizer

---

## 7. Practical notes for a D3D12 + OpenXR Ghost of Tsushima mod [INF]

- Hook the upscaler (NGX `CreateFeature` / `EvaluateFeature`, FFX `ffxCreateContext` / `ffxDispatch`, or XeSS) exactly as RE9 and UEVR do. Clone the feature on creation and choose the handle by eye parity. Snapshot depth and MVs from the evaluate parameters. These give a stable, engine-agnostic source of depth, MVs and MV scale.
- If you cannot override the engine's previous view-projection per eye, correct the MVs in a compute pass before the upscaler reads them. Use SwapCameraMotion: subtract the camera MV computed with the engine's previous VP, which is the other eye's VP, and add the camera MV computed with this eye's VP from n−2.
- Verify the depth convention (reverse-Z or not), the MV sign and units, and the Y direction against a debug view. PureDark's `InMotionScale` differs per game: (W, H) for RE9, (W/2, −H/2) for RE4R, and NGX-derived for UEVR.
- Build all warp matrices in one consistent right-handed, −Z-forward, meters space from the OpenXR eye poses, as PureDark does. Drive both src and dest from the same `xrLocateViews` result for that frame.
- Start with AlternateEyeWarping only, using a forward splat with 64-bit atomics and background-only hole fill. Then add the other eye's previous native frame as the temporal source (Combined). Last, add object-motion extrapolation with a pixel threshold.
- Keep UI out of the warp. Use an OpenXR quad layer or composite into both eyes.
