# AFW artifacts in the first headset test (u0255, 0.22.54c / host 0.17.0)

The owner's report: with AFW on (vr_same_frame=0, vr_afw=1) the particles were right in both eyes, but distant
objects kept popping in and out and looked extremely pixelated, and so did Jin's body and hands.
Evidence: the owner's Virtual Desktop capture (8.3 s, 30 fps, one eye), gotvr.log / host.log of that run.

## What the log says about the run

- AFW ran the whole time it was on: `AFW/10s: ON | frames with the other eye warped 721, not warped 0` (72 Hz host).
- The game ran 117-118 ticks/s, one eye per tick (58-59 per eye), no frozen ticks, every eye image had its depth
  (`DEPTH/s: sent with the eye image 118, without depth 0`), no camera cuts, both DLSS features evaluated 59/s each
  with the told jitter matching the rendered one (0.000 px).
- **The pose lead froze**: `prediction lead 4.2 ms (new pairs reach the display 41.7 ms after their prediction)`.
  In the normal mode the lead adapts to about 35 ms and the lag is near 0. Cause (read in host.cpp): `leadNote()` is
  only called from the paired (xr=4 pair) path, which the AFW branch skips (`if (afwWant) {} else if (S->mode == 4)`).
  So in AFW every image is rendered for a head pose about 37 ms too early and the runtime has to timewarp it.
  AFW frames also send no depth layer, so that timewarp is rotation-only.

## What the video shows

1. **Consecutive displayed frames alternate between dense fog and thin fog.** Frame-to-frame mean brightness
   alternates by about 2.5-2.7 levels (of 255), concentrated in the distant, foggy middle band (4.2-4.5 levels there,
   about 1 at the top and bottom), and the high-frequency detail alternates with it (an alternating sign through
   almost the whole clip). Side by side, one frame has the house and the far ground hidden in fog, the next shows
   them. In AFW each eye alternates every frame between its own native image and the other eye's image warped
   into it, so if the two eyes' renders carry different fog, distant objects appear and vanish at about 36 Hz -
   the "popping in and out".
   Why the two eyes' fog differs (inference, to be measured): the volumetric fog's temporal integration
   (0x63C130, history blend 0.95, ping-pong parity 0x14148A3FC) keeps ONE history. In alternate-eye ticks each eye
   blends the other eye's last volumes, reprojected with this eye's own previous camera (the per-eye camera chain),
   which is not the camera those volumes were made with. The per-eye fog bank (fog_per_eye) exists, but
   `taa::fogWanted()` requires same-frame (`sfActive()`), so it is off in AFW. PureDark lists "volumetric fog differs
   between eyes" as a known AFW limitation (RE9 release notes; he added an option to turn volumetric fog off).
2. **Staircase / blocky silhouettes** around the hands, fingers (a saw-tooth on one side of each finger), the tree
   trunks and branches, and the bridge rail. The blocks are the warp's discarded cells: 4 x 4 output-pixel cells
   whose corner depths differ by more than the ratio afw_break (1.06) are dropped, and what shows through is the eye's
   own last native image, **not reprojected** - from another head pose, another tick and (point 1) another fog.
3. The 1.06 depth-ratio test discards far too much at distance. Disparity difference across a depth step is about
   f_px x IPD x (1/z_near - 1/z_far) (f_px about 1190 output px per unit tangent here, IPD 0.064 m):
   - hand at 0.4 m over the bridge at 3 m: about 165 px (a real disocclusion);
   - a tree at 20 m over a background at 21.2 m (ratio 1.06): about 0.2 px;
   - 30 m over 32 m: about 0.16 px.
   So every distant silhouette in the fog became a hole although the two eyes differ there by a fifth of a pixel.
   Wissmann et al. (IEEE VR 2020) use a binocular-parallax-angle threshold (1 arcminute) for exactly this reason:
   "the same depth step triggers subdivision only when it is close to the viewer".

## What the references do (and what we did differently)

| Topic | References | 0.22.54 |
|---|---|---|
| Edge criterion | Wissmann 2020: parallax angle difference, 1 arcmin; Schollmeyer 2017: per-pixel collinearity of depth | depth ratio 1.06 per 4 px cell |
| Edge resolution | Wissmann: tessellate to native resolution at discontinuities, per-fragment discard (Sobel); Schollmeyer: cells down to 1 px, vertices sample depth from pixels at edges, nearest-neighbour colour there; Bowles 2012 / Meta SSR: per-pixel backward search / reprojection | whole 4 x 4 output-px cells dropped |
| Disocclusion fill | Playbook ch19 (SnowRunner-VR): fill DIBR holes from the stale eye **warped forward** ("two approximations with disjoint failure modes"); PureDark: PreviousFrameWarping + CombinedWarping; MobFGSR-VR: per-pixel depth-checked choice between the other-eye and previous-same-eye candidates, then a depth-aware pyramid fill; Schollmeyer: depth-aware low-pass pyramid using background only; Wissmann: ray-traced fill | the stale eye image **unwarped** |
| Static pixels | PureDark (research notes): prefer the temporal (own-eye) source for static pixels - correct per-eye view-dependent shading; the spatial source for moving pixels | always the other eye's image |
| Silhouette safety | Meta SSR: conservative 3-tap min depth near foreground edges | none |
| Volumetric fog | PureDark: known limitation, option to disable; our own same-frame fix: per-eye fog history | per-eye fog off in alternate-eye |
| Pose / depth to runtime | UEVR-AFW: both eyes submitted for this frame's xrLocateViews, warped depth sent for the synthesised eye | lead frozen; no depth layer in AFW |

