# AFW (Alternate Frame Warping) — code-review reference

Scope: PureDark's UEVR fork (branch `AFW`, local clone `/home/claude/puredark/uevr`, single squashed commit `fc8de10`) and ClarkCheekyKent's ACR fork (`/home/claude/clarkcheekykent/uevr-acr-afw`, commit `7cf7bd2`). I diffed both against `praydog/UEVR master` and against each other to isolate the AFW glue. The PureDark clone also carries unrelated "DumperMode"/embedded-RenderDoc additions (`src/DumperMode.hpp`, `src/render/RenderDoc*.cpp`, `cmake/RenderDocFull.cmake`); they are not part of AFW and are ignored below.

The warp itself is a closed DLL, `PDAFWPlugin.dll`, delay-loaded (`cmake.toml:285`), with a dummy stand-in at `dependencies/pd-afwmod/dummy/PDAFWPlugin.cpp`. The ACR fork, however, ships DXIL listings of five of the DLL's compute shaders (dumped from PSO creation), so the core splat/resolve algorithm *is* recoverable; section 3 below is from those.

---

## 1. The closed warp's interface (`dependencies/pd-afwmod/include/PDAFWPlugin.h`)

### 1.1 Exports (`:344-346`)
| Export | Purpose |
|---|---|
| `D3D12RendererAPI* InitDevice(DeviceParams)` | takes `ID3D12Device*`, `ID3D12CommandQueue*` (D3D11/DXGI fields exist but glue only fills D3D12, `VR.cpp:401-404`). Returns a vtable of helper passes. |
| `EyeFrameBuffers InitFrameWarp(FrameWarpInitParams)` | allocates two `FrameBufferDesc{color, depth, motionVectors}` at `hmdWidth x hmdHeight`, `eyeFormat` (default `R8G8B8A8_UNORM`) and `backbufferFormat` (default `R10G10B10A2_UNORM`). Glue calls it with `{hmd_w, hmd_h, backbuffer_desc.Format}` (positional, so **eyeFormat = game backbuffer format, backbufferFormat left at default**) whenever HMD size/format changes (`D3D12Component.cpp:1392-1402`). |
| `void EvaluateFrameWarp(FrameWarpEvaluateParams&)` | the warp. |

### 1.2 `FrameWarpEvaluateParams` (`:283-306`) — every input/option
| Field | Meaning / glue value |
|---|---|
| `InCmdList` | optional external cmd list (glue passes its own, `D3D12Component.cpp:535`) |
| `InEyeFrameBuffer` (required, PS-SRV state) | `{color, depth, motionVectors}` of the eye rendered this frame: colour = crop of left half of double-wide backbuffer into `eyeFrameBuffers[nEye].color` (HMD res, backbuffer format), depth = `depthDesc[nEye]` copy of the DLSS depth input (render res, game depth format), MV = `motionVectorsDesc[nEye]` `R16G16_FLOAT` at depth res (`D3D12Component.cpp:483-509, 516-533`) |
| `OutEyeFrameBuffer` | documented as "returns reprojected result, one of the InitFrameWarp buffers" — glue never reads it; it uses `eyeFrameBuffers[nEyeOther]` as the synthesized eye (`:603, 637, 733, 760`) |
| `InUIColorAlpha`, `InUIScale[2]`, `InUIPos[3]` | optional UI texture to composite head-stabilised via the `cam*` matrices. **Glue passes NULL** (`:537`) |
| `InMotionScale[2]` | MV → pixel scale, `vr->mvScale` (`:540`) |
| `Mode` | `None / AlternateEyeWarping / PreviousFrameWarping / CombinedWarping`; default `CombinedWarping` (`VR.hpp:1029-1037`) |
| `EyeIndex` | which eye was rendered (`frame_count % 2 == m_left_eye_interval ? Left : Right`, `:459`) |
| `CameraData*` (required) | 12 `glm::mat4` (see 1.3) |
| `ClearBeforeWarping` | `AFW_ClearBeforeFramewarp` (default false) |
| `IgnoreMotionThreshold` | `AFW_IgnoreMotionThreshold` 0.1–100, default **2.5** (`VR.hpp:1028`) |
| `IsHudlessColor` | glue: `true` (`:538`) |
| `MotionVectorsType` | `Normal` (curr eye curr → curr eye last), `FromOtherEye` (curr eye curr → other eye last), `ObjectOnly`. Glue: `Normal` if Ghosting Fix on, else `FromOtherEye` (`:539`) |
| `Debug` | `AFW_FramewarpDebug` (also Numpad6 toggle, `VR.cpp:2657`) |
| `IsFoveated`, `FoveatedArea` | not set by glue |
| `InUEVelocityBuffer` | UE velocity copy `rawVelocityDesc[nEye]`, only when GhostingFix && FixObjectMotionVector && FixMovingObjectBrightnessFlickering (`:548-549`) |
| `UseUINT64` | `AFW_UseUINT64` default false, UI entry commented out (`VR.cpp:3024`); selects the SM6.6 64-bit-atomic splat (shader 47) |
| `ShadingRate` | `AFW_ShadingRate` 1x1…4x4, default 1x1; only shown for CombinedWarping (`VR.cpp:3020-3022`) |
| `Reserved[12]` | — |

