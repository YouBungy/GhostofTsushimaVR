# AFW: giving fire, smoke, fog and every other transparent its own depth - and making the warp visually clean

Written 2026-10-30 by the second Claude thread for the implementing thread. Read against GitHub main `78435aa` (0.22.60 /
host 0.18.5: `xrafw.h` per-pixel splat + resolve, `dep::onVel` depth copy, `r1::maskSecondRun` pass table, PARTICLES/s census)
and the research notes (`claude/afw-alternate-frame-warping-research.md`, `claude/afw-artifacts-u0255.md`). Tags: `[CODE]`
read in the source, `[REF]` an outside reference (§7), `[INFERENCE]` reasoned, to verify.

**Owner's ask.** "Fire wasn't rendered with depth in AFW. I want all particles to have depth - fog, fire, smoke - not fire
picked apart by its colour. Deep-dive AFW, propose a better plan, and say how to make it as visually clean as possible."

**Bottom line.** Stop classifying by colour. The game already tells you *which pixels are transparent*: everything pass 56
(the forward / transparent pass: flares, particles, fires, smoke) adds to the colour target - take the colour **before**
and **after** pass 56 and the difference is the complete transparency layer, every effect, no heuristics (§2). That layer has
no depth of its own anywhere in the engine (that is the whole problem, and every shipped warp has it - §1), so the right
handling is not "find its depth" but "do not reproject it through the background's depth": composite it after the warp from
the source that has correct per-eye parallax for it - this eye's own last render (§3). The *fully correct* answer, the
engine drawing pass 56 for the warped eye each tick, is possible with the pass-table machinery the mod already has and costs
one transparent pass (§4); do it second. §5 is the visually-clean checklist for everything else.

---

## 1. Why fire has no depth in AFW (and why colour-picking cannot fix it)

1. **Transparents write no depth.** Pass 56 draws with depth *test* on and depth *write* off (blend over the opaque
   result). So the depth image `dep::onVel` copies `[CODE L1764]` holds, under every flame, smoke puff or fog bank, the depth
   of the **opaque surface behind it** - the wall behind the brazier, the sky behind the smoke. The splat (`splat` in
   `xrafw.h` L51-57 `[CODE]`) reprojects each source pixel through that depth, so the fire lands where the *wall* is from the
   other eye: it reads as painted on the wall (or, against sky, at infinity: zero parallax - the fire floats out to infinity
   and swims when the head moves). The depth layer handed to the runtime (`depthOut`) carries the same error, so the
   runtime's own reprojection repeats it between host frames.
2. **This is the known limitation of every warp of this kind**, not a bug in the mod's one: Meta's AppSW guide says plainly
   "only opaque objects should be rendered into the motion vector pass" `[REF Meta AppSW]`; Unity's SpaceWarp page: "the
   movement of objects behind a transparent object isn't captured in the motion vector and depth buffers", "the artifacts
   can be more obvious when close to the camera", Unity "does not apply spacewarp to particle systems", and the recommended
   workaround is to render that content **to a composition layer** that is not warped `[REF Unity]`. PureDark's AFW notes
   list "transparent and particle effects: no depth or MV - treat as zero-depth or far, or composite after the warp", and
   "ghosted hair edges (alpha not in depth) - mask translucent pixels and prefer the spatial source there"
   `[claude/afw-alternate-frame-warping-research.md §5]`. Schollmeyer et al. 2017 solve it properly with an **A-buffer**:
   the renderer keeps the transparent fragments as separate layers with their own depth and warps each layer `[REF
   Schollmeyer]` - which needs the engine's cooperation (we do not get the layers out of GoT's pass 56).
3. **Colour classification is the wrong tool**: a hue mask finds *orange* fire but not blue torchlight, grey smoke, white
   mist, lanterns, leaves' god-rays, blood spray, the fireflies, the pampas-grass bloom, water spray, the katana's `FireSwordSpray`
   on a sunset sky of the same hue; it misfires on orange cloth, lit paper walls, the sunset itself; and it still does not
   know the particle's depth, it only decides *where to apply a different heuristic*. Everything it is trying to find, pass
   56 already enumerates per pixel.

## 2. The transparency layer, exactly: colour before and after pass 56

