# AFW and DLSS jitter - research of 0.22.68 (2026-10-30)

Two research passes for the owner's u1030b report (black double outlines round the hands, smearing round the katana when still, jitter and
whole distant objects wobbling, glitching reflections, "tearing", fire without depth, "DLSS jitter"). Tags: [IR] read in PureDark's shader
disassembly (ClarkCheekyKent/UEVR-ACR-AFW cockpit_shaders/*-native.ll), [SRC] source, [DOC] documentation, [NOTES] release notes, [INF] inference.

## What the references do
- PureDark's warp [IR]: one thread per OUTPUT pixel, render-size depth point-sampled, a 64-bit InterlockedMax of depth<<32 | y<<16 | x, and the
  colour LOADED at the winning source pixel - no reconstruction, no bilinear, no dilation. A moving mask (object motion over 2.5 px at a 2160 px
  reference, rising to 10 px within 0.5 m) keeps moving pixels out of the history splat; the destination eye's own previous frame is splatted
  too and preferred for static pixels; pixels nearer than 1 m are reprojected with the current translation (head-locked).
- elliotttate's DIBR [SRC]: an unconditional depth max drew "a ghost outline" (dibr_scatter_depth L379-383) - dilation only for dither holes,
  ring pixels take the donor's colour; history fetches bilinear and a soft depth confidence (dibr_yoro L2536-2623); depth paired to its frame
  by sequence number ("one frame off = the other eye's depth: +-5 px alternating misregistration").
- Meta stereo shading reprojection / ASW 2.0 [NOTES]: conservative depth at foreground edges, no reprojection on mirror-like materials,
  transparency after the reprojection; reproject head motion in one place only.
- Particles: no reference solves them in a depth warp; a translucency mask (pre / post translucency colour diff) is elliotttate's plan.
- DLSS guide [DOC]: told jitter in render pixels, y down, equal to the projection's; Halton phases 8 x (output / render)^2; a wrong or
  out-of-sync jitter or MVs that do not match the history shake the picture. PureDark's AFW gives each eye its own DLSS history and its own
  previous view-projection and leaves the jitter alone; DLAA is his fallback.

## Measured in u1030b
- DLSSIN/s: the told jitter equals each eye's projection (0.000 px); DLSSCHAIN/s on; the pair phase advances. So the jitter is not mis-told.
- DLSSMV/s: far pixels matching the computed camera motion in only 40-50 % of most seconds while the fix doubled 8-14 px of near "object
  motion" (open - foliage in the wind also lowers the share).
- AFW: ~55 new eye images a second at render_size 3072 against 90 Hz, first shown 2.5 frames after their pose.

## Done in 0.22.68 (host 0.18.8)
Late warp of both eyes to the frame's pose; fringe rejection; dilation and history blend off.

## Not done (ranked)
1. Output-resolution splat carrying the source pixel (PureDark's 64-bit pack needs SM 6.6 / DXC; the host compiles SM 5 with d3dcompiler_47).
2. The destination eye's own previous frame as the source for static pixels (needs a moving mask - the host has no motion vectors yet).
3. The DLSS motion fix's low match share: tell foliage from a wrong camera term (static-scene check with the head still).
4. A translucency mask for fire / particles.
5. Per-eye history for the game's screen-space reflections (as the shadows' and the fog's).