### 1.3 `CameraData` (`:90-104`) and `CameraDataMVCorrection` (`:109-127`)
`dest*` = eye being synthesised, `src*` = eye rendered this frame; each as WorldToView/ViewToWorld/ViewToClip/ClipToView. `cam*` = original (non-HMD) camera for UI stabilisation — glue sets identity ("not used", `VR.cpp:2504-2520`). The MV-correction struct adds `*Prev` for both: src = current eye now, srcPrev = current eye last frame, dest = other eye last frame, destPrev = other eye two frames ago (`VR.cpp:2486-2499`).

Matrix construction (`VR.cpp:2476-2527`): view-inverse matrices come from the stereo hook, projection from the runtime with sign flips and `[3][2] *= -1/world_to_meters` (`FFakeStereoRenderingHook.cpp:5301-5318`) → **linear depth in metres**; then `to_reverseZ()` (`VR.cpp:2465-2474`). A 3-deep ring `render_view_inv_matrix[eye][0..2]` plus `offset = clamp(last_matrix_frame - frame, 0, 2)/2` compensates game-thread/present pipelining (`:2501-2507`). DLSS jitter offsets are read (`VR.cpp:69-70`) but **never applied** (commented out `:2511-2514`).

### 1.4 `CorrectMotionVectorsParams` (`:152-165`)
`InMotionVectors`, `InDepth`, `CameraData` (MV-correction struct), `InMotionScale[2]`, `CorrectMVType ∈ {SwapCameraMotion, ExtractObjectMotion, ScaleObjectMotion, FixUEObjectMotion}`, `ObjectMotionScale` (default 1), `InUEVelocityPrev`, `InDepthPrev`, `FixUEObjMotionRange` (default 3.0 m, header comment: "or it will break the far away trees… for first person view this is preferred to be 0.5"), `IgnoreMotionThreshold` 2.5.

### 1.5 Other `D3D12RendererAPI` passes (`:308-342`)
`Blit`(with `BlendType NoBlend/OneMinusSrcAlpha/PremulAlpha`), `Copy`, `Crop`, `Sharpen(sharpness)`, `Tonemap(TonemapParams{gamma, lower, upper, convertToLimit})`, `ExtractUI(extracted, hudless, finalWithUI)`, `FoveatedComposite`, `Blur`, `ApplyHiddenAreaMesh(depth, viewport, vertexBuffer)`, `GenerateVRSImage(VRSParams)`/`GetVRSInfo`/`ShowVRSOverlay`. Glue uses only: `BeginCommandList/EndCommandList`, `Copy`, `Crop`, `Sharpen`, `Blit`, `CreateTexture`, `SetupTextureDesc`, `CorrectMotionVectors`. Unused but telling: `ExtractUI`, `ApplyHiddenAreaMesh`, foveation and VRS exist in the DLL.