Pass table entries `t[i*4 + 0]` (pre) and `t[i*4 + 3]` (main) are function pointers the mod already swaps (`maskSecondRun`
nops them for masked passes; `capPre` replaces pass 0's pre for one run `[CODE L11054, L12258]`). Replace pass 56's **pre** with a
wrapper that copies the current HDR colour target to `transPre`, and pass 56's **main** with a wrapper that calls the
original then copies the colour target to `transPost` (same `engTrans(ctx, rec, COPY_SOURCE)` + `CopyResource` idiom as
`dep::onVel` / `hVelDo` `[CODE L1408, L1779]`; the colour target record: pass 56's output binding - R0 finds its slot in the
pass context the way `aa + 0xEA90` was found for the velocity). Then in a small compute pass (or in the host):

```
delta = transPost - transPre            // HDR, render size, per channel (additive effects: exactly their contribution;
                                        // alpha-blended smoke: (src - bg) * alpha - the "over" contribution on THIS background)
cover = saturate(max3(|delta|) / (eps + max3(transPre)))   // 0 = untouched by pass 56, -> 1 = fully covered
```

Publish `cover` (R8_UNORM, render size - the depth image's size, same `depthW/H` rectangle) in the shared block beside the depth,
same slot / fence discipline (`GvSlot`, `depthFrame[]`). Optionally publish `delta` (R11G11B10_FLOAT) for §4.

What this gives, with no heuristics: a per-pixel "how much of this pixel is transparent effect" for **every** pass-56 effect -
fire, smoke, dust, mist, flares, god-rays drawn as sprites, sparks, blood, water spray, fireflies, the burning blade, the
smoke bomb. Volumetric fog that is applied *to opaque surfaces* (the fog pass that darkens / lightens the opaque image) is
not in it and does not need to be: it is attached to the surface and warps correctly with the surface's depth. Only fog that
is drawn as a forward sprite / cloud is a transparent and is in `cover`.

**R0 (one flat session, no headset):** (a) confirm pass 56's pre/main pointers are non-null in `pristine[56]` and that it runs
*before* the AA / DLSS point where `dep::onVel` copies the depth (so the delta is at render size; `PARTICLES/s` already proves
pass 56 runs per eye); (b) dump `transPre`, `transPost`, `cover` once (the `cap::` screenshot path) and look: the campfire,
its smoke, a torch, the sky, a lantern, the katana lit - all white in `cover`, the world black. If the colour target is
already tonemapped at pass 56 (unlikely - transparents go before TAA in this engine), nothing changes but `eps`.

## 3. Plan A (do first, a day): composite transparents after the warp, from the eye's own last render

The principle (PureDark, Unity, SnowRunner-VR all land here): **the transparent layer must not travel through the
background's depth**. The source that has the *right* parallax for the warped eye is that eye's **own last native render**
(B) - one tick old (11 ms at 90), rendered from this eye's own camera, with every transparent in its own correct place
(the engine drew it there). Fire flickers randomly anyway, smoke drifts slowly: an 11 ms old flame is invisible, a flame
displaced 1 m onto the wall behind it is not. This is exactly "prefer the temporal source for translucent pixels" from
PureDark's fix list, and the composition-layer trick from Unity (content that is not warped) done per pixel.

In `ps` (`xrafw.h` L83-122), after the source choice and before `lin(c)`:

```
float cv  = COVER_A.SampleLevel(S0, uvA_of_this_pixel, 0);    // A's cover, looked up where this pixel came FROM in A (ud -> A's uv, already computed as proj(aT,q))
float cvB = hasB ? COVER_B.SampleLevel(S0, ub_rot, 0) : 0;    // B's cover at the rotation-only reprojection of this pixel into B
if (hasB && (cv > 0.02 || cvB > 0.02)) {
    // where A has transparent content: take B's picture there, re-aimed by head ROTATION only (no depth: ray(dT,uv) -> rotT(bR..) -> proj(bT))
    // (a transparent has no depth to translate by; rotation-only is exact for rotation and wrong only by the 11 ms of head translation,
    //  which for a 65 mm IPD-locked head is sub-millimetre)
    float3 cB = CB.SampleLevel(S0, ub_rot, 0).rgb;
    float w = max(cv, cvB);                     // union of the two covers: a flame that moved between the ticks is covered where it was and where it is
    c = lerp(c, cB, w); src = 4;                // src 4 for the tint (magenta) and the CNT share
}
```

Details that make it clean:
- **Union of covers, not A's alone.** A pixel that is fire in A but background in B (the flame moved) would otherwise show B's
  background where A has fire: a hole in the flame. The union takes B wherever either frame had effect; the cost is a one-tick
  trail of background-from-B around a fast-moving effect, which is exactly how the engine's own TAA treats it.
- **Depth layer:** where `w > 0.5`, write the destination depth as the *background* depth (what the splat has) - a transparent
  over the wall is at least not nearer than the wall; or `0` (infinity) for sky-backed pixels. Do not invent a particle depth.
- **Own-image staleness and the brightness blend (0.18.5 `afw_history_blend`) already pull B in for static pixels; this is the same
  mechanism gated by cover instead of by luminance agreement**, so it composes: order = source choice -> history blend -> cover
  composite -> tint.
- **When B is missing** (first frames, resolution change: `hasB == 0`) fall back to today's behaviour (A through the background
  depth) - never black, never a hole.
- **Dilate `cover` by 1 texel** (a 3x3 max in the compute pass) so the bilinear edge of a sprite is inside the mask, and sample
  it bilinearly: the lerp then feathers the seam between warped-A and B over a pixel. Hard mask edges are what reads as
  "cut-out" particles.
- **UI / HUD** are already on their own quad layer (v7) - keep them out of the main image; a HUD element in the warp is the
  same class of error (Unity: composition layers are never warped, deliberately).

Cost: two extra texture fetches per output pixel, one R8 copy per tick. No new render work. Expected result: the campfire,
smoke, torches, the burning blade and the smoke bomb sit *in the scene* at the engine's own depth cue (B's correct per-eye
parallax, refreshed every other tick), with no colour heuristics anywhere.