UEVR-AFW's release notes record the same symptom class being fixed: beta.2 "fixed outline artifacts around
first-person hands and trees against the sky".

### PureDark's own shaders (read from ClarkCheekyKent/UEVR-ACR-AFW's DXIL listings of five of them)

ClarkCheekyKent's fork patches some of PureDark's AFW compute shaders and ships their DXIL listings
(src/mods/vr/cockpit_shaders/42/47/50/51/52-native.ll). Read directly from the IR:

- **No grid and no depth-ratio test.** Every source pixel is reprojected on its own (16 x 16 compute groups, one
  thread per source pixel) and written into the destination with `InterlockedMax` on the destination depth
  (reverse-Z, so the nearest wins): a 64-bit variant packs (depth bits << 32 | source x, y), a 32-bit variant splats
  `asuint(depth)` and the thread whose depth won then writes its colour (a second dispatch re-checks the winner).
  Pixel snap `round_ne(uv * size - 0.5)`, depth clamped with `max(z, 0)`.
- **Coverage is recorded, not guessed**: separate coverage flags for the spatial (other-eye) and the temporal
  (previous same-eye) splat, plus an "occluded / moving" mask.
- **The previous frame is warped through the same splat** (`_IsPreviousFrame`): the dest eye's previous native frame
  is reprojected into the dest pose before it is used - it is never shown unwarped. Pixels nearer than 1 m are
  reprojected rotation-only in that pass.
- **Moving vs static** (shader 42, from motion vectors with the camera part removed): moving if the object motion is
  2.5 px or more at a 2160-px reference height (ramping to 10 px within 0.5 m, so first-person hands only count as
  moving when they really move). Moving pixels are left out of the history splat; a velocity-based variant takes a
  moving object's colour from the dest eye's own previous frame at its back-projected position.
- The combine / hole-fill pass is not among the five listed shaders.

## Plan

1. Fog: per-eye volumetric fog history in alternate-eye/AFW ticks too (the existing bank, gated off today).
2. Warp, per pixel instead of per cell, as PureDark does: forward-splat each source depth pixel into a destination
   depth map with an atomic max (nearest wins; 32-bit: the destination's own reversed-Z depth), then a full-screen
   resolve that reconstructs each output pixel from that depth and samples the source colour - no cells, so no
   staircase. (Our colour is at output size and depth at render size, so the resolve reconstructs per output pixel
   instead of copying the winner's colour; a 2 x 2 splat footprint closes the cracks of the 1.5x upscale.)
3. Two sources, as PureDark / SnowRunner / MobFGSR: (A) the other eye's newest image, (B) this eye's own last native
   image, reprojected to the same target pose through its own depth. Where A and B agree in depth, use B (this eye's
   own shading and fog); where they disagree (something moved, or B cannot see it) use A; where A has a hole, B;
   where neither has data, the background neighbour along the row.
4. Edge test by parallax in pixels, not by depth ratio.
5. Host: keep adapting the pose lead in AFW (call leadNote for the newest native image).
6. Diagnostics first-class: AFW debug views (A only / B only / combined with a tint for which source won) as live
   toggles, and per-10 s counts of pixels taken from A, B and the fill.

## Sources

- Playbook: docs/19-d3d12-and-performance.md "Two reprojections that cover each other's failure mode".
- Wissmann, Misiak, Fuhrmann, Latoschik, IEEE VR 2020: https://downloads.hci.informatik.uni-wuerzburg.de/2020-ieeevr-stereo-rendering-preprint.pdf
- Schollmeyer et al., IEEE TVCG 2017: https://www.uni-weimar.de/fileadmin/user/fak/medien/professuren/Virtual_Reality/documents/publications/2017_IEEE_TVCG_Efficient_Image_Warping_Preprint.pdf
- Bowles et al., Iterative Image Warping, EG 2012: https://la.disneyresearch.com/wp-content/uploads/Iterative-Image-Warping-Paper.pdf
- Meta, Stereo Shading Reprojection: https://developers.meta.com/horizon/blog/introducing-stereo-shading-reprojection-for-unity/
- PureDark UEVR AFW releases: https://github.com/PureDark/UEVR/releases ; RE9 AFW releases: https://github.com/PureDark/REFramework/releases
- MobFGSR-VR code (local clone /home/claude/ext/mobfgsr_vr: multiplex.frag, hole_filling.frag)
- ClarkCheekyKent/UEVR-ACR-AFW (patches PureDark's AFW compute shaders; DXIL listings of five of them): https://github.com/ClarkCheekyKent/UEVR-ACR-AFW