### 1.6 The warp's constant buffer (recovered from DXIL, `cockpit_shaders/42-native.ll:36-100`, 2440 bytes)
36 column-major `float4x4`: `_Dest{WorldToView,ViewToWorld,ViewToClip,ClipToView,WorldToClip,ClipToWorld}` (0–383), `_Src*` (384–767), `_Src*Prev` (768–1151), `_Dest*Prev` (1152–1535), `_UIEye*` (1536–1919), `_Cam*` (1920–2303); then `_UIQuadPosViewSpace` f4, `_UIScale` f2, `_MotionScale` f4, `_RenderSizes` f4 (xy size, zw 1/size), `_FoveatedArea` f4, `_AspectRatio`, `_IgnoreMotionThreshold`, `_EyeIndex`, `_SkipUIElements`, `_UseMotionVectors`, `_UseEyeMask`, `_IsPreviousFrame`, `_MotionVectorsType`, `_Debug`, `_IsFoveated`, `_IsMoving`, `_IsRotating`, `_ShadingRate` (uint), `_IsUsingUEVelocity`. All shaders are `cs` 16x16x1, dxc 1.8.2502.11; 42/50/51/52 are SM 6.1, 47 is SM 6.6 (64-bit typed atomics).

---

## 2. Engine-side glue (PureDark fork) — what it does and which artifact each piece addresses

### 2.1 Mode plumbing
- New `RenderingMethod::ALTERNATE_FRAMEWARP = 3`, **default** (`VR.hpp:129, 996`). `is_using_afr()` includes AFW (`:506-511`); `is_using_afw()` additionally requires `afw_since_inject_frame_count >= 90`, both skip counters == 0, DX12, not 2D-screen (`:520-523`). During those windows `is_using_synchronized_afr()` returns true (`:513-518`) so the engine runs plain synchronized AFR as a fallback. DX11 → "fallback to AFR" message (`VR.cpp:3052`).
- **Warm-up / skip windows (artifact: garbage/incoherent history on startup, mode switch, resolution change):** 90 frames after inject; 90 frames after toggling AFW or 2D-screen (`VR.cpp:2773-2781`); 90 frames whenever the DLSS depth input changes size (`VR.cpp:89-93`). Buffer copies also wait 30 frames after any frame where HMD was inactive or MV/depth were missing (`lastPausedFrame`, `VR.cpp:103-109`) — pausing/menus.

### 2.2 Capturing depth / MVs / velocity
- **DLSS path** (`hk_NVSDK_NGX_D3D12_EvaluateFeature`, `VR.cpp:54-168`): hooks `nvngx.dll`/`_nvngx.dll` or OptiScaler's `dxgi.dll`/`winmm.dll` (`:434-478`); ignores non-SR/RR features (`:37-39`). Reads `Color/Depth/MotionVectors/Output/MV.Scale.X/Y/Jitter.Offset.X/Y`; `mvScale = ngxScale * output/mv size` (`:84-85`); `renderSize` = depth size. Copies depth into `depthDesc[nEye]`, binds the DLSS MV texture as `rawMVDesc[nEye]`, copies MV to `motionVectorsDesc[nEye]` (`:110-144`). Occurs *before* calling the real `EvaluateFeature`.
- **No-DLSS path:** `ClearDepthStencilView` hook catches stencil-only clears of a depth target whose aspect matches the final size at ratios 0.333/0.5/0.58/0.666/0.777/1.0 (`:293-301`; note the `||` precedence bug: the 0.777 and 1.0 tests bypass the aspect-equality check). `ResourceBarrier` hook (`:172-267`) catches `R16G16_FLOAT` UAV→ALL_SRV at render size as MVs (`mvScale = finalSize`, i.e. UV-space MVs, `:207-216`) and `R16G16B16A16_UNORM` RT→NON_PIXEL_SRV as the **UE velocity buffer**, copied into a UAV-capable `rawVelocityDesc[nEye]` (`:230-248`). Thread filtering: only RHI thread unless an RHI-submission thread was seen in the last 100 frames (`:225-229`).
- `SceneDepthZ` from the RT pool is a fallback for `rawDepthTex` (`D3D12Component.cpp:450-455`).