**Verify (headset, `afw_debug` bit 0):** source 4 tinted magenta covers exactly the flames and smoke and nothing else; `AFW/10s`
gains a "trans" share (CNT[4]); stand 1 m from a brazier against a wall 2 m behind it, close one eye then the other: the
flame must stay on the brazier, not jump to the wall. Then a torch against the sky (the worst case today: infinity parallax).

## 4. Plan B (after A works; correct, one transparent pass per tick): the engine draws pass 56 for the warped eye

Plan A refreshes each eye's transparents at half rate (its own ticks). For *fast* effects seen close (sparks on a parry, the
smoke bomb's burst in the hand, the burning blade swung) the half-rate update can show as the effect lagging the hand by a
tick in one eye. The complete fix is the one Schollmeyer's A-buffer approximates: let the **engine** draw this tick's
transparents from the *warped* eye's camera too, and composite them over the warped opaque image.

The mod already has everything but the ordering:
- **A second, masked run per tick** - `r1::maskSecondRun(m0, m1, true)` nops every pass >= 14 not in the mask; passes < 14 (view
  constants, pass 13) always run `[CODE L11058, L12262]`; `hSlot43(camA)` + `RV_SNAPSHOT(V2)` switch the second run to the other
  eye's camera `[CODE L12249-12250]`. Mask = **pass 56 only** (plus whatever pass 56 needs that the census shows it reads: the
  depth and the opaque colour as its blend destination - both from run 1; R1 confirms with `maskSecondRun` set to {56} that it
  draws without faults: `r1::onFault` catches it).
