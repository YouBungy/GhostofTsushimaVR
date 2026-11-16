# AFW: the double hand / transparent hand outline, and how to tell whether any of the AFW work was ever good

Written 2026-11-04 against main 0.22.151 / host 0.18.30 (pulled today; the AFW code - xrafw.h, afwob.h, xrafwcap.h -
is unchanged since host 0.18.28b, 0.22.151 is combat only). For the main thread.

## 1. Why the hand doubles and why a shader rule has not fixed it

### 1.1 The geometry (numbers for the owner's setup: IPD 64 mm, render 2816 px wide, ~100 deg FOV -> f ~ 1180 px)

A warped eye is built from the OTHER eye's image. A point at depth z sits in the two eyes at horizontal positions that
differ by `f * b / z`. For the katana hand at 0.4 m that is **189 px**; for the wall behind it at 3 m it is 25 px. So
the hand slides 189 px across a background that slides 25 px, and a **~165 px wide strip of background** that the source
eye never saw (it was behind the hand) must be invented for the warped eye. No image in the host contains that strip:
not the other eye (hidden by the hand), and not this eye's own last image either, because the hand is driven by the
controller and moved since (at 1 m/s a hand moves 17 mm per 58 Hz tick = ~50 px at 0.4 m; the own image is one or two
ticks old). Everything in xrafw.h's hole code (0.18.5 .. 0.18.26: row search, own-image fill, "far side" stretch,
fringe, speck, attach bits) is a choice of what to paint INTO that strip. The choices differ in how bad they look; none
can be right, because the information does not exist. That is the whole reason PureDark, after six RE9 betas and six
UEVR betas, still ships "reduced first-person hand and gun artifacts" and `AFW_FixObjectMotionRange = 3 m, for first
person`, never "fixed".

### 1.2 The two things the owner actually sees

**(a) The transparent outline on the hole side.** Silhouette pixels of the hand have the hand's COLOUR but the
background's DEPTH: DLSS upscales colour from the render size (~1877 px at Quality) to 2816 while the depth the warp
reads is the render-size depth (xrafw.h L25), so the colour edge and the depth edge disagree by 1-2 output texels, and
DLSS's own temporal edge leaves a hand-tinted band beyond the depth edge on a hand that moves every frame. Those
pixels are warped with the BACKGROUND's 25 px shift while the hand's body takes 189 px -> a thin hand-shaped band is
left behind on the hole side, half covered = "transparent outline". The 0.18.8 fringe rule (`afw_edge_reject`,
`afw_edge_dilate`) treats this for the warp of image A, but **the same contaminated edge exists in image B (this eye's
own last image) and the own-image fill (`own()` / `ownIter()`, src 1 and src 3 in the shader, L169-186) only rejects a
fill texel when B's DEPTH there is nearer than the hole's far side** - at the old hand's silhouette B's depth is
background, B's colour is hand, so the fill accepts it and paints the old hand's outline into the hole. Two ticks of
hand motion separate the two outlines -> "double hand".

**(b) The second, fainter hand.** Where the own-image fill is refused (depth says near), the strip is filled by the
far-side stretch or the other eye at infinity; where it is accepted it shows B's content at that place, which for a
moving hand is a mixture of old hand edge and background. Under DLSS the old hand's body also has a temporal trail
in B. Net effect: a ghost hand offset by the hand's motion, visible mostly when the hand moves - matching the owner's
videos (AFW_VIDEOS_20261102_1318.md 2.x, hands frames 26-29).

Which side: the hole is on the side the hand came FROM in the source eye - right of the hand when the right eye is
warped from the left, left of the hand when the left eye is warped from the right. With alternating eyes each eye sees
it on its own side; with `afw_fixed_eye 1` it is always the right eye, hole on the right. If the owner sees it "to
the left" consistently, check which eye is the warped one in his current ini (fixed eye / Ctrl+Alt+A) - that alone
tells which image's edge is leaking.

### 1.3 What can be done, in order of cost (do 1 and 2; 4 is the real fix)

1. **Apply the fringe test to the fill SOURCE too (shader, one day).** When `own()`/`ownIter()` pick a texel of B, read
   B's depth at that texel AND its 3x3 (dilated by `ceil(2816 / renderW) + 1` texels): if any neighbour is nearer than
   the hole's far side by the fringe ratio, that texel is a hand-contaminated edge -> refuse it, fall through to the
   far-side stretch. Same for src 3 (B unwarped). This removes the outline of the OLD hand. Cost: ~10 lines in `own`,
   `ownIter` and the src-3 branch; test with the harness in section 2.
2. **Never paint a near thing's edge into its own hole (shader).** For a hole whose near side is < 1 m, forbid any
   fill whose source texel sits within the dilated silhouette of a near thing in EITHER image; the strip becomes
   stretched background. Stretched wall beside a hand is what AppSW / every DIBR paper accepts; a second hand is what
   nobody accepts.