### 2.3 Per-eye scene view state ("Ghosting Fix", default **on** in this fork vs off upstream, `VR.hpp:1101`)
Upstream UEVR already swaps `FSceneViewState` for AFR so each eye has its own TAA/temporal history. PureDark makes the pairing sticky: `GhostingFixPair{eye_state[2], last_seen_frame}` (`FFakeStereoRenderingHook.hpp:450-454`); on `true_index==1` it forces `eSSP_PRIMARY` and substitutes the partner state, re-pairing only if the primary state changes or hasn't been seen for 90 frames (`FFakeStereoRenderingHook.cpp:3203-3226`). `GetDesiredNumberOfViews` returns 2 until both states are known (`:5482-5491`). Artifact addressed: TAA/DLSS ghosting from mixing the two eyes' histories.

### 2.4 Motion-vector correction `FixUEObjectMotion` (artifact: ghost/double image of moving objects, "fix only needed when ghosting fix is enabled", `VR.cpp:3044`)
With per-eye view states the *camera* part of UE velocity spans 2 frames but per-primitive previous transforms are scene-global (1 frame). `VR.cpp:119-139`: `CorrectMVType=FixUEObjectMotion`, **`ObjectMotionScale = 2.0`**, `FixUEObjMotionRange = AFW_FixObjectMotionRange` (0–10, default **3.0 m**, `VR.hpp:1022`), threshold 2.5, inputs = current eye velocity+depth, other eye's velocity+depth as "prev". Output is written **into the DLSS MV texture itself** (`rawMVDesc[nEye]`) before DLSS runs, then copied to `motionVectorsDesc[nEye]` (`:137-138`) — so DLSS also consumes the doubled object motion. Requires velocity seen within 1 frame of a DLSS call (`:231`).

### 2.5 Pose/stereo per frame (artifact: wrong disparity / eye desync when each frame is a full stereo frame)
- `calculate_stereo_view_offset`: for AFW, does not restore the previous frame's rotation on odd frames (`:4831`), stores pre/post rotation every frame (`:4848, 5075`), runs roomscale/aim control-rotation updates every frame (`:5015, 5084`), and computes **both** this eye's and the other eye's view-inverse matrices at the same HMD pose (`:4958-4967`, `:5090-5155`, world→metres with axis swizzle `(y, z, -x)` at `:5139-5147`). Projection matrices for both eyes stored at `:5261-5262, 5270-5271, 5304-5318`.
- `update_hmd_state`: for AFR the even frame reuses the previous pose queue entry and `r.DefaultFeature.MotionBlur=0` is forced; AFW does not early-return so poses update every frame (`VR.cpp:1971-1991`).
- `UObjectHook`: motion-controller attachments tick every frame under AFW (`UObjectHook.cpp:572-588`); `AFW_UltraResponsive` disables attachment lerp (`:767, 787`).

### 2.6 Submission of both eyes (`D3D12Component.cpp:437-575`, `578-817`)
Each game frame: crop backbuffer left half → `eyeFrameBuffers[nEye].color` (optionally via `Crop` into the other buffer then `Sharpen` with `AFW_Sharpness` default 0.6, `:524-529`), fill `FrameWarpEvaluateParams`, `EvaluateFrameWarp` (`:552`). Then:
- **OpenVR:** left-eye frame → `Submit(Left, backbuffer)` and `Submit(Right, eyeFrameBuffers[other].color)` (`:613-662`); right-eye frame → `Submit(Left, eyeFrameBuffers[other].color)` and `Submit(Right, backbuffer)` (`:758-816`). Both with `Submit_TextureWithPose`.
- **OpenXR:** copies rendered eye + `scene_depth_tex` and the synthesized eye's colour **and depth** (`otherEyeFrameBuffer.depth`) into the AFR swapchains (`:596-607`, `:720-737`), so the depth layer is submitted for the synthesized eye too.
- Frame sync/present events fire every frame under AFW (`VR.cpp:2572, 2581, 2710, 2810`; `D3D12Component.cpp:819, 827`).
- Settings persisted in profiles: framewarp mode, fix-object-MV, range, ultra-responsive, flicker fix, sharpening, sharpness, shading rate (`VR.hpp:1246-1253`).