- **Blend destination:** pass 56 blends over "the colour target"; before the second run copy `transPre` (eye A's opaque, §2)
  back into the colour target so eye B's transparents are drawn over A's opaques; after it, `transPostB - transPre` is **eye B's
  transparency layer** (`deltaB`) at eye B's camera; then restore run 1's result (A's post-56 colour) so the rest of the
  frame (TAA / DLSS / post) continues on eye A unchanged. Depth test: pass 56 tests against the depth buffer, which is eye A's.
  That clips B's particles by A's occluders (a few pixels wrong at silhouettes, softened by the engine's soft-particle fade) -
  accept for now; later, the host's `depthOut` of the previous tick could be written back as B's test depth (one copy).
- **Composite in the host:** `eyeB = warp(opaqueA)` as today for `src 0/2`, then `eyeB += deltaB` (additive effects exact;
  alpha-blended ones approximately, their over-contribution computed on A's opaques rather than B's - identical except at
  disocclusions). `deltaB` is HDR at render size and the warped image is post-tonemap at output size - so **tonemap the delta
  the way the engine does**: the simplest robust approximation is `out = tm(tm_inv(warped) + deltaB * exposure)` with the
  engine's exposure read from the camera / AA block (R2: the exposure value the tonemap pass uses; `BLOCKREC`-style one-shot
  dump of its constant buffer), `tm` the engine's curve (R2: ACES or a custom curve - identify it by rendering one grey ramp
  flat). An error here shows as fire slightly too bright or too dim in one eye - visible as brightness alternation, which
  `afw_history_blend` then hides; calibrate once with the ramp.
- **Cost:** one transparent pass at render size (pass 56's own GPU time, typically 0.2-1 ms in this game; `PARTICLES/s` render
  items tell the load) plus three colour-target copies. The game's tick rate drops by that, not by a full eye.

Plan B subsumes Plan A: where `deltaB` exists use it (this tick, correct camera), where the second run was skipped (`r1` fault
guard, menu, flat context) fall back to A's B-composite.

## 5. Visually clean: the checklist beyond transparents

Each item names the symptom it removes, with the reference that does it.

1. **Never black, never a hole** (done 0.18.5): holes take B unwarped, else A at infinity. Keep: holes `src 3` share in
   `AFW/10s` should be < 1 %; if it rises, the pose lead is wrong, not the fill.
2. **Silhouette safety - conservative depth at edges** (Meta SSR `[REF]`): when choosing the depth for the resolve at a pixel
   whose 3x3 has both near and far, take the **near** one for the colour fetch so a background pixel never bleeds onto a
   hand's edge; the current `nc >= 5 -> nmax` does this for cracks, do it also for the bilinear colour fetch: fetch A's colour
   with **nearest-neighbour** (not bilinear) where the 3x3 depth range exceeds `agree`, bilinear elsewhere. Removes the thin
   dark halo at the hands and tree trunks (u0257 "black outlines").
3. **Tie-free splat** (PureDark 64-bit variant `[claude/afw-artifacts-u0255.md]`): two source pixels landing on one destination
   texel with equal reversed-Z pick an arbitrary winner -> speckle on flat walls under head motion. Pack `(depthBits << 32) |
   (srcX << 16 | srcY)` into a 64-bit `InterlockedMax` and fetch exactly the winning source pixel's colour; or keep 32-bit but
   quantise depth to 24 bits and put 8 bits of source-x parity in the low byte. Removes the "sparkle" on walls and ground.
4. **Sub-pixel splat position**: `floor(u * sz)` truncates; use `round(u * sz - 0.5)` as PureDark does (`round_ne`), halving
   the crack rate and the half-texel shift between the two eyes' pictures (the eyes otherwise disagree by half a pixel on
   every edge -> slight edge shimmer).
5. **Union render view** (done 0.22.60) so A covers B's outer edge; check `src 2/3` shares at the outer columns are ~0.
6. **Both eyes on the same DLSS jitter phase**: with one eye per tick, each eye sees every other jitter sample. If the jitter
   sequence has an even length the two eyes get disjoint phase sets and their sub-pixel edge positions differ systematically ->
   edge shimmer at every alternation. Set an odd sequence length or force the same phase per eye pair (`kPresets` jitter
   control exists for TAA; for DLSS pass the jitter offset per eye from the mod's own Halton, same index for both eyes of a
   pair). PureDark's "extra jitter with the wobble fix" is this `[research §5]`.
7. **Never reset the upscaler's history on an eye switch**: per-eye DLSS features exist (0.11.0); make sure AFW's alternation
   never trips the camera-cut / reset byte (`AA+0x1D40E` is irrelevant under DLSS per 0.22.60; check the DLSS reset flag the mod
   passes is 0 unless a real cut). A reset shows as a one-frame soft / aliased eye = brightness and sharpness flicker.
8. **Brightness blend only where it is safe** (0.18.5 `afw_history_blend`): keep the luminance gate; add a *depth-agreement*
   gate at 2x `agree` (already `own(uv, dd, 2*prm.x)`) and **skip it under cover > 0** (the §3 composite owns those pixels).
9. **Per-eye volumetric fog / exposure history**: anything the engine accumulates temporally with a single history (fog,
   auto-exposure, bloom) flips between eye views each tick -> a per-tick brightness / fog alternation that no warp can
   hide. The same-frame work already made the fog history per eye; carry the same per-eye swap into AFW (the eye index is
   known per tick), and check auto-exposure's history too (if it is single: lock exposure in AFW or give it per-eye state).
10. **Pose lead adapted every tick** (`leadNote`, 0.18.4): a wrong lead shows as the whole warped eye lagging the native eye by
    a frame - "swimming" of the entire picture. `AFWPACE/s` lead error should sit at 0 +- 1 frame.
11. **Keep the game at the display rate** (90 or 72 ticks/s, one render each). The u0257 run showed 55 fps = every warp
    covering 2-3 display frames with a stale A: *that* is most of the "choppy". AFW only pays off when tick rate >= display
    rate; log a one-line warning when ticks/s < 0.9 x display rate for 5 s.
12. **Depth layer to the runtime for both eyes** (done 0.18.2): the native eye's depth scaled up, the warped eye's `depthOut`.
    With §3, mark cover > 0.5 pixels as background depth (or infinity against sky) so the runtime does not re-reproject fire.
