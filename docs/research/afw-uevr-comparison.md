# AFW: how UEVR's implementations compare (2026-10-29, for 0.22.60 / host 0.18.5)

There are two UEVR AFW implementations, and they differ in how much is open:
- **PureDark's AFW.** The branch is [PureDark/UEVR `AFW`](https://github.com/PureDark/UEVR/tree/AFW), forked by
  [ClarkCheekyKent/UEVR-ACR-AFW](https://github.com/ClarkCheekyKent/UEVR-ACR-AFW). The UEVR glue is open source. The warp is a closed DLL,
  `PDAFWPlugin.dll`; its header is `dependencies/pd-afwmod/include/PDAFWPlugin.h`, and five of its shaders are published as DXIL in the ACR fork:
  `src/mods/vr/cockpit_shaders/{42,47,50,51,52}-native.ll`.
- **ET's DIBR "mode 6 = AFW".** The branch is [elliotttate/UEVR `ue57performance`](https://github.com/elliotttate/UEVR/tree/ue57performance) and
  it is all open source: `dibr_yoro.hlsl`, `dibr_scatter_fill.hlsl`, `AfwViewRecord`, `DIBRDepthTracker`. Its planning guide is
  [this gist](https://gist.github.com/elliotttate/d0985ed09167529d7c04ea0c6679ecf6).

Tags: [CODE] read in source or DXIL, [NOTES] from commit messages or a README, [INF] inference.

| Topic | PureDark | ET | GoTVR 0.22.60 / 0.18.5 |
|---|---|---|---|
| Render FOV per eye | Its own asymmetric FOV; the warp target is the other eye's projection [CODE] | **The union of both eyes horizontally**, cropped per eye at submit. This replaced an earlier symmetric overscan of 1.12 [CODE `VR.hpp` ~1098, `VR.cpp` ~2492] | The union of both eyes (`afw_render_union`). Before this, 36 % of the warped eye came from its own stale image; now 87-92 % comes from the other eye's newest image |
| Synthesis | Forward splat. A 64-bit atomic max on `depth<<32 \| y<<16 \| x` means one pass, nearest wins. There is a 32-bit fallback [CODE shader 47 / 52] | Forward scatter with a 32-bit reverse-Z key and a 2-wide splat, then a colour pass [CODE `dibr_scatter_depth.hlsl`] | 32-bit atomic max with a 1-texel splat; cracks are closed in the resolve |
| Source choice | A moving mask: motion vectors minus the camera-only reprojection, against a 2.5 px threshold ramped near the camera. Moving pixels are kept out of the history splat [CODE shader 42] | `ApplyAfwHistoryBlend` blends the whole synthesized eye toward that eye's last real render. It uses a soft depth confidence, a luminance gate of `1 - lumDiff*8`, and a fetch shifted by object motion only (`v - camV`) [CODE `dibr_yoro.hlsl` 2483-2640] | The other eye's newest image is the picture. Holes come from this eye's last image by fixed-point iteration. **New: `afw_history_blend` 0.4**, using ET's depth and luminance gates but no object-motion shift (the host has no motion vectors) |
| Holes | Closed; ET calls it "directional" [INF] | A one-way search along the eye baseline, steps of 1 px then 4 px. Gaps of 1-8 px inside one surface are interpolated. It keeps a persistent farthest-surface layer, marks filled texels with a bit, and reaches the outer band by fixed-point iteration into the eye's own stash [CODE `dibr_scatter_fill.hlsl` ~519-741] | 8-neighbour crack test, a 128-texel row search, and nothing stretched beside near things: those holes get the own last image or the other eye at infinity. Never black |
| Pacing / submit | One eye per game frame (`frame_count % 2`); both eyes are submitted from the same pose sample, with warped depth when depth is on. No motion vectors go to the runtime. A 90-frame warm-up after a mode or resolution change [CODE] | Records are keyed by the engine frame number, not by parity [CODE `VR.hpp` ~595-640] | One render per headset frame (`afw_pace`), pose tickets, and depth to the runtime for both eyes |
| DLSS / TAA per eye | The Ghosting Fix swaps in each eye's own `FSceneViewState`. Motion vectors are corrected in place before DLSS runs (`FixUEObjectMotion`, object motion x2, 3 m range) [CODE `VR.cpp` 55-150] | The guide proposes `camera(2 frames) + 2 x object` for AFR [NOTES] | Per-eye DLSS features and per-eye fog. Measured: with DLSS on, the game asks for **0** DLSS resets per second |

## Ideas noted for later (not done)
1. **A 64-bit packed splat** (PureDark shader 47). One pass carries the source pixel, so the resolve does not reconstruct.
2. **A per-pixel moving mask** from the game's velocity buffer, which the mod already copies per eye. It would let moving pixels skip the history
   blend and stop the half-rate wobble that 0.18.0's own-image choice caused.
3. **DLSS motion-vector correction for the two-render gap.** Each eye's history is two renders old, while object motion covers one.
4. **ET's persistent farthest-surface layer** as a better last-resort fill than "the own image at the same place".