3. **Warp the hand with its own motion, not the generic flow (host, a few days).** The host knows the controller pose
   at the source tick and at the display tick. Pixels whose depth is < 0.9 m and that lie inside the hand lock's
   model box (the mod already classifies the near set in afwob.h's research mode - Jin, his children, the held models)
   get a rigid-body motion vector from the controller delta instead of the image flow. This fixes the hand being one
   tick stale (PureDark's `AFW_FixObjectMotionVector` within `AFW_FixObjectMotionRange`), not the hole.
4. **Render the hands and the katana natively in BOTH eyes every tick - the only correct fix (mod, 1-2 weeks).**
   NOT the dead second graph run (AFW_SECOND_RUN_VERDICT.md): a BATCH REPLAY. The mod already hooks the per-batch draw
   (`sig Batch_Draw`), patches per-eye camera constant blocks (`hook UploadAlloc ... pass X's camera block set per
   eye`), and knows the near set by record pointer (afwob.h mode 2 census). During run 1's geometry passes, record the
   draw calls of the near set only (PSO, root arguments, VB/IB views, the skin palette - all in THIS frame's epoch,
   so nothing is allocated); at Present, on the mod's own list, replay those few dozen draws into a private colour +
   depth pair with eye B's camera block, publish them as a layer (the GvLayer path from Plan B is already there), and
   let the host composite them over the warp where the layer's depth is nearer (afwl::composite exists). Shading uses
   eye A's lights and shadows, which nobody can see differ for a hand. This is what UEVR AFW compat shims do for
   first-person meshes and what AppSW guidance means by "hands in a separate layer". Until this exists the owner must
   be told: AFW's hands will always be the worst thing in the frame; AER's hands are perfect because both eyes are real.

## 2. "The capture tool was wrong - was any of the previous AFW work valid?" How to find out

The Phase 0 scorer (`tools/afwscore` + `afwref.h`, a CPU re-implementation of the GPU warp, scored on a captured
.bin) measured the CPU mirror's agreement with the GPU and a ghost score. If the mirror or its reading of the capture
was wrong, every number from it is void - but **the previous work is not thereby bad or good; it is simply unmeasured.**
The way to measure it does not need the capture format, the CPU mirror or a new tool: the game can render BOTH eyes
natively (AER = synchronized sequential, the owner's shipping mode) and the host already has the warp. So:

**The dual-render harness (host, `afw_validate 1`, ~150 lines, no new file formats):**
1. In AER (xr 4, `vr_afw 0`), both eyes of a pair are native and from one head sample. The host ALSO runs today's AFW
   warp from the pair's LEFT image to the RIGHT image's pose/FOV (exactly the AFW path, same shader, same ini keys),
   into a private texture. It shows the native right eye as usual (the owner's play is unchanged).
2. A compute pass compares warp vs native right: mean |colour| error and the fraction of texels off by more than 8/255,
   in three masks - depth < 1 m (hands, katana), a 10-texel band around depth edges, everything else. Logged once per
   second to host.log as `AFWVAL/s: near X.X% band Y.Y% rest Z.Z% (err/255 a.a / b.b / c.c)`. That line, over a fight,
   IS the ghost score, and it is computed by the same GPU code that ships.
3. On Ctrl+Alt+F9 (reuse the key; drop the .bin capture) save three PNGs - the warp, the native, and |diff| x4 amplified
   - with GDI+ (already linked for the wheel, `Bitmap::Save` with the PNG encoder) to `GoTVR\afwval_<n>_{warp,native,diff}.png`.
   Claude reads PNGs directly; the double hand and its outline are visible in `diff` as two crescents.
4. To include MOTION (what AFW really does - source one tick old): the host keeps the previous pair; add `afw_validate 2`
   = warp pair N-1's left into pair N's right pose. Now the number includes the stale-hand error that rule 1.3-3 fixes.
   Both modes, same line.

**Then audit the old work with it, one key at a time, same scene, 60 s each** (standing still with the hand moving
through the view, then walking): `afw_edge_reject`, `afw_edge_dilate`, `afw_speck_isolation`, `afw_plain_fringe`,
`afw_splat_fill`, `afw_history_blend`, `afw_anchor_rebase`, `afw_late_warp`, `afw_motion_fix`, `afw_trans_*` (Plan
B's same-moment transparents), each ON vs OFF. A key that does not lower `near` or `band` is dead weight - remove it
(the shader is already too big to reason about; that is part of why the other chat cannot see what it is doing).
A key that lowers `band` but raises `rest` is a trade the owner decides. Write the table into the doc; that table is
the "was it valid" answer, and it is reproducible by anyone with the ini.

**What this does NOT need:** a .bin format, a CPU warp mirror, afwscore, 2 GB captures, or the owner "capturing
again" - he plays AER as he does today and presses one key when the hands look wrong.

## 3. For the owner, plainly

- The hand problem is not the other chat being stupid; it is the one thing alternate-frame warping cannot do by
  construction, and the shipped AFW mods have the same defect. The shader-only fixes (1.3-1, 1.3-2) will turn the
  second hand into a smear beside the hand; only native hands in both eyes (1.3-4) remove it.
- Until 1.3-4 exists, AER is the better-looking mode for sword fighting, and that is not a failure.
- The validation harness (section 2) is the first thing to build; without it every further AFW change is a guess,
  which is how the last thirty keys got in.

## Handoff

```
Read <USER_HOME>\OneDrive\Documents\GoTVRMod\docs\AFW_HANDS_AND_VALIDATION.md. Build section 2 first (afw_validate 1/2 in the host: warp L->R under AER, AFWVAL/s line, Ctrl+Alt+F9 saves warp/native/diff PNGs with GDI+). Use it to produce the ON/OFF table for the existing afw_* keys and delete the keys that do not help. Then do 1.3-1 and 1.3-2 (fringe test on the fill source, no near-edge texel into a near hole) and measure them with the same line. Plan 1.3-4 (native hands by batch replay) as the next AFW item; do not start another shader rule for the hands.
```