13. **Diagnostics stay first-class:** `afw_debug` 1 tint (add magenta = §3 composite, cyan = §4 engine layer), `AFW/10s` shares per
    source incl. trans, and a one-key screenshot pair (native eye / warped eye, same tick) so the owner can send a before/after.

## 6. Order and effort
1. §2 R0 (flat, 1 h): pass 56 pre/main hooks, `transPre/Post` copies, `cover` dump - the picture that proves the whole idea.
2. §3 Plan A (a day): publish `cover`, the resolve's composite, tint + share, headset test at the brazier and the torch-vs-sky.
3. §5 items 2, 3, 4, 6, 8 (the resolve and splat changes; a day) - these are what the owner will see as "clean".
4. §4 Plan B (two to three days): masked second run {56} on the other eye's camera, `deltaB`, tonemap-matched composite.
5. §5 items 9 and 11 are checks, not builds - do them whenever a headset session is on.

## 7. Sources
- Meta, Application SpaceWarp developer guide ("only opaque objects should be rendered into the motion vector pass"; depth / MV at the
  recommended lower resolution; RG16F MVs): https://developers.meta.com/horizon/documentation/native/android/mobile-asw/
- Unity, Application SpaceWarp (transparents: "movement of objects behind a transparent object isn't captured in the motion vector and depth
  buffers", worse near the camera; particle systems not warped; workaround = a composition layer, which is not warped):
  https://docs.unity3d.com/6000.2/Documentation/Manual/xr-graphics-spacewarp.html
- Unity OpenXR SpaceWarp overview: https://docs.unity3d.com/Packages/com.unity.xr.openxr@1.15/manual/features/spacewarp/spacewarp-overview.html
- Schollmeyer, Schneegans, Beck, Steed, Froehlich, "Efficient Hybrid Image Warping for High Frame-Rate Stereoscopic Rendering", IEEE TVCG 2017 (A-buffer
  transparency: transparent fragments warped as their own layers): https://www.uni-weimar.de/fileadmin/user/fak/medien/professuren/Virtual_Reality/documents/publications/2017_IEEE_TVCG_Efficient_Image_Warping_Preprint.pdf
- Meta, Stereo Shading Reprojection (conservative 3-tap min depth at edges, depth-match mask): https://developers.meta.com/horizon/blog/introducing-stereo-shading-reprojection-for-unity/
- Bowles et al., Iterative Image Warping, EG 2012 (the own-image fixed-point search already used): https://la.disneyresearch.com/wp-content/uploads/Iterative-Image-Warping-Paper.pdf
- PureDark UEVR / RE AFW fix list (translucent mask -> prefer the other source; transparents composited after the warp; per-eye jitter), as read in
  `claude/afw-alternate-frame-warping-research.md` §5 and ClarkCheekyKent/UEVR-ACR-AFW DXIL (64-bit depth|source splat): https://github.com/ClarkCheekyKent/UEVR-ACR-AFW
- Playbook ch19 "Two reprojections that cover each other's failure mode" (SnowRunner-VR: the stale eye fills what DIBR cannot).
- Mod: `xrafw.h` (splat L51-57, `own`/`ownIter` L64-81, resolve L83-122), `gotvr.cpp` `hPassBody` / PARTICLES census L10994-11013, `maskSecondRun` L11054,
  second run L12244-12267, `dep::onVel` L1762-1784 (the copy idiom), `gotvr_shared.h` `GvSlot` / `depthW[]` (where `cover` goes), BUGLOG 0.18.0-0.18.5, 0.22.54-0.22.60.

## 8. For the owner - paste to the main thread
> Read `docs/AFW_TRANSPARENCY_PLAN.md`. Drop the colour-based fire mask. Pass 56 (forward/transparent) is the complete list of
> transparent pixels: hook its pre/main in the pass table (as `capPre`), copy the HDR colour target before and after it, `cover =
> |post-pre|` -> publish beside the depth (§2). In the resolve, where `cover` (A's or B's, union) > 0 take this eye's OWN last
> render re-aimed by rotation only instead of A warped through the background depth (§3) - fire/smoke/fog then sit at the
> engine's own per-eye parallax, no heuristics. Then §5 (nearest-neighbour colour at depth edges, 64-bit tie-free splat,
> round-not-floor, same DLSS jitter phase per eye pair, per-eye fog/exposure history, tick rate >= display rate). Plan B (§4):
> the engine draws pass 56 for the warped eye in a masked second run {56} on the other camera and the host adds that layer.