### 2.7 Misc
`DirectXTK.cpp:38-45` etc.: `render_srv_to_rtv` barrier now uses `src_state` as StateBefore (changed from `dst_state`). Debug numpad keys toggle framewarp mode/debug in `_DEBUG` (`VR.cpp:2532-2701`). Debug blit of the velocity buffer to the backbuffer when `mDebug3` (`D3D12Component.cpp:555-569`).

---

## 3. Warp algorithm recovered from DXIL (`uevr-acr-afw/src/mods/vr/cockpit_shaders/*.ll`)

Common conventions: thread = source pixel; `uv = (p+0.5)*_RenderSizes.zw`; `ndc = (2uv.x-1, 2(1-uv.y)-1)`; **linear depth = `_SrcViewToClip[3].z / (deviceZ + 1e-6)`** (UE reverse-Z, metres because of the glue's `-1/world_to_meters`); mask values: **0 = invalid/hidden, 1 = static, 10 = moving**.

### Shader 42 — moving-object mask (`42-native.ll:128-339`), out `_DestEyeMaskTex` (u3, R32_UINT)
1. `mv = _SrcMotionVectorsTex.SampleLevel(linear)`, `depth = _SrcDepthTex`.
2. `world = _SrcClipToWorld * (ndc, depth, 1)`.
3. Camera-only motion: project `world` with `_SrcWorldToClipPrev` (`_MotionVectorsType==Normal`) or `_DestWorldToClipPrev` (`FromOtherEye`); `camMotionUV = (ndcPrev - ndc) * 0.5`. If `ObjectOnly`, use `mv` raw (`:200-203`).
4. `objMotion = mv * _RenderSizes.zw * _MotionScale - (camX, -camY)` (`:281-286`).
5. Threshold ramp: if `linDepth < 0.5 m && thr < 10`: `thr = 10 - 4·linDepth²·(10 - thr)` (`:298-309`) — threshold relaxes to 10 at the camera; `thr` is in units of **1/2160** of the frame (`0x3F3E573AC…` = 4.6296e-4, `:315`).
6. Store **10** if `|objMotion.x|` or `|objMotion.y|` ≥ `thr/2160`, else **1** (`:330, 334`).

### Shader 47 — 64-bit depth-key splat, `UseUINT64` path (`47-native.ll:143-541`, SM 6.6)
1. If `_SkipUIElements` and `_UIColorAndAlphaTex.a > 0`: return (or mark `_OccludedMaskTex=1` in `_Debug`) (`:167-188`) — UI pixels are not reprojected.
2. If `_UseEyeMask` and mask ∈ {0, 10}: return (`:190-203`) — **moving pixels are not splatted**.
3. Source matrix: `_IsPreviousFrame ? _DestClipToWorldPrev : _SrcClipToWorld` (`:216-264`).
4. Near camera-locked path (`:305-430`): only when `_IsPreviousFrame` and (`_UseEyeMask==0` or mask==10) and `linDepth < 1.0 m`: ClipToWorld := `[R(_DestViewToWorldPrev) | t(_DestViewToWorld)] * _DestClipToViewPrev` — previous rotation, **current translation** (`:342-345` loads reg 7 = `_DestViewToWorld` column 3). Because of step 2 this branch is dead whenever the mask is enabled (reachable only with mask off).
5. `world → _DestWorldToClip`; `uvDest = (ndc+1)/2`, y flipped; `destDepth = max(z/w, 0)`; reject outside [0,1) (`:449-503`).
6. `destPixel = round_ne(uvDest * size - 0.5)` (point splat, no footprint) (`:506-513`).
7. Store 1 into `_CountTex2` (current-eye pass) or `_CountTex1` (previous-frame pass) (`:514-524`).
8. `key = asuint(destDepth) << 32 | (y << 16 | x & 0xFFFF)`; `InterlockedMax` (DXIL atomic op 7 = UMax) on `_ReprojectedDataPacked` (`:527-536`). Reverse-Z ⇒ nearest sample wins; low bits carry the winner's source coordinates.

### Shader 52 — fused 32-bit splat + colour (`52-native.ll`)
Same UI skip and mask==0/10 early-outs (`:168-210`), same near camera-locked branch (`:310-326`, 1.0 m), then `InterlockedMax(_DestDepthTex, asuint(destDepth))` (`:518`), count-tex mark, `DeviceMemoryBarrier` (`dx.op.barrier(…,10)`, `:533`), re-read depth; **if equal (bit-exact) this thread is the winner** (`:534-537`): optionally mark `_OccludedMaskTex[dest]=10` when `_UseMotionVectors` and `_MovingObjEyeMaskTex[src]==10` (`:546-556`), then write colour: if `_ShadingRate > 9` (i.e. not 1x1=9) store `(uv.x, uv.y, old.zw)` source coordinates for a later resolve, else copy `_SrcColorTex[src]` to `_DestColorTex[dest]` (`:560-579`). The barrier is not a cross-group sync, so the winner test is racy by design.

### Shader 51 — colour resolve, no velocity (`51-native.ll`)
Mask 0/10 early-outs (`:169-188`); same reprojection and near branch (`:282-298`, dead when mask on); **winner test = `_DestDepthTex[dest] == asuint(destDepth)`** (`:501-505`); optional `_OccludedMaskTex[dest]=10`; same shading-rate/colour write (`:515-534`).

### Shader 50 — colour resolve with UE velocity ("Fix Moving Object Brightness Flickering") (`50-native.ll`)
No early-out on mask. Same reprojection; near branch applies to mask==10 in the previous-frame pass (`:266-283`). Winner test as in 51 (`:476-480`). If `_UseMotionVectors` and `_MovingObjEyeMaskTex[src]==10` (`:483-491`):
- mark `_OccludedMaskTex[dest]=10`;
- decode UE velocity from `_SrcVelocityTex`: `v.xy = rg*4.008 - 2.004` (UE's `DecodeVelocityFromTexture` constants, `:500-503`); reconstruct a float from `(b*65535)<<16 | (a*65535 & 0xFFFE)` and use `prevDepth = depth - that` (`:504-513, 522`) — a PureDark repacking of BA (UE does not store this), presumably written by `CorrectMotionVectors` into the UAV copy;
- `uvPrev = uv - sign(v)·v²/4` (`:514-527`), `worldPrev = _SrcClipToWorldPrev * (ndcPrev, prevDepth, 1)`, project with `_DestWorldToClipPrev` → `uvDestPrev` (`:528-598`);
- colour from **`_BackupColorTex`** (the synthesised eye's own previous render) at `uvDestPrev` (`:612-624`), or store the coordinates when shading rate ≠ 1x1 (`:605-610`).
Otherwise static: copy `_SrcColorTex[src]` / store coordinates (`:627-647`). Net effect: moving objects in the synthesized eye take colour from that eye's own last frame instead of the other eye's current frame, suppressing per-eye brightness alternation.

### Pipeline structure inferred
`CombinedWarping` = a previous-frame pass (`_IsPreviousFrame=1`, source = dest eye's last frame, `_CountTex1`) and an alternate-eye pass (`_IsPreviousFrame=0`, `_CountTex2`) into one depth-keyed target; either the 64-bit single-splat (47 → 50/51) or the 32-bit fused (52) variant depending on `UseUINT64`. Hole fill / shading-rate upsample / UI composite shaders are not in the dump.

---

## 4. What the ACR fork adds (Art of Rally "cockpit fix") and why

### 4.1 Artifact
In a vehicle cockpit the near geometry moves with the camera (car-locked) but UE's velocity differs from camera-only motion, so shader 42 flags it **moving (10)**; shaders 47/51/52 then **skip** those pixels entirely in both passes, so the cockpit in the synthesized eye is left to holes/fill or to the velocity path → smearing, doubling, flicker. Additionally, with per-eye view states the car's primitive transform history is 1 frame while the camera history is 2 frames, so velocity for the car meshes is wrong (the x2 hack in 2.4 is a global approximation).

### 4.2 Shader substitution (`src/mods/vr/AFWCockpitFix.cpp`)
- Hooks `ID3D12Device::CreateComputePipelineState` (vtable slot 11, `:159-166`) and `ID3D12GraphicsCommandList::SetPipelineState` (slot 25, `:167-173`), installed around the plugin's `InitDevice` and first command list (`VR.cpp:405, 411` in the fork).
- On PSO creation, byte-compares the CS bytecode against `original42/47/50/51/52` and builds replacement PSOs (`:75-106`) — `CachedPSO` cleared (`:89`); creation result/object returned to the plugin unchanged (`:105`). Replacement happens only on the glue's command list inside an `EvaluationScope` around `EvaluateFrameWarp` (`D3D12Component.cpp:552-553` fork; `:174-185`).
- **`patched42`** (verified by disassembling the DXBC): the *only* change is the moving store `10 → 1` (so the mask never flags motion). Setting `AFW_DisableMovingMaskWithCarHistory` / "Allow moving-object history".
- **`history47/50/51/52-{0..4}`** (template `.ll` + 5 DXBC each, loaded from `AFWHistoryShaders.bin` with magic `AFWHRNG1`, 20 entries, `:33-50`): two edits each — (a) `icmp eq mask,10` → `icmp ne mask,0`, so the previous-frame "previous rotation + current translation" matrix applies to **all** valid near pixels, not only moving ones (`history47-template.ll:313`); (b) the translation is routed through `%compensatedN = fadd %currentN, 0.0` (strength fixed at 1.0, `:346-351`); (c) the depth cutoff constant `1.0` is replaced per variant with **0.5 / 1 / 2 / 5 / 10 m** (verified in `history47-0..4.dxbc`; default 2 m, `AFW_HistoryTranslationCutoff`, `AFWCockpitFix.hpp:7`, `cutoff_index` picks nearest). This models the cockpit as translating with the camera between frames (correct for car motion; README admits leaning parallax is reduced).
- Pairing rule (`:112-117`): history variants are used only if a depth writer (47 or 52) **and** a colour writer (50, 51 or 52) have replacements, so depth winner and colour reprojection use identical matrices (otherwise the bit-exact winner test fails). Counters exposed in the UI (`VR.cpp:3022-3049` fork).
- Defaults: on for the exact ACR build (PE timestamp `0x050dbf19`, image size `0x0c143000`, `:127-135`), opt-in elsewhere; profile keys `AFW_HistoryTranslationCutoff`, `AFW_NearHistoryTranslation`, `AFW_DisableMovingMaskWithCarHistory` (`VR.hpp:1021-1023` fork).

### 4.3 Native N-2 primitive transform repair (`AFWPrimitiveHistory.hpp`, `AFWPrimitiveHistoryPolicy.hpp`, `AFWCarObjects.hpp`)
- Inline-hooks `acr.exe+0x2c76340`, the UE getter with signature `(FScene*, FPrimitiveSceneInfo*, bool& volumetric, FMatrix& PreviousLocalToWorld, int32& captureIndex, bool& outputVelocity)` (= `GetPrimitiveUniformShaderParameters_RenderThread`), guarded by PE timestamp/size and three byte signatures (`:84-93`).
- For primitives whose component (`proxy+0x228`) is one of the player pawn's `MeshComponent`s under `AcknowledgedPawn`/`InternalMesh` (game-thread scan every 120 ticks, `:113-151`), it keeps per-primitive history keyed `{scene, info, proxy, id@info+0x10}` using scene frame `scene+0x4838` and `LocalToWorld@proxy+0xe0`, and **returns the N-2 transform** when continuity holds (`n == frame+1`, engine_previous == stored current, translation delta < 1000 units) (`Policy.hpp:19-37`); forces `outputVelocity=true` when it changed (`:70-72`). This makes the car's velocity span the same 2-frame interval as the per-eye camera history, so the x2 `FixUEObjectMotion` hack can stay off (README: Rally profile keeps "Fix Object Motion Vector" OFF, and needs `r.OneFrameThreadLag=0`).
- Active only when `is_hmd_active() && is_using_afw() && is_ghosting_fix_enabled()` (`VR.cpp:1780` fork). Status UI (`:152-159`).

### 4.4 Also in the fork (not AFW maths)
`ACRSingleViewFix*`: ten mid-hooks on native renderer callers that dereference a missing secondary view when UEVR renders one view, forcing their single-view branch (`ACRSingleViewCallerSites.hpp:13-26`, `ACRSingleViewFix.cpp:30-77`); skips legacy `ACR_AFWSingleViewCrashFix.dll`/`ACR_MonoCompatibility.dll` (`PluginLoader.cpp:1752-1758`). Upstream `has_value()` fix for the FRenderTarget gamma vtable index (`FFakeStereoRenderingHook.cpp:7437-7447`).

---

## 5. Transparents, particles, UI, fog, sky
- **UI:** the DLL can exclude UI from the splat (`_SkipUIElements` + `_UIColorAndAlphaTex.a > 0`, shaders 47/52) and re-composite it head-stabilised via `cam*`/`_UIEye*` matrices and `InUIPos/InUIScale`; `ExtractUI` exists to split HUD from hudless. **The glue disables all of it** (`InUIColorAlpha=NULL`, `IsHudlessColor=true`, cam matrices identity), relying on UEVR's own UI separation into an overlay/slate layer. Any HUD left in the backbuffer is depth-reprojected as scene geometry.
- **Transparents / particles / fog:** nothing specific in any recovered shader. They carry no depth (UE translucency doesn't write SceneDepth), so they are warped at the opaque depth behind them; where their MVs disagree with camera motion they are flagged moving (10) by shader 42 and excluded from the history/alternate splats (47/51/52) or routed through the velocity path (50). `IgnoreMotionThreshold` (2.5/2160 of the frame, relaxed to 10 under 0.5 m) is the only knob.
- **Sky / far:** device Z 0 → linear depth ≈ `near/1e-6` (never "near"); `destDepth = max(z/w,0)` → lowest splat priority. `FixUEObjMotionRange` exists precisely because the x2 object-motion fix "breaks far away trees" (header `:162`).
- **Motion blur** is force-disabled for all AFR modes (`VR.cpp:1986`); **HZB occlusion / instance culling** disables are skipped under AFR (`:1948`).

## 6. Review notes worth carrying into the rubric
- `FixUEObjectMotion` rewrites DLSS's own MV input before DLSS runs (`VR.cpp:137`) — DLSS sees doubled object motion within 3 m.
- The near camera-locked branch in native 47/51/52 is unreachable when the eye mask is enabled (early-out on 10 precedes `==10`); the ACR `!=0` edit is what makes it live.
- Point splat with `round_ne(uv*size-0.5)` and no footprint; 52's winner test relies on a non-synchronising `DeviceMemoryBarrier`.
- `ClearDepthStencilView` aspect test has an operator-precedence bug (`VR.cpp:298-301`).
- Jitter offsets captured but unused; `OutEyeFrameBuffer` ignored; eye framebuffer format is the backbuffer's, not `R8G8B8A8`.
- Disassembly aids I produced (scratch only, not in the repos): `/tmp/claude-0/-home-claude/903c3ca0-fd70-5711-9c8b-8f5d1977c15b/scratchpad/dx/{patched42,original42,history47-0..4,history50-2,history51-2,history52-2}.ll` via `/tmp/claude-0/-home-claude/903c3ca0-fd70-5711-9c8b-8f5d1977c15b/scratchpad/extract_dxil.py` + `patch_dl.py` (datalayout `i8:32→i8:08` so llvmlite could parse the DXIL bitcode). No repository files were modified.