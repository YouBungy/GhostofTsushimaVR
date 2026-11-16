# DLSS Super Resolution integration requirements, with stereo/VR focus — sourced report

**Primary sources used (all quotes verbatim unless marked "paraphrase"):**

- **[G]** NVIDIA *DLSS Super Resolution Programming Guide*, document revision **310.5.0** (the `doc/DLSS_Programming_Guide_Release.pdf` from github.com/NVIDIA/DLSS), accessible copy: https://primebuild-pc.github.io/guida-completa-nvidia-dlss-4.5/DLSS_Programming_Guide_Release.pdf (the canonical GitHub copy is https://github.com/NVIDIA/DLSS/blob/af199869/doc/DLSS_Programming_Guide_Release.pdf, which the proxy refused). Note: the fetchable text of this PDF is truncated after §5.2, so §5.3–§9 (incl. §7 "Multi GPU Support") could not be quoted; only their TOC titles are available.
- **[S-DLSS]** Streamline `docs/ProgrammingGuideDLSS.md` (v2.14.16): https://github.com/NVIDIAGameWorks/Streamline/blob/main/docs/ProgrammingGuideDLSS.md (mirror used for some quotes: https://gh.hhj520.top/zz817/Streamline/blob/main/docs/ProgrammingGuideDLSS.md)
- **[S-CORE]** Streamline `docs/ProgrammingGuide.md` (mirror): https://gh.hhj520.top/zz817/Streamline/blob/main/docs/ProgrammingGuide.md
- Secondary: NVIDIA GeForce news, NVIDIA developer forums (NVIDIA moderator), Epic forums, MSFS/DCS forums, Luke Ross (R.E.A.L. VR) Patreon, mbucchia (OpenXR Toolkit author).

Things the sources do **not** say are explicitly flagged as **[NOT IN SOURCES]** so the parent does not treat inferences as NVIDIA statements.

---

## 1. Multiple views / stereo / VR

### 1.1 NVIDIA: one DLSS instance per view (the only explicit VR guidance in the SDK)
[G] §3.17 "Multi-view and Virtual Reality Support":
> "DLSS natively supports multiple views, including virtual reality (VR) by creating multiple DLSS instances with one associated to each view (which, in the case of VR, will likely correspond to each eye)."
> "To use DLSS with multiple views, create multiple DLSS instances with the standard call to NGX_<API>_CREATE_DLSS_EXT) and have the DLSS evaluation calls be made on the DLSS instance handle associated with the view currently being upsampled."
> "Many VR titles render both eyes to the same render target. In that case, use sub-rectangles to restrict DLSS to the appropriate region of interest in the render target (see section 5.4 for details)."
> "NOTE: To use sub-rectangles to specify a subregion of the output resource for DLSS to output to, the flag InEnableOutputSubrects in NVSDK_NGX_DLSS_Create_Params must be set to true at DLSS instance handle creation time (see section 5.3 for details)."
> "Sub-rectangles are supported on the input resources regardless of whether InEnableOutputSubrects is set."

Related, [G] §3.3: "Previous Output buffer (used for frame history and accumulation): optional, but if provided should be RGBA16F." — i.e. history is owned by the feature instance.

### 1.2 Streamline: viewport ids carry per-view state
[S-DLSS] §7.0: "the `frameToken` and `myViewport` used in `slEvaluateFeature` **must match across all API calls**."
[S-DLSS] §8.0 "MULTIPLE VIEWPORTS": "Here is a code snippet showing one way of handling two viewports with explicit resource allocation and de-allocation:" … "// Note that we are passing viewport id 1" … "slDLSSSetOptions(viewport1->id, dlssOptions);" … "setTag(viewport1->id, &tags2, numTags2);" … "slAllocateResources(sl::kFeatureDLSS, viewport1->id);" … "// Evaluate DLSS on viewport1, again passing viewport id so we can map tags, constants correctly" … "slEvaluateFeature(sl::kFeatureDLSS, myFrameIndex, viewport1->id, nullptr, 0, myCmdList);" … "slFreeResources(sl::kFeatureDLSS, viewport1->id);"
[S-DLSS] §9.0: "To obtain current state for a given viewport the following API can be used:"
[S-CORE] slAllocateResources `@param viewport`: "Unique id (viewport handle)"; slSetConstants `@param viewport`: "Unique id (can be viewport id | instance id etc.)"; slEvaluateFeature: "IMPORTANT: Frame and viewport must match whatever is used to set common and or feature options and constants (if any)".
[S-CORE] frame tokens: "SL requires correct frame tracking since host application could be working on multiple frames at the same time and various SL inputs must be matched with the frame that is actually being presented."

### 1.3 Sharing one history between two cameras
**[NOT IN SOURCES as an explicit sentence.]** NVIDIA never describes sharing one instance across two cameras; §3.17 prescribes the opposite. The consequence follows from [G] §3.13: "The algorithm can be confused if there is a complete (or significant) change in the scene from frame to frame. This can result in visual artifacts such as lagged transitions or "ghost images" from the previous scene carrying over to the new scene." and §3.6: "The motion vectors map a pixel from the current frame to its position in the previous frame." — a single history alternating between eyes means the MVs no longer point at the history frame's content.

Field evidence of exactly this failure (alternate-eye rendering + DLSS), Luke Ross, R.E.A.L. VR (https://www.patreon.com/posts/152398440) — paraphrase with fragments: DLSS and TAA depend on precise motion vectors, and "the motion vectors generated by the engine do not account for the sharp motion imparted to the camera" when the view shifts between eyes; because each eye sees different background areas, matching fails near nearby objects → shimmering halos. His fix tries to "reconstruct the correct stereoscopic motion vectors (or at least a decent approximation of them)"; remaining artifacts: distant moving objects leave longer trails than in 2D; some shimmering remains on sharp contours. (See §7 below.)

### 1.4 NVIDIA public statements about DLSS in VR
- NVIDIA GeForce news, May 2021 (https://www.nvidia.com/en-gb/geforce/news/may-2021-rtx-dlss-game-update): "And for the first time, DLSS comes to Virtual Reality headsets in No Man's Sky, Into The Radius, and Wrench." … "NVIDIA DLSS will also be available in No Man's Sky's virtual reality mode, where DLSS doubles VR performance" … "maintaining 90 FPS on an Oculus Quest 2 with a GeForce RTX 3080." … "And in Virtual Reality, NVIDIA DLSS accelerates performance by up to 80%" (Wrench).
- DLSS SDK 2.1 release notes (via 80.lv https://80.lv/articles/dlss-2-1-can-be-used-in-vr-games): "DLSS is now supported for VR titles."
- NVIDIA email to BabelTechReviews (https://babeltechreviews.com/?p=21885): "The UE4 plugin is indeed DLSS 2.1 and does indeed support VR."
- **[NOT FOUND]** No NVIDIA GDC talk / developer blog describing how NMS/Into the Radius/Hubris/iRacing/MSFS integrate DLSS per eye was located. The only NVIDIA engineering guidance is §3.17 above.
- Real-world per-eye asymmetry report (MSFS, DLAA in VR), https://forums.flightsimulator.com/t/dlss-artifacts-right-eye-only/746527: "When using DLSS in DLAA mode in VR the right eye view shows artifacts in the mid to far distance." "The right eye view will show fussy jittery objects." "The left eye view is clear of these artifacts." (No cause given.)
- UE 5.5 DLSS 4 plugin VR regression (https://forums.developer.nvidia.com/t/critical-dlss-4-bug-in-ue-5-5-for-vr/325433): "my right eye is rendering solid black and the entire game window freezes." No NVIDIA reply.

---

## 2. Jitter

[G] §2.2 engine requirements: "Allow for sub-pixel viewport jitter and have good pixel coverage with at least 16 jitter phases (32 or more is preferred)."

[G] §3.7.1 pattern: "For best results, the jitter pattern must have good coverage across the entire pixel." "NVIDIA found that using a Halton sequence for the jitter pattern provided the best results." "As such, the deep learning training undertaken for DLSS uses Halton for the training data." "If possible, use a Halton sequence for sub-pixel jitter when DLSS is enabled even if a different pattern is used when TAA or an alternate AA mode is enabled." "If other patterns are used, DLSS should still function correctly (provided the rest of the jitter requirements in this section are followed) but NVIDIA has not tested other patterns."

[G] §3.7.1.1 phase count: "A good choice for the number of phases (i.e. the number of unique samples in the pattern before repeating) is:" **"Total Phases = Base Phase Count * (Target Resolution / Render Resolution) ^ 2"** "A good starting value for the Base is "8" which provides good pixel coverage when no scaling is applied." "For DLSS, the Base is then scaled by the scaling ratio of the pixel area." "For instance, with a render target of 1080p and a target output of 2160p (aka 4k), the 1080p pixel is four times the size of a 4K pixel." "Hence, four times as many phases are required to make sure each 4K pixel is still covered by 8 samples." Table: Ultra Performance (3.0) 72; Performance (2.0) 32; Balanced (1.724) 24; Quality (1.5) 18; DLAA (1.0) 8 — "Minimum Phase Count".

[G] §3.7.2 how applied: "A typical procedure for applying the jitter offset is to modify the renderer's projection matrix:" `ProjectionMatrix.M[2][0] += ProjectionJitter.X; ProjectionMatrix.M[2][1] += ProjectionJitter.Y;` "Using this method should provide a shift in the camera-space coordinates rather than shifting the worldspace coordinates and then projecting."

[G] §3.7.3 what to pass (units, range, sign, match-to-projection):
> "To correctly integrate the current frame with those from the past, DLSS must know how the jitter for this frame was applied."
> "Should always be between -0.5 and +0.5 (as jitter should always result in movement that is within a source pixel)."
> "Are provided in pixel-space at the render target size (not the output or target size jitter cannot be provided at output resolution as is optionally possible with motion vectors)."
> "Represent the jitter applied to the projection matrix for viewport jitter irrespective of whether the offsets were also applied to the motion vectors or not." "If the motion vectors do have jitter applied to them, be sure to set the appropriate flag during the DLSS Create call as detailed in section 3.6.2."
> "Use the same co-ordinate and direction system as motion vectors (see 3.6.1 above) with "InJitterOffsetX == 0" and "InJitterOffsetY == 0" meaning no jitter was applied."
(§3.6.1 coordinate system: "Screen space pixel values use [0,0] as the upper left of the screen and extend to the full resolution of the render target." → +y is downward in pixel space.)

[S-CORE] `jitterOffset`: "Specifies pixel space jitter offset"; "IMPORTANT: All matrices are row major (see float4x4 definition) and must NOT contain temporal AA jitter offset (if any). Any jitter offset should be provided as the additional parameter Constants::jitterOffset (see below)". [S-DLSS] §10: "Make sure that jitter offset values are in pixel space".

[G] §3.7.4 consequences of wrong jitter: "If there are issues such as screen shaking, distant objects not resolving, a "screen door" appearance on the output, or static objects (especially thin objects and fine texture detail) appearing "fuzzy", there may be an issue with:" "How jitter is applied in the renderer." "The supplied motion vectors." "The jitter offset values sent to DLSS."
[G] §3.18.1.1: the SDK DLL ships a CTRL+ALT+F9 cycle of 19 jitter configs that halve/double/negate X and Y ("Config 11: JitterOffsetX *= -1.0f; JitterOffsetY *= -1.0f;" etc.) specifically to diagnose sign/scale mismatches.

**Both eyes sharing the same phase; one view receiving every other phase:** **[NOT IN SOURCES.]** NVIDIA gives no statement. What the sources do establish: each instance integrates "a subset of the desired sample locations each frame" (§3.7) and needs the "Minimum Phase Count" of unique samples over time; the jitter told must equal the jitter actually applied to *that view's* projection (§3.7.3). Nothing requires eyes to share a phase; a per-view instance only needs a coherent sequence with full pixel coverage. If a view is only rendered every other frame, its instance only sees the phases on those frames — to keep coverage the view's sequence should be advanced per *evaluate of that view*, not per global frame (derived; not an NVIDIA sentence).

---

## 3. Motion vectors

[G] §3.6: "The motion vectors map a pixel from the current frame to its position in the previous frame." "That is, when the motion vector for the pixel is added to the pixel's current location, the result is the location the pixel occupied in the previous frame." "IMPORTANT: Incorrect or poor precision motion vectors are the most common cause of visual artifacts when DLSS is enabled."

[G] §3.6.1 format/units: "Motion vectors must be sent as floats with a render target of format RG32_FLOAT or RG16_FLOAT." "The values of each motion vector represent the amount of movement given as the number of pixels calculated in screen space (ie the amount a pixel has moved at the render resolution) and assume:" "Screen space pixel values use [0,0] as the upper left of the screen and extend to the full resolution of the render target." "Motion vectors can be positive or negative…" "Motion vectors can include full and partial pixel movements (i.e. [3.0f,-1.0f] and [-0.65f,10.1f] are both valid)." "NOTE: If the game or rendering engine uses a custom format for motion vectors, it must be decoded before calling DLSS."
[G] §2.2: "Screen space motion vectors that are: accurate and calculated at 16 or 32 bits per-pixel; and updated each frame."

[G] §3.6.2 flags:
> "NVSDK_NGX_DLSS_Feature_Flags_MVLowRes: Motion vectors are typically calculated at the same resolution as the input color frame (i.e. at the render resolution)." "If the rendering engine supports calculating motion vectors at the display/output resolution and dilating the motion vectors, DLSS can accept those by setting the flag to "0"." "This is not the preferred option though, as the DLSS dll will typically apply its own optimized and targeted dilation which might result in higher quality." "For clarity, if standard input resolution motion vectors are sent they do not need to be dilated, DLSS dilates them internally." "If display resolution motion vectors are sent, they must be dilated."
> "NVSDK_NGX_DLSS_Feature_Flags_MVJittered: Set this flag to "1" when the motion vectors do include sub-pixel jitter." "DLSS then internally subtracts jitter from the motion vectors using the jitter offset values that are provided during the "Evaluate" call." "When set to "0", DLSS uses the motion vectors directly without any adjustment."
[S-DLSS] §10: "`NVSDK_NGX_DLSS_Feature_Flags_MVLowRes` is handled automatically based on tagged motion vector buffer's size and extent."

[G] §3.6.3 scale/direction: "One example, if the motion vectors are pointing in the direction of motion rather than towards the previous frame." "Another example, if the motion vector values are in UV space rather than pixel space." "…via InMVScaleX and InMVScaleY members." "These should be set to 1.0 if motion vectors do not need to be scaled and should never be 0.0f."
[S-DLSS] §6/§10: "If motion vector values in your buffer are in {-1,1} range then motion vector scale factor in common constants should be {1,1}"; "If your motion vectors are in pixel space then scaling factors sl::Constants::mvecScale should be {1 / render width, 1 / render height}". [S-CORE] extra constants: `cameraMotionIncluded` "Specifies if camera motion is included in the MVec buffer."; `motionVectorsInvalidValue` "…only required if `cameraMotionIncluded` is set to false and SL needs to compute it."; `motionVectorsDilated`, `motionVectorsJittered`, `motionVectors3D`; and `clipToPrevClip` "Specifies matrix transformation from the current clip to the previous clip space." (Streamline can synthesize camera motion from matrices — for stereo these matrices must be *this view's* current and previous.)

**Mapping to this view's previous history frame:** follows directly from §3.6 ("its position in the previous frame") plus §3.17 (one instance per view): the "previous frame" of an instance is the previous frame *evaluated on that instance*. **[Derived; NVIDIA does not spell out the stereo case.]**

Missing/wrong MVs — how it looks, [G] §3.15: "…the DLSS feature tracking quality can be reduced and DLSS may then "erase" a particular feature or can produce a "ghost" or trail behind a moving feature." "This can occur on:" "Small particles (like snow or dust particles)." "Objects that display an animated/scrolling texture." "Very thin objects (such as power lines)." "Objects with missing motion vectors (many particle effects)." "Disoccluding objects with motion vectors that have very large values (such as a road surface disoccluding from under a fast-moving car)." The BiasCurrentColor mask workaround: "NOTE: This buffer has not been introduced for use with latest models and should not be used." (only Preset F supports it). Thin features, §3.6.4: "The Conservative rasterization ensures that if a primitive touches a pixel, even by the slightest amount, it gets drawn." (draw MV-only passes for thin objects).
Transparency: [G] §3.1 "The DLSS evaluation call must occur during the post-processing phase of the rendering pipeline before tone mapping." §3.16: "By default, DLSS is intended for 3-channel RGB images, only." "For best results, the RGB color should be premultiplied by alpha in the color input." The eval struct also carries `pInTransparencyMask`, `pInIsParticleMask`, `pInAnimatedTextureMask` (field names confirmed via nvngx-sys bindings https://docs.rs/crate/nvngx-sys/latest/source/src/bindings.c; comments not retrievable). **[NOT IN SOURCES: explicit rules for transparent-object MVs.]**

Reset / camera cut, [G] §3.13 "Scene Transitions": "DLSS is built around spatio-temporal reconstruction techniques and leverages temporal information gathered from previous frames." "The algorithm can be confused if there is a complete (or significant) change in the scene from frame to frame." "This can result in visual artifacts such as lagged transitions or "ghost images" from the previous scene carrying over to the new scene." "To avoid these artifacts, during the DLSS Evaluation call for the first frame after a major transition, set the InReset parameter from the DLSS_Eval parameter list to a non-zero value." "This instructs DLSS to void its internal temporal component and restart its processing with the incoming inputs." "NOTE: Improper use of this can result in temporal flickering, heavy aliasing or other visual artifacts."
[S-CORE] `reset`: "Specifies if previous frame has no connection to the current one (i.e. motion vectors are invalid)". (Cost: no ms figure given; the cost is quality — the frame is effectively spatial-only, hence "heavy aliasing".)

---

## 4. Exposure

[G] §3.9: "Only supported by Presets J and K. Preset L always uses AutoExposure." "When processing in HDR, DLSS needs the renderer's exposure value for the current frame." "This is the value which when multiplied to the input color values brings middle gray to an expected level." "ExposureValue = MidGray / (AverageLuma * (1.0 - MidGray))" "The renderer must provide DLSS with the correct ExposureValue during each DLSS evaluate call using a 1x1 texture referenced in the pInExposureTexture parameter." "If ExposureValue is missing or DLSS does not receive a correct value (which can vary based on eye adaptation in some game engines), DLSS may produce a poor reconstruction of the high-resolution frame with artifacts such as:" "1. Ghosting of moving objects." "2. Blurriness, banding, or pixilation of the final frame or it being too dark or too bright." "3. Aliasing especially of moving objects." "4. Exposure lag."
[G] §3.9.2 pre-exposure: "Some engines implement additional exposure tuning by pre-multiplying frames with a "pre-exposure factor" that is later removed (divided out) during tonemapping." "Due to the DLSS algorithm's heavy use of previous frame history, if this factor is not accounted for, it can lead to poor reconstruction of the high-resolution frame as the inputs are, in effect, "double-exposed"." "If there is a pre-exposure value, you must pass it to DLSS during every DLSS evaluation call using the InPreExposure parameter (available from DLSS v2.1.0)." "It is not a texture like the main exposure value."
[G] §3.10 auto-exposure: "Using the main exposure parameter (see above) is the preferred method, however in some situations, taking advantage of the optional auto-exposure feature in the DLSS library can provide improved results." "Set the NVSDK_NGX_DLSS_Feature_Flags_AutoExposure parameter during DLSS Feature Creation" "…there may be a small increase in processing time (~0.02ms) when auto-exposure is enabled."
[S-DLSS] §5: "Set the DLSSOptions.useAutoExposure boolean to be true only if you want DLSS to be in in auto-exposure mode." "it is strongly advised to provide exposure if a proper exposure texture is available." §4: "If `sl::kBufferTypeExposure` is NOT provided or `dlssOptions.useAutoExposure` is set to be true" "then DLSS will be in auto-exposure mode".
[G] §3.1.2 color range: "The range of color values for LDR mode must be from 0.0 to 1.0." "In LDR mode, the color data must not be provided in linear space." "If the input color buffer sent to DLSS is stored in linear space or does not meet the requirements above … set the "NVSDK_NGX_DLSS_Feature_Flags_IsHDR" to "1"."

**Two views with different exposure:** **[NOT IN SOURCES.]** With auto-exposure each instance computes its own value from its own view; with a provided texture you can hand both eyes the same 1x1 texture. The guide's stated risk from exposure mismatch *across frames* is the list above (ghosting, exposure lag); a per-eye brightness mismatch is a stereo-comfort concern not addressed by NVIDIA.

---

## 5. Depth

[G] §3.8: "To assist in better object tracking and pixel alignment, DLSS uses the depth buffer generated by the engine during rasterization." "The algorithm assumes that the near plane is 0.0 and the far plane is 1.0 (but this can be inverted, see below)." "We recommend using nearest upsampling of gbuffer data for post processing shaders that require it." §3.8.1: "NVSDK_NGX_DLSS_Feature_Flags_DepthInverted: set this flag to "1" if the engine uses depth with a near plane at 1.0 and far plane at 0.0." §3.3: "Depth buffer: any format with one channel in it (for instance R32_FLOAT or D32_FLOAT)". [S-CORE] `depthInverted`: "Specifies if depth values are inverted (value closer to the camera is higher) or not."; [S-DLSS] §4: "DLSS requires depth, motion vectors, render-res input color and final-res output color buffers."
Depth of transparents: **[NOT IN SOURCES]** (only the pipeline-placement rule: before tone mapping, as early in post as possible; §3.1.1 "all post effects must be able to handle the increased resolution").

---

## 6. Presets, DLAA, sharpness, transformer

[G] §3.12: "DLSS presets are enabled on a per-scaling ratio basis." "Note: As of NGX SDK 310.4.0, presets A-E have been removed." "Presets G, H, I are reserved and should also not be used." "DLSS defaults and presets are subject to change with new versions of DLSS." "Note that NVSDK_NGX_DLSS_Hint_Render_Preset_DLAA will work only when the input and output render sizes are set to the same value as described above."
> "Preset F (intended for Ultra Perf/DLAA modes): Will be deprecated in the next SDK cycle and should not be used."
> "Preset J: Similar to preset K. Preset J might exhibit slightly less ghosting at the cost of extra flickering. Preset K is generally recommended over preset J"
> "Preset K: Default preset for DLAA/Balanced/Quality modes. Less expensive performance wise compared to Preset L."
> "Preset L: Default preset for UltraPerformance mode. Delivers a sharper, more stable image with less ghosting than Preset J, K but are more expensive performance wise. Preset L is peak performant on RTX 40 series GPUs and above."
> "Preset M: Default preset for Performance mode. Delivers similar image quality improvements as Preset L but closer in speed to Presets J, K. Preset M is peak performant on RTX 40 series GPUs and above."
Revision history: Preset J was changed for the new Transformer Model in 310.1.0. [S-DLSS] §5 mirrors: "`sl::DLSSPreset::ePresetA` to `sl::DLSSPreset::ePresetD` are no longer available." "`sl::DLSSPreset::ePresetE` and `sl::DLSSPreset::ePresetF` are legacy presets."
DLAA, [G] §3.2.1: ""DLAA" or Deep Learning Anti-Aliasing refers to when the input and output render sizes are set to the same value (as in a scaling ratio of 1.0) regardless of the Optimal Settings call." "This is kept separate as it should be exposed under a different UI option in game."
Sharpness, [G] §3.11: "NOTE: The sharpening and softening pass provided in previous versions of the SDK are now deprecated." "All developers are encouraged to use the Image Scaling SDK via the DLSS SDK or directly on GitHub." "It is highly recommended that developers who use the sharpness filter provide an end-user slider to control the sharpness value."
Transformer behaviour, NVIDIA DLSS 4 article (https://www.nvidia.com/en-us/geforce/news/dlss4-multi-frame-generation-ai-innovations): "The model has demonstrated better temporal stability, less ghosting, and higher detail in motion." "Employing double the parameters of the CNN model to achieve a deeper understanding of scenes"
VR preset recommendations (community, not NVIDIA): DCS forum (https://forum.dcs.world/topic/356743-update-the-dlss-preset-used-by-dcs-to-remove-ghosting): preset F "A commonly recommended one, at least within the VR community," "removes the ghosting which is otherwise seen with preset C"; user: "The majority of ghosting with DLSS is gone" (F); DLAA "HELPED the ghosting" but "is still noticeable but much better". DCS DLSS 4 thread (https://forum.dcs.world/topic/368163-dlss-4/page/2): preset J in Balanced in VR: "No ghosting, no jaggies."; "J still looks good though!"; K "supposedly eliminates some of the ghosting encountered with preset J". Tools named: DLSSTweaks, DLSS Swapper, NVIDIA Profile Inspector. No measured VR cost of J/K/L was posted.

---

## 7. Alternate-frame rendering / SLI AFR / every-other-frame

- [G] TOC lists "7 Multi GPU Support / 7.1 Linked Mode / 7.2 Unlinked mode" and the create params carry node masks, but the body text was not retrievable from any reachable copy. **No NVIDIA sentence saying "DLSS does not support SLI AFR" was found** in this research; treat that claim as unsourced.
- NVIDIA VRWorks VR SLI page (https://developer.nvidia.com/vrworks/graphics/vrsli), on AFR vs per-eye: in standard SLI "one renders the even frames and the other the odd frames."; VR SLI instead means "you render one eye on each GPU, and combine both images together into a single frame to send out to the headset." (NVIDIA's own VR multi-GPU model is per-eye, not alternate-frame.)
- Why alternating breaks history (from the guide's own mechanics): §3.6 MVs must point to "the location the pixel occupied in the previous frame"; §3.13 large frame-to-frame changes cause "ghost images"; §2.2 "builds a high-resolution output buffer from information gathered over a series of frames." A history fed alternately from two cameras violates all three.
- Field evidence (alternate-eye rendering, R.E.A.L. VR): Luke Ross — engine MVs "do not account for the sharp motion imparted to the camera" between eyes; result "shimmering halos" near objects; his MV reconstruction makes it usable "down to the Balanced and Performance settings"; residual: longer trails on distant movers, shimmer on sharp contours (https://www.patreon.com/posts/152398440). PureDark's UEVR AFW notes require a "Ghosting Fix" and a velocity buffer when combining frame-warping with DLSS/DLAA (https://github.com/PureDark/UEVR/releases/tag/UEVR_AFW_v1.0-beta.6: "Always tick the Ghosting Fix, without it AFW doesn't have good results").
- Running DLSS only every other frame: **[NOT IN SOURCES.]**

---

## 8. Performance

[G] §2.4 (16-bit, Performance Mode, input = ¼ output pixels; "The exact execution time of DLSS varies from engine to engine and is dependent on the integration."), ms per evaluate at 1080p / 1440p / 2160p output:

| GPU | J/K | L | M |
|---|---|---|---|
| RTX 2080 Ti | 1.16 / 1.80 / 3.50 | 3.51 / 5.45 / 10.60 | 1.95 / 3.41 / 7.51 |
| RTX 3060 | 1.45 / 2.39 / 5.05 | 3.96 / 6.53 / 13.81 | 2.81 / 5.05 / 11.10 |
| RTX 3070 | 0.93 / 1.53 / 3.17 | 2.43 / 4.01 / 8.30 | 1.74 / 3.03 / 6.56 |
| RTX 3080 Ti | 0.65 / 1.02 / 2.06 | 1.67 / 2.63 / 5.32 | 1.19 / 2.04 / 4.35 |
| RTX 4070 Ti | 0.56 / 0.91 / 1.97 | 0.90 / 1.46 / 3.18 | 0.68 / 1.18 / 2.74 |
| RTX 4080 | 0.47 / 0.71 / 1.49 | 0.79 / 1.19 / 2.51 | 0.54 / 0.92 / 2.08 |
| RTX 4090 | 0.38 / 0.54 / 1.06 | 0.59 / 0.85 / 1.67 | 0.41 / 0.64 / 1.39 |
| RTX 5070 | 0.64 / 1.02 / 2.11 | 1.17 / 1.87 / 3.87 | 0.75 / 1.33 / 2.98 |
| RTX 5080 | 0.46 / 0.68 / 1.31 | 0.78 / 1.16 / 2.24 | 0.49 / 0.80 / 1.74 |
| RTX 5090 | 0.36 / 0.49 / 0.87 | 0.56 / 0.77 / 1.37 | 0.35 / 0.51 / 1.05 |

VRAM (J/K): ~85.77 MB @1080p, 143.54 MB @1440p, 307.37 MB @4K per feature.
Scaling: the table is tabulated by *output* resolution; 1080p→4K is 4× pixels and costs 2.6–3.4× (e.g. 4090 J/K 0.38→1.06, 3070 0.93→3.17), i.e. roughly linear in output pixels with a fixed overhead. "DLSS requires a fixed amount of GPU time per frame to run the deep neural network." (NVIDIA DLSS FAQ https://nvidia.com/en-us/geforce/news/nvidia-dlss-your-questions-answered). Extras: alpha upscaling "+15-25%" (§3.16), auto-exposure "~0.02ms" (§3.10), Preset L "more expensive performance wise" (§3.12).
Two evaluates per frame: **[NOT IN SOURCES as a sentence]**; follows from §3.17 (one instance per eye → one evaluate per eye), so budget ≈ 2× the row for a per-eye output size (a ~2000×2000 eye sits between the 1440p and 2160p columns). mbucchia on doing DLSS-G twice: "the cost of doing DLSSG twice per frame (for two eyes) was prohibitively high."
Render ratios, [G] §3.7.1.1 table: Ultra Performance 3.0, Performance 2.0, Balanced 1.724, Quality 1.5, DLAA 1.0. §3.2.2: "the aspect ratio of the render size must stay constant with the final display size"; "If the output resolution (aka display resolution) changes, DLSS must be reinitialized." §3.3.1: "The minimum supported output resolution for DLSS is 32x32."; "resolutions above 7680 x 4320 may not have been thoroughly tested". Mip bias §3.5: "DlssMipLevelBias = NativeBias + log2(Render XResolution / Display XResolution) - 1.0 + epsilon".
Frame Generation in VR — NVIDIA moderator MarkusHoHo (https://forums.developer.nvidia.com/t/dlss-3-frame-generation-crashing-in-ue-5-3-in-vr-4080-super-driver-552-12/289516): "VR is not supported with DLSS framegen mostly since framegen uses a dxgi swapchain to present frames to a window." "But VR uses a completely separate runtime to present images to an HMD." "but natively with our plugin this is not possible." mbucchia (https://redlib.hyperreal.coffee/r/Pimax/comments/1iq4s97/nvidia_multiframe_generation_in_vr/md0f5o8/?context=3): "DLSS frame generation in VR is not practical due to highly increased latency and poor performance with stereo frames."

---

## Checklist for a stereo integration (derived strictly from the sources above)

1. **Two DLSS instances, one per eye**; evaluate each eye only on its own handle (§3.17). With Streamline, two viewport ids; the same viewport id must be used for options, tags, constants and evaluate, and the frame token must match (S-DLSS §7, S-CORE). If both eyes share one render target, use input sub-rects and set `InEnableOutputSubrects` at creation (§3.17).
2. **Never feed one history with alternating cameras** (§3.6/§3.13 mechanics; R.E.A.L. VR evidence). If a view is skipped on a frame, do not evaluate its instance that frame; when a view's previous evaluated frame is unrelated, set `InReset`/`reset` on it (§3.13) and expect a spatial-only, aliased frame for that eye.
3. **Jitter per eye**: Halton (2,3), ≥ 8·(out/render)² unique phases (72/32/24/18/8 for UP/P/B/Q/DLAA; engine minimum 16, 32+ preferred); offsets in render-res pixels, within ±0.5, same axes as MVs ([0,0] top-left), exactly equal to what was added to that eye's projection (`M[2][0]/M[2][1]`); matrices passed to Streamline must not contain the jitter (§3.7.x, S-CORE). Diagnose shake/screen-door/fuzzy statics with the CTRL+ALT+F9 sign/scale configs (§3.18.1.1).
4. **Motion vectors per eye**, RG16F/RG32F, current→previous in render-res pixels, "updated each frame", `MVScale` ≠ 0, `MVLowRes` set for render-res MVs (do not pre-dilate), `MVJittered` set only if they contain jitter (§3.6.x). For Streamline, `clipToPrevClip`/`cameraMotionIncluded`/`mvecScale` must describe this eye's current and previous view (S-CORE). Missing MVs → trails/erasure (§3.15): give thin and particle geometry MVs (conservative raster, §3.6.4); do not rely on BiasCurrentColor (deprecated).
5. **Depth per eye**, single-channel, with `DepthInverted` matching the engine (§3.8). Place DLSS before tone mapping, as early in post as possible; post effects must run at output res (§3.1).
6. **Exposure**: provide the same 1x1 exposure texture (or `InPreExposure` if the engine pre-exposes) to both evaluates every frame; auto-exposure only as fallback (+~0.02 ms); Preset L forces auto-exposure (§3.9–3.10). HDR vs LDR flag per §3.1.2.
7. **Mip bias** `log2(render/display) − 1 + ε` while DLSS is on; disable global clamps; back off if moiré/flicker (§3.5).
8. **Presets**: use the per-ratio defaults (K for DLAA/Q/B, M for P, L for UP); A–E removed, F deprecated, G–I reserved; sharpness pass deprecated — use NIS with a slider (§3.11–3.12). Community VR reports favour J/K over legacy C/E/F for ghosting, with no measured VR cost data.
9. **Budget two evaluates** at per-eye output size (table §2.4; cost ~linear in output pixels), +15–25% if alpha upscaling, more for L; keep aspect ratio fixed and re-create on output-size change (§3.2.2).
10. **Do not plan on Frame Generation**: NVIDIA states VR is unsupported because DLSS-G presents through a DXGI swapchain, not the HMD runtime; stereo DLSS-G was measured as impractical (latency, 2× cost).
11. **Open items with no NVIDIA source**: whether eyes should share a jitter phase; behaviour when a view's history receives only every other phase; explicit statements on SLI/AFR (§7 of the guide exists but was unreadable); transparent-object depth/MV rules; running DLSS every other frame.

No files were modified. Scratch directory `/tmp/claude-0/-home-claude/903c3ca0-fd70-5711-9c8b-8f5d1977c15b/scratchpad/dlssdl` was created for an attempted PDF download that the proxy refused; it is empty.