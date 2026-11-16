# AFW (Alternate Frame Warping) - how it was built for Dishonored VR, and how to port it

A complete technical write-up of the AFW stereo method in the Dishonored VR mod (Unreal Engine 3,
32-bit, Direct3D 9 game, OpenXR output through a D3D11 device). It covers what AFW is, every piece of
engine plumbing it needed, the rebuild shader's logic rule by rule, the numbers we measured, the
mistakes that each cost a headset run, and a porting checklist for another engine (written with Dying
Light in mind).

Nothing here is game content. The algorithm and the lessons are engine-agnostic. The Dishonored-specific
facts (where depth lives, how the arms are drawn) are marked as such: in a new engine, re-derive every
one of them.

Status at the time of writing (2026-10-03): AFW is headset-accepted on build `v1.0.1-242` (the wall and
hand corrections included). The mod's own spacewarp (MSW, section 13) is built and partly tuned, with
open issues. Two AFW faults remain open (section 16).

---

## Contents

0. [The short version](#0-the-short-version)
1. [What AFW is and why it is worth it](#1-what-afw-is-and-why-it-is-worth-it)
2. [Prior art](#2-prior-art)
3. [The whole pipeline on one page](#3-the-whole-pipeline-on-one-page)
4. [What the engine has to give you (the prerequisites)](#4-what-the-engine-has-to-give-you-the-prerequisites)
5. [The rebuild: geometry and notation](#5-the-rebuild-geometry-and-notation)
6. [The rebuild: the three GPU passes](#6-the-rebuild-the-three-gpu-passes)
7. [The compose decision ladder, rule by rule](#7-the-compose-decision-ladder-rule-by-rule)
8. [Moving the world by the game's own matrices, and the four checks](#8-moving-the-world-by-the-games-own-matrices-and-the-four-checks)
9. [The foreground (hands and weapon): the hardest part](#9-the-foreground-hands-and-weapon-the-hardest-part)
10. [Submission, fallbacks and thread safety](#10-submission-fallbacks-and-thread-safety)
11. [Constants and their provenance](#11-constants-and-their-provenance)
12. [Performance](#12-performance)
13. [Optional extras: the XR depth layer and the mod's own spacewarp (MSW)](#13-optional-extras-the-xr-depth-layer-and-the-mods-own-spacewarp-msw)
14. [Instruments: how every fault was found](#14-instruments-how-every-fault-was-found)
15. [Every trap we paid for](#15-every-trap-we-paid-for)
16. [What is still open](#16-what-is-still-open)
17. [Porting to Dying Light: a checklist](#17-porting-to-dying-light-a-checklist)
18. [Appendix A: the compose shader, annotated](#appendix-a-the-compose-shader-annotated)
19. [Appendix B: the run history in one table](#appendix-b-the-run-history-in-one-table)

---

## 0. The short version

- The game renders **one eye per game tick**, alternating left, right, left, right.
- **Every present is its own XR frame.** The eye just rendered is the FRESH eye. The other eye (the HELD
  eye) has only its image from the previous tick.
- Instead of handing the held image to the compositor as it is (the compositor can only correct head
  ROTATION, so translation, stick turning, walking and moving hands all come out wrong), the mod
  **rebuilds the held eye on the GPU every present**, before submitting, from two sources:
  - the **fresh eye's image and depth** (this instant, the other viewpoint): supplies the hands and
    weapon, and any world the held image could not see;
  - the **held eye's own previous image and depth** (its own viewpoint, its own shading): supplies the
    world, carried forward by the game's own camera matrices.
- Each source is forward-projected into the held eye's new view as a coarse depth-tested mesh (a "seed
  map"), then refined per pixel with a fixed-point search through that source's depth. The two
  candidates are compared in the target view's depth, with a "stale" test that drops held pixels the
  fresh eye can see through (they moved).
- The rebuilt held eye is submitted with the **fresh generation's pose for that eye**, so both eyes of the
  frame claim one head sample and the compositor's late warp treats them alike.
- Result on the dev rig: 144 frames/s to the headset (72 per eye fresh) where full stereo (two scene
  renders per frame) managed about 110 pairs/s. Rebuild cost about 1.5 ms of GPU at 2750x2850 per eye.

The hard part is not the warp. It is **telling the player's own hands and weapon apart from the world**,
reliably, every frame. Section 9 is the longest for a reason.

---

## 1. What AFW is and why it is worth it

### The three ways to make stereo from a flat game

| Method | Scene renders per headset frame | Each eye refreshes at | Cost |
|---|---|---|---|
| Full stereo ("reentry": draw the viewport twice per tick) | 2 | the frame rate | twice the render work per frame |
| AER (alternate eye rendering, two ticks paired into one XR frame) | 1 per tick, 2 ticks per frame | half the tick rate | game logic runs twice per frame; moving objects are a tick apart between eyes |
| **AFW** (alternate eye, every tick is an XR frame, held eye rebuilt) | 1 | half the frame rate, but the held eye is reprojected to now | one render plus a ~1.5 ms GPU rebuild |

AFW's promise: one game tick and one scene render per headset frame, so the displayed frame rate can
reach the headset's refresh even on a game that cannot render two views per frame. Measured on the dev
PC at 144 Hz:

- reentry (full stereo): about 106-116 pairs/s;
- AER: 99-115 pairs/s (the game thread is the limit: two world ticks per pair);
- **AFW: `out/s=144 L/s=72 R/s=72`**. With DLAA preset K and no runtime spacewarp, about 120 fps where
  full stereo had managed 50-70 at the same settings.

### Why the naive version fails

The first AFW build simply submitted the held eye's last image with the pose it was rendered from and
let the compositor reproject it. In the headset:

1. **Stick and snap turns "zoomed" the world.** The compositor knows the head moved, not that the GAME
   turned the camera. The held image lacks the last tick's game yaw, so the two eyes disagree by a
   rotation, which the brain reads as depth change.
2. **Near objects drifted against head motion and settled.** The compositor's reprojection is
   rotation-only. Eye translation (head sway, the IPD offset between views) produces parallax that only
   depth can correct.
3. **The hands and weapon ghosted.** They move with the controllers and turn with the body, not with the
   world. Any whole-image correction that fixes the world moves the hands wrongly, and vice versa.
4. **Walking parallax lagged a tick** in the held eye.

The depth-based rebuild described here fixes all four. Each fix was its own headset run (Appendix B).

---

## 2. Prior art

Read these before starting; they shaped the design. (Concepts only: UEVR's code is all rights reserved.)

- **PureDark's AFW** (UEVR fork and RE Engine builds): renders one eye per frame and rebuilds the other
  from the alternate eye plus the previous frame. About 500 MB extra VRAM. Their notes: aim for the
  headset refresh rate (frames below it look worse), do not stack runtime motion smoothing (ASW, SSW,
  SteamVR Motion Smoothing) on top, and the known artifacts are volumetrics and hair edges (translucency
  has no depth of its own).
  - https://github.com/PureDark/UEVR/releases
  - https://newreleases.io/project/github/PureDark/REFramework/release/RE9_AFW_v1.0-beta.4
- **UEVR AFR/AFW ghosting guide**: under alternate eyes an eye's TAA history is two game frames old while
  object motion vectors span one, so moving objects get half their motion; double the object residual.
  https://gist.github.com/elliotttate/d0985ed09167529d7c04ea0c6679ecf6
- **Oculus Stereo Shading Reprojection**: one eye's colour reprojected into the other through depth by a
  backward full-screen pass, holes re-rendered. About 20% saved in suitable scenes.
  https://developer.oculus.com/blog/introducing-stereo-shading-reprojection-for-unity/

What we added on top: the held eye's OWN previous image as the world source (true stereo shading from its
own viewpoint, instead of the other eye's), a stale test from the fresh eye's depth, depth-tested seed
maps instead of fixed seed depths, a world model from the game's own matrices with independent
cross-checks, and a long list of foreground rules.

---

## 3. The whole pipeline on one page

```
GAME THREAD (one tick)                         RENDER / PRESENT THREAD                       GPU (D3D11)
-------------------------------------------    ------------------------------------------    -------------------------------
camera seam writes head pose + eye offset
  (eye = strict alternation: L, R, L, R)
records a POSE RECORD for this draw:
  locate generation, rotator, body yaw,
  camera-relative VP matrix, c5, eye
pushes an EYE TAG into the ring
viewport draw (ONE scene render)
                                              Present hook:
                                                depth ring: copy scene depth, keyed by
                                                  the colour grab's serial, fenced
                                                foreground mask slot sealed (same serial)
                                                capture the frame -> D3D11 (fresh eye)
                                                clean copy (before mod overlays)
                                                pop eye tag -> which eye is fresh
                                                pick the exact view pose of the record's
                                                  locate generation (8-deep history)
                                                afw::note_capture(fresh eye):            -> copy image, copy depth into
                                                  image, depth, poses, matrices, grips         per-eye R16F (signed by mask)
                                                acquire FRESH swapchain image, write it
                                                if a held image exists:
                                                  acquire HELD swapchain image
                                                  afw::warp_held(held, fresh)            -> seed map (fresh source)
                                                                                         -> seed map (held source)
                                                                                         -> compose -> held swapchain
                                                  on refusal: copy_held (rotation-only)
                                                xrEndFrame: both eyes, projection layer,
                                                  held eye's pose = fresh generation's
                                                  held-eye view pose
```

Code map in the Dishonored repo, for reference:

| Piece | File |
|---|---|
| The rebuild (all three passes, HLSL in a string, CPU matrix checks, diagnostics) | `src/core/gfx/afw_warp.cpp`, `afw_warp.h` |
| The stereo method object (`stereo afw`), arming pair pacing off, exact pose on, depth share on | `src/core/gfx/reentry.cpp` (`SequentialReentry(alternate, warp)`) |
| Game-side eye alternation at the viewport draw | `src/game/dishonored/scene_draw.cpp` (`g_sdAlternate`, `g_sdAerNext`) |
| Submission: capture note, held-eye acquire/warp/fallback, depth layer | `src/core/vr/openxr_runtime.cpp` (search `dvr::afw::`) |
| Depth transport, pre-foreground copy, drawn foreground mask | `src/core/gfx/depth_probe.cpp` |
| Controller stillness detector | `src/game/dishonored/present_tick.cpp` (`AfwHandsStillTick`) |
| Host tests (ray-traced, with negative controls) | `tools/afw-warp-tests.cpp`, `tools/afw-warp-host.ps1` |
| Replay of real captures through the production shader | `tools/afw-replay.cpp`, `tools/afw-replay.ps1` |

---

## 4. What the engine has to give you (the prerequisites)

AFW needs eight things per rendered image. Get each one right and proven BEFORE writing the shader;
every one of them broke at least once.

### 4.1 One render per tick, alternating eyes, with the eye offset applied by the camera

- Dishonored hooks the engine's viewport draw at its call site. A flag (`g_sdAlternate`: 0 off, 1 AER,
  2 AFW) tells the hook to draw once per gameplay tick and alternate the eye.
- **The eye is decided on the game thread by strict alternation** (`g_sdAerNext = -aerEye` after each
  stereo tick). A tick that is not a stereo tick (a menu, a loading screen) restarts the sequence on the
  left, so a pair never opens on a right image.
- The camera seam writes the head pose plus a per-eye offset of `+/- IPD/2` along the camera's right
  axis (in world units: IPD in metres times the world scale). The game then renders a genuine view from
  that eye: per-eye culling, per-eye reflections, per-eye screen-space effects.
- The right-eye tick reuses the machinery that full stereo uses for its second pass (its own occlusion
  view state, the in-draw camera writes latched for the right eye). If your engine has per-view
  occlusion state, the right eye must use its own or it will cull with the left eye's frustum.
- Each draw pushes an **eye tag** into a small lock-free ring (game thread pushes, present thread pops,
  one push per draw, one pop per present). The present that shows the frame pops the tag to learn which
  eye it is. Never infer the eye from timing.
- Under AFW the "time dilation clamp" used by AER (freeze the world on the right tick so a pair shares one
  world advance) must be OFF: every tick is displayed on its own, so freezing half of them halves the
  motion rate.

### 4.2 The exact head pose each image was rendered from

**This was the first AER bug and it applies directly to AFW.** Under full stereo both eyes come from one
head sample, so the runtime used a fixed "pose lag" (submit with the pose from N locates ago). Under
alternating eyes the two eyes are rendered on different ticks, so a fixed lag landed the right eye one
locate stale in POSITION: a disparity error that flipped sign with turn direction and read as the hands
growing and shrinking on fast head turns.

The fix:
- Every `xrLocateViews` result is stored in an 8-deep history labelled with its locate generation.
- The head sample the camera seam uses carries that generation (`locate_gen()` read after the locate is
  `label + 1` of the located view set, an off-by-one we confirmed in the log).
- The pose record written with each draw stores the generation; at submit the runtime finds
  `label + 1 == record.gen` and submits the image with exactly that view set's pose, orientation AND
  position.
- It also stores **both eyes' view poses of that generation** (`targets[2]`). The held eye will be
  rebuilt at the held eye's pose OF THE FRESH GENERATION. That is the target view.

Log: `xr: exact-eye-pose` with hits and no misses. A miss means the history is too short or the label
arithmetic is off by one.

### 4.3 Every present is an XR frame

- Full stereo and AER use "pair pacing": a left present opens an XR frame, the right present completes
  it. AFW turns pair pacing OFF: each present runs `xrWaitFrame/xrBeginFrame/xrEndFrame`.
- The runtime layer already submitted "each eye swapchain's last released image with its stored pose" in
  stereo mode, so the minimum AFW (no rebuild) needed no new compositor code, only the right poses.
- The method object, when armed, does all of this in one place: alternation on, pair pacing off, exact
  eye pose on, held-eye body-yaw fallback on, depth share on, warp on. When disarmed it restores every
  one of those to what it was.

### 4.4 Depth for every image, kept with that image

**Dishonored specifics (re-derive for your engine):** UE3 on D3D9 has no readable depth texture (the
depth-stencils are plain D32, no INTZ path in the exe). It keeps **linear view depth in the alpha
channel of its eye-size RGBA16F scene colour target**. We proved that with a probe that remembers every
floating-point render target the game creates at eye size and reads a 5x5 grid of texels: depth predicts
alpha small on the hands, large on far walls, roughly 4400 on the sky, and the centre value falling when
the head pitches toward the floor. A target whose alpha is constant fails the hypothesis and says so.

Transport (D3D9 game to D3D11 compositor):
- A ring of three shared textures (D3D9 owner surface, D3D11 texture) at the scene target's size.
- Every present, `StretchRect` the scene target into the next free slot, issue a D3D9 event query as a
  fence, and **key the slot by the serial the colour grab of the same present will carry**
  (`capture::serial() + 1`). The consumer asks for "the depth of grab N", never "the latest depth".
- A slot being read by D3D11 is "borrowed" and never overwritten; after the read, a D3D11 event query is
  issued and the slot is only reused once it signals.
- **Never block a VR frame on a fence.** Poll once with `D3DGETDATA_FLUSH`; not ready means "no depth this
  time" and the caller falls back.
- A self-check every 5 s reads the same 25 texels through D3D9 and through D3D11 and logs whether they
  are identical. The transport was only trusted once that printed "IDENTICAL".

**Per-eye copy at capture (run 4's lesson).** The first build looked up the held image's depth one
present late in the three-deep ring. A slot still being read made the ring skip ahead, and 60-70% of
rebuilds fell back for lack of depth. Fix: at capture, each eye's depth is copied out of the ring into the
eye's own R16F texture. The ring is a transport, not storage.

**Units.** Depth arrives in engine "depth units". Metres per unit = `MotionDepthScale` (uu per depth unit,
250, calibrated for motion vectors on the simulator) divided by the world scale (uu per metre, 108 on the
dev config): **2.315 m per unit**. Sky reads 0; the shader maps 0 to 60000 (effectively infinity).

**Signed depth.** The per-eye copy stores depth NEGATIVE where the foreground mask says hands or weapon
(section 9). One R16F channel carries both depth and the classification, and every sampler in the
shader uses `abs()` for distance and `< 0` for "is foreground".

**Under an upscaler** (DLSS, FSR) the depth is at the RENDER size (2114x2192 under DLSS Ultra Quality)
while the colour is at the output size (2750x2850). Everything works in normalised UV, and the
consistency tolerance is widened by the depth texel size (section 7).

### 4.5 The game's own camera, per image

For walking parallax the held eye's world must move with the GAME's camera, which the XR pose does not
know. Each pose record carries:
- `vp[16]`: the **camera-relative** view-projection the image was drawn with (UE3 renders with the camera
  at the origin; row-vector convention: `clip_i = sum_j P_j * M[j][i] + M[3][i]`);
- `c5[3]`: the rendered camera translation, which in this engine is the NEGATIVE camera world position
  (we measured the sign; it is easy to get wrong);
- `rot[3]`: the camera rotator (pitch, yaw, roll in degrees) the camera seam wrote. Used only as an
  independent cross-check (section 8), never as the source.

### 4.6 Body yaw per image

The game's own heading (stick or snap turn) at the time of each image. It is used:
- for the held-eye yaw fallback when the rebuild cannot run (rotate the held eye's submitted pose by the
  body yaw difference, which is exact for a pure turn because rotation about the eye is
  depth-independent);
- in the XR-pose world model when the matrices are refused;
- as a cross-check of the matrices.

Sign convention trap: UE yaw is positive turning RIGHT; an XR rotation about +Y is positive turning LEFT.
Content the body turned away from lies to the LEFT of the fresh view, so the held image is rotated by
`Ry(+d)` where `d = freshYaw - heldYaw` wrapped to +-180.

### 4.7 Controller grips per image

The grip poses (tracking space) the image's hands were posed from, matched by the same generation
mechanism as the head (a hand history keyed by locate generation). Used to move the held eye's own hands
rigidly to where the hands are now (section 9.7). A grip "then" and "now" that are a generation apart
make head motion read as hand motion; match them exactly.

### 4.8 A clean copy of each image, before your own overlays

If the mod draws anything into the game image (objective markers, an aim laser, a debug panel), the
fresh eye's hands carry THAT eye's overlay into the other eye when they are copied across. Run 15 showed
one eye's objective text riding the sword into the other eye. Fix: the stereo method copies the game
image once per present BEFORE the mod's layers (`note_clean`), the capture swaps that texture into the
record when the grab serials match, and the shader takes fresh-eye pixels from the clean image. The held
eye's own overlay is laid back on top where its composed image differs from its clean image (threshold
0.006 per channel).

Better still: draw your overlays as separate XR quad layers, never into the eye image.

### 4.9 A foreground mask

Which pixels of each image are the player's own arms, hands and held weapon. Without this, nothing in
section 9 works. How we finally got a reliable one in Dishonored took eight runs; read section 9 before
designing yours.

---

## 5. The rebuild: geometry and notation

### Spaces

- **Tracking space** (OpenXR LOCAL, metres). Poses are `{q = x,y,z,w; p}`.
- **View space** of an image: OpenXR convention, -Z forward, +X right, +Y up.
- `R` of a pose maps view to tracking; `R^T` maps tracking to view.
- A **target** view: the held eye's pose of the fresh generation (`fresh.targets[held]`).

The constant buffer carries, as float4 rows (`w` unused):
- `s0..s2, sp`: the held image's `R` rows and position;
- `f0..f2, fp`: the fresh image's `R` rows and position;
- `d0..d2, dp`: the target's `R^T` rows and position;
- `y0..y2, yc`: the body-yaw rotation since the held image, about the midpoint of the two target eyes;
- `prm.xy`: the symmetric tangents the layer claims (tanH, tanV); `prm.z`: metres per depth unit;
  `prm.w`: the body depth threshold (fallback classifier);
- matrix-model rows (`hI0..2, hC, tA, tB, tW, mD`), the foreground tangents (`prm5`), the hand motion
  rows, and assorted switches (about 46 float4 rows in total).

### The basic mapping

A source texel `s` (UV) with depth `z` (units) becomes a view-space point
`viewDir(s) * z * metresPerUnit`, where `viewDir(uv) = (ndc.x * tanH, ndc.y * tanV, -1)`. Through the
source pose into tracking space, through the target pose into the target view, then projected:

```hlsl
float3 toTT(float3 L, float2 tn) {             // target view point -> (ndc x, ndc y, depth units)
    float zt = -L.z; if (!(zt > 1e-5)) return float3(9, 9, -1);   // behind the eye: far off screen
    return float3(L.x / (zt * tn.x), L.y / (zt * tn.y), zt / prm.z);
}
float3 mapF(float2 s, float z) {                // fresh source -> target
    float2 tn = tanFor(z); z = abs(z);
    return toTT(mr(d0,d1,d2, mr(f0,f1,f2, viewDirT(s, tn) * (z * prm.z)) + fp.xyz - dp.xyz), tn);
}
```

`tanFor(z)` returns the foreground's tangents for a foreground texel and the world's otherwise (section
9.4). The SAME tangents are used in the source and in the target: the target eye would draw that pixel
with the same projection.

### The held source has two world models

`mapH` moves a held-image point to the target by one of:

1. **The game's matrices** (preferred, carries walking): invert the held image's clip rows to get the
   camera-relative point, add `mD` (held camera minus target camera, in world units), project through
   the target's clip rows. Section 8.
2. **The XR poses plus body yaw** (fallback): `mapHx(s, z, world=true)`: view to tracking through the held
   pose, rotate by the body yaw about the eye midpoint (world points only), tracking to target. Walking
   then lags a tick.

Foreground points never take the world motion: with grips available they move rigidly with the nearer
controller (`handMove`); without, they stay fixed in tracking space ("the body hypothesis": the hands
move with the head and body, not with the world).

---

## 6. The rebuild: the three GPU passes

### Why seed maps

A per-pixel backward search ("which source texel lands on this target texel?") is a fixed-point
iteration: guess a source UV, map it to the target, move the guess by the miss, repeat. It converges to
WHICHEVER surface the starting guess leads to. The first two-source build used fixed seed depths and an
adversarial review broke it on the host in minutes:
- a thin bar in front of the hand was replaced by the hand (the first near candidate won);
- a 2 cm object at 0.75 m vanished (fixed seed depths skip thin geometry);
- a weapon moved at 1.1 m ghosted at 42% of its area.

So each source is first carried FORWARD into the target view as a mesh with a depth buffer, which names
the nearest surface at every target texel. The per-pixel search then only refines.

### Pass 1 and 2: seed maps (one per source)

- A grid over the source's depth, **one vertex every 2 source texels** (`kGridStep = 2`), drawn as two
  triangles per cell with `SV_VertexID` (no vertex buffer).
- The vertex shader samples the source depth at the vertex, maps it to the target with `mapF` or `mapH`,
  and outputs the target NDC position.
- The seed map is **half the target resolution per axis** (`kSeedDiv = 2`), format RGBA16_UNORM, with a
  shared D32 depth buffer cleared per source, `DepthFunc LESS`.
- Output per texel: the source UV (rg), the target depth compressed as `z/(z+1)` (b), and a flag (a):
  1.0 for a real surface, 0.5 for a **stretched sheet**. The pixel shader measures how much source area
  a target texel covers (`ddx/ddy` of the source UV): a triangle spanning a depth break (a sheet across a
  disocclusion) covers almost no source per texel. Under 1/9 of the nominal area is a sheet.
- **Foreground wins the depth test, as the game draws it (run 24).** The game draws the hands and weapon
  ON TOP of the world (a crushed depth range) even where they are geometrically behind it: a blade pushed
  into a wall in front of the face. Nearest-wins let the wall's seed beat the blade. So foreground seeds
  write their depth into the near half of [0,1] and world seeds into the far half:

```hlsl
float dz = m.z / (m.z + 1.0);
dz = isFg(zs) ? 0.5 * dz : 0.5 + 0.5 * dz;
```

### Pass 3: compose (full resolution, one fullscreen triangle)

Per target texel:
1. Sample each seed map. Refine each source's candidate with three fixed-point steps
   (`s = saturate(s + (t - ndcUV(map(s, z(s)))))`), then a final map gives the target depth `zt` and the
   miss `err` in target texels.
2. **Edge rescue:** if the seed was a sheet, or the refined answer landed farther than the seed said
   (it slid off the near side of an edge), try again from the nearest of the seed's four grid neighbours
   and keep that answer if it is consistent and nearer.
3. Run the decision ladder (section 7) and shade from the chosen source.
4. Write colour, and optionally the chosen depth to a second render target (for the XR depth layer).

All D3D11 state the passes touch is saved and restored around them (they run inside the runtime's
submit path), and every SRV is unbound before a texture becomes a render target.

---

## 7. The compose decision ladder, rule by rule

Definitions:
- `okF`, `okH`: the fresh / held candidate is consistent (miss under `tol`).
- `tol = 1.5 x depthTexel` target texels, where `depthTexel = max(1, targetWidth / depthWidth)`: a sample
  can only be as consistent as its depth (x1.3 under DLSS Ultra Quality). Run 7's 1-texel outlines were
  partly this.
- `bF`, `bH`: the candidate is foreground (mask sign, or nearer than the body threshold without a mask).
- `stale`: section 7.3.
- Debug tint (class number): the colour each rule paints with `afw debug on`. It is the single most
  useful instrument in this whole project.

In order (first match wins):

| # | Rule | Source | Tint |
|---|---|---|---|
| 0 | **Still weapon keeps its own shine** (run 21): both controllers still, the fresh eye sees foreground here, the held eye's own hands (held fixed in tracking space) land here at the same depth (within 3% + 0.005). No colour test. | held | 7 orange |
| 1 | **Hands and weapon from the fresh eye**: `okF && bF`. Both eyes show the hands at the same instant. Taken from the fresh eye's CLEAN image. | fresh | 0 green |
| 2 | **Hand parts the fresh eye cannot see** (runs 22, 23, 25): within 25% of either frame edge, or within four grid steps of the held image's own foreground while the hands are still or moved by grips: if the held eye's own hands land here and the fresh eye's frame does not contain that point (outside) or sees it HIDDEN behind something nearer (a thumb behind the palm from the other eye), keep the held eye's hands. | held | 4 yellow |
| 3 | **The held eye's own world**: `okH && !bH && !stale` and the fresh candidate is not clearly nearer. True stereo, its own shading. | held | 1 none |
| 4 | **Silhouette near-miss** (run 7): the held sample just misses at an edge while the fresh eye, 6 cm aside, sees PAST the edge to something farther. That farther surface is parallax, not the answer; keep the held near-miss. | held | 6 cyan |
| 5 | **Fresh world**: what moved, what the held image could not see. | fresh | 2 blue |
| 6 | **Held fallback**: held consistent but nothing else worked. | held | 3 red |
| 7 | **Near-miss beats fill** (run 6): neither candidate consistent, but the better WORLD one misses by under 6 texels (`afw nearmiss`). Thin structures (a grate slat 2-3 texels wide) leave both slightly over tolerance; the nearer miss is still the right surface. Hand candidates are excluded: near-misses at the edge of a real gap made a ghost ring. | either | 6 cyan |
| 8 | **Disocclusion fill**: nothing shows this point. | either | 5 magenta |

One-source rebuilds (no fresh depth, or a synthesized slot) use a reduced ladder: the held hands by the
body hypothesis, else the held world, else the fill.

### 7.1 Why the world comes from the held eye and the hands from the fresh eye

- The world barely moves between ticks except by camera motion, which the held eye can be carried
  through exactly with depth. Taking it from the held eye keeps true stereo (each eye's own viewpoint
  and its own view-dependent shading). Taking it from the fresh eye would make the two eyes share one
  eye's shading, and specular highlights would swap every other frame.
- The hands move by their own motion (controllers) between ticks, which only the fresh eye has at this
  instant. A held-eye-only warp can never see behind where the hand used to be.

### 7.2 Why the fresh candidate is tested against "clearly nearer"

`!(okF && tF < tH * (1 - staleTol))`: if the fresh eye has a consistent surface clearly nearer than the
held one at this target texel, something came in front (an NPC stepped in). The fresh eye wins.

### 7.3 The stale test

The held point, carried to this instant AS IF STATIC, projected into the FRESH view: if the fresh eye sees
PAST it (the fresh depth there is farther), the point is no longer there. It moved (an old hand, a weapon,
an NPC edge) and gives way.

Three refinements, each from a measured fault:
- **Neighbourhood minimum (run 7).** At a silhouette the projection lands a texel past the edge and the
  fresh eye sees the sky there. That is parallax, not motion. The test takes the NEAREST fresh depth over
  1-2 depth texels along the baseline and 1 across. A moved object leaves the whole neighbourhood.
- **Tolerance 0.015 relative, not 0.03 (run 18).** An NPC walking 10-20 cm in front of a wall kept her
  one-tick-old pixels at 0.03 (a trail). 0.015 was no worse on still captures. `afw stale`.
- **A foreground fresh sample cannot make the world stale (build 236).** The game draws the weapon on top
  even when it is geometrically behind a wall. Seeing a farther foreground at the projected point is
  OCCLUSION, not evidence that the wall moved. Without this, a valid held wall was rejected around the
  blade and replaced by the fill: striped hand-shaped outlines on the wall.

```hlsl
stale = !isFg(zF(uf)) && zn > m.z * (1.0 + prm3.w) + 0.01;
```

### 7.4 The fill

A true disocclusion (no source shows this point). Extend the BACKGROUND, never the near object:
- sample the seed maps at offsets of 4, 8, 16, 32, 64, 128 texels left and right along the ROW (the stereo
  and turn baselines are horizontal);
- take the FARTHEST covered seed;
- **only world seeds qualify (build 236).** Because the weapon draws on top even when it is behind a wall,
  "farthest" alone selected the weapon as background and stretched a second copy of it across the gap.
  Foreground identity outranks metric depth.

Tried and dropped: a "closest clearly-behind seed" fill. It ghosted the hands in 12 host cases (stretched
sheets and stale near seeds qualified as background).

### 7.5 Shading

`linSamp` (bilinear, clamped) at the refined source UV. Depth and classification reads are always
`pointSamp`. Never bilinear-filter depth across an edge.

---

## 8. Moving the world by the game's own matrices, and the four checks

The XR-pose world model handles head motion and body yaw but not walking. The game's matrices handle
everything the camera did, including walking. But a matrix from a hooked engine can be wrong in ways that
are hard to see (a mirrored axis, a flipped sign on c5, a record paired with the wrong image). So the
matrices are used only when four checks, each comparing two INDEPENDENT sources that must agree, pass on
this present. A refusal falls back to the XR model for this present only.

On the CPU, per rebuild (`matrix_world`):

- Build the target camera = the fresh camera moved by the XR offset between the fresh eye and the held
  eye (tracking delta rotated into the fresh view, then into the game's world axes, times the world
  scale).
- Precompute the inverse of the held image's clip rows `[A; B; W]` (xyz parts) by cross products, so the
  shader can recover the camera-relative point: `P = I * (nx*w - A.w, ny*w - B.w, w - W.w)` with
  `w = |depth| * uuPerUnit`. Moving the inverse out of the shader saved about 20% of the rebuild.
- `mD` = held camera minus target camera (from the two `c5`s and the XR offset).

The checks:

| Check | Compares | Limit | Why that limit |
|---|---|---|---|
| **basis** | each matrix's axes (Gram-Schmidt of its A, B, W rows) against the rotator recorded with that image | 75 deg | It exists for CONVENTIONS: a mirrored or swapped axis is 90-180 deg. The rotator is written 20-30 ms before the image; in a 500-600 deg/s stick turn that lag alone reads 10-23 deg (more for a snap turn). At 10 deg each refusal dropped the world to the XR model for a present: trails while turning (run 11). |
| **turn** | five far directions through the target and held matrices, against the same directions through the XR poses and the body yaw | `5 + 2 x |yaw per present|` deg | The recorded body yaw lags the rendered view by about twice the per-present yaw in a turn (run 11: 5.7-8.1 deg refusals at 4.8-5.7 deg per present). |
| **eye** | the same instant at half a metre: the target camera's offset through the matrix against the XR eye poses | 0.5 deg | A wrong eye offset is a stereo error; this one stays tight. |
| **camera** | the camera displacement implied by the `c5` pair, minus what the XR head motion explains | per present: 150 uu (a Blink or teleport); a flipped `c5` is a VOTE | What remains is the body's walking, which running makes large (8-28 uu per present). A fixed bound refused exactly while running (run 8: blur and jumps). A flipped `c5` is a permanent fault, so it is voted over presents where the body is nearly still (either reading under 8 uu): 28 flips in the last 32 still presents latch a refusal for the session. A session-long count let a long correct history outvote a fault that began later. |

The refusal log names the record ids, the camera writer, the write-to-capture time, and the angles per
axis for both records. That is how the basis refusals were diagnosed as a pure yaw lag of the rotator
(forward and right 1.0 deg apart, up 0.03 deg) instead of a convention fault.

Rule we learned: **never add hysteresis to a refusal.** A plan to require three refusals before switching
was rejected in review: a record that alternates bad and good would stay in matrix mode forever. Widen a
limit only on a measured cause; a refused record falls back at once.

---

## 9. The foreground (hands and weapon): the hardest part

### 9.1 Why it matters so much

Every rule in section 7 depends on knowing which pixels are the player's. Get one pixel wrong and:
- a world pixel treated as foreground gets the foreground's projection and motion: a near wall moves with
  the hands, or turns into a flat doubled patch;
- a foreground pixel treated as world is carried by the camera motion and taken from the held eye: the
  hand trails every turn, a sword tip pointed away goes flat and doubled.

Each eye alternates between its own native image and the rebuild every other frame, so any error in the
rebuilt hands flickers at half the display rate (72 Hz at 144). It does not need motion to be visible.

### 9.2 Attempt 1: a depth band (runs 3-7)

"Nearer than 0.30 units (about 0.69 m) is the body." From the run-6 capture: arms and weapon were at most
0.2 units, the world at least 0.6. It worked until:
- a close NPC's face fell inside the band: rebuilt as hands, split against the rest of the face;
- the far half of a blade pointed away fell outside it: rebuilt as world, trailing every turn;
- a wall nearer than the band was rebuilt as foreground.

It survives only as the fallback when no mask is available.

### 9.3 Attempt 2: a pre-foreground copy of the scene target (runs 8-10)

UE3 draws the first-person arms in a separate depth priority group with a **crushed viewport depth range
(MaxZ around 0.001)**, after the world. Idea: copy the scene target when that pass begins; any texel whose
depth changed afterwards was drawn by the foreground.

It never engaged in Dishonored:
- **Run 9:** the crushed viewport is SET while a different render target is still bound (about 48 crushed
  viewports per frame, none with the scene target bound at that moment: 870,720 refusals, 0 copies).
  Worse, the rebuild read "no copy" as "no foreground pass this frame", treated every image as having no
  arms, and reprojected the hands with the world's projection: the run-5 symptom came back through a new
  door. Fix: the viewport only ARMS the snapshot; it is taken at the first DRAW under it, and the mask is
  trusted only while the detector has produced a copy within the last 2 s.
- **Run 10:** slot 0 of the foreground pass is the game's A8R8G8B8 target, never the RGBA16F scene
  target. The arms' depth still reaches the scene target's alpha, so it must be bound in another MRT slot.
  Checking slots 1-3 did not find it either.

### 9.4 Attempt 3 (shipped): the DRAWN mask (runs 17-20)

**Every foreground draw is issued a second time** into a mask render target:
- from inside the D3D9 draw detour, immediately after the game's own draw, so the state is exactly what
  was drawn (the weapon attachment sets its own constants);
- the game's own vertex shader and depth test (`ZFUNC LESSEQUAL`: the draw already wrote its depth, and
  the identical draw lands on it exactly), no depth or stencil writes, no blending;
- a hand-assembled constant pixel shader (`def c0, 1,1,1,1; mov oC0, c0`). A `vs_3_0` must be paired with a
  `ps_3_0`, anything older with `ps_2_0`, so the version token is chosen from the bound vertex shader's
  bytecode;
- render targets 1-3 unbound for the redraw, viewport re-set (a render-target change resets it), every
  touched state restored afterwards through the ORIGINAL setters (so the mod's own hooks do not see them);
- six fenced shared D3D9-to-D3D11 slots at the render size, keyed by the capture serial like the depth.

The capture signs the per-eye depth with it: `depth = (alpha > 0 && mask > 0.5) ? -alpha : alpha`.

Three follow-ups made it reliable:
- **Run 18: an EMPTY mask is not evidence of "no hands".** Run 17's redraw never actually ran, every mask
  was empty, and the hands became world (constant flicker). A mask with zero draws in it is now
  "unknown", and the depth band decides.
- **Run 19: classify at the GAME's draw.** The mod's own hands code widens the crushed viewport to the
  full depth range before it draws its split hand meshes. At the draw detour the draw no longer looked
  like foreground (0 candidates in 5 s while the projection instrument counted about 1000). The decision
  is now made when the game's draw ENTERS the hook, before any mod code changes state, and every piece
  drawn inside that game draw inherits it.
- **Run 20: some foreground is drawn with the full depth range.** In certain spots (and on landing) the
  game draws the held weapon without the crushed viewport. The mod's hands code, which already knows
  which meshes are the player's arms, hands and weapon, now MARKS its own draws as foreground.

A candidate must be at least 512 wide (excludes small offscreen passes using a crushed range).

Lesson for any engine: **identify the first-person pass by what draws it, and confirm it by making it
move**, not by a depth number or by which render target happens to be bound.

### 9.5 The foreground's projection: a constant gain (runs 5, 6, 12-14)

The run-5 symptom: the hands and weapon showed a smaller copy inside a jittering full-size outline, with
nothing moving. Each eye alternated between its own true hands and the other eye's hands reprojected
slightly wrong.

Measured offline from run-6 captures by stereo block matching the two native eyes against their depth:
- hand and weapon pixels (0.12-0.46 m) carry **0.903-0.935x** the disparity their depth predicts, in
  every present, both directions, with and without DLAA;
- world surfaces from 0.93 m to 70 m carry 0.95-1.07x (within half a pixel);
- the ratio is flat across depth, so it is a gain, not an offset.

At first that matched `tan(103.2/2) / tan(108.07/2)`: the camera FOV (108.07) against the mod's projection
FOV (103), so the theory was "the arms are drawn at the camera's FOV". Later runs falsified the theory
while keeping the number:
- an instrument (`fgproj:`) reading the horizontal FOV straight off each draw's own projection constants
  (`2 * atan(1 / |column 0|)` of c0..c3), binned for foreground draws vs world draws: **both 103.0** in every
  window, with the arms' lens forced on or off;
- the replay of a capture taken with the arms at 103 is best when the foreground is reprojected at
  108.07 (2.10% of the hand band differing) and worst at the true 103 (12.46%).

So it is a constant gain on the foreground, not a FOV. The most likely physical cause is that the
foreground pass's depth in the scene alpha is about 9% off its geometry. Not proven. Shipped:
`[Stereo] AfwForegroundGain = 0.911`, applied as `tan(fg/2) = tan(world/2) / gain`, independent of the
headset. Foreground texels use these tangents in both the source and the target.

The pitfall: the first feed for the foreground FOV was the camera's FOV sensor. In a merchant
conversation the game zoomed its camera to 23.4 deg while the scene stayed at 103, and every texel inside
the depth band (the counter, the merchant) was reprojected with 23-degree tangents (run 7). The feed is
now taken only while the mod's FOV lever owns plain gameplay; otherwise 0 (one projection everywhere).

**For a port: measure first.** Take two native eyes, block-match their foreground pixels, compute the
disparity ratio against what the depth predicts. If it is 1.0, you need no foreground projection at all.
If the viewmodel truly has its own FOV (common in shooters), you need its tangents.

### 9.6 Shading on a shiny weapon (run 21)

The held eye takes the hands from the fresh eye, whose view-dependent highlights differ. A shiny blade
swapped its reflection every frame in both eyes (the matte hand did not). An "own hands with a colour
agreement test" option gained almost nothing (hand mismatch 1.64% to 1.60%) and lagged a slowly moving
weapon by 25 px in the host test, so it ships off.

What worked: **while both controllers are still**, keep the held eye's own weapon pixels wherever the
fresh eye puts the same surface at the same depth, with NO colour test (a shiny blade never passes one).
Moving, the fresh eye supplies it as before.

Stillness detector: a 32-sample ring of both grips; compare the newest sample against the newest one at
least 50 ms older; still when both hands are under **6 cm/s and 12 deg/s**.

### 9.7 Hand parts the fresh eye cannot see (runs 22, 23, 25)

- **Edges (run 22).** At hand distance the two eye frames are offset by about a tenth of the width. Near
  the left and right edges the fresh frame does not contain every part of the arm the held eye should
  show, so those texels fell to the world or the fill: parts of the arm vanished every other frame. Rule:
  within 25% of either edge, keep the held eye's own hands where the fresh eye's projection of that point
  is outside its frame.
- **Self-occlusion (run 23).** From the other eye, a thumb can be hidden behind the palm. Rule: near the
  held image's own foreground, keep the held eye's hands where the fresh eye sees that point hidden behind
  something nearer.
- **While moving (run 25).** Those rules needed the hands still (the held eye's hands are where its image
  drew them). Each image already carried its grips, so the held eye's foreground is now moved RIGIDLY with
  the nearer grip, from the held image's grip pose to the fresh image's: `R = Rb * Ra^T`, origin `a`,
  destination `b`. Reach 1.2 m with the drawn mask (the whole weapon), 30 cm without it (without a mask the
  "foreground" can include nearby walls and tables, which then moved with the hands).

### 9.8 The weapon in a wall (run 24, build 236)

The game draws the weapon on top of a wall it is pushed into (crushed depth). Three separate rules had to
learn that foreground identity outranks metric depth:
1. seed maps: foreground in the near half of the depth range (section 6);
2. the fill: only world seeds may extend the background (section 7.4);
3. the stale test: a foreground fresh sample cannot reject a held world surface (section 7.3).

Headset-accepted on build 239/242.

### 9.9 The hands slid opposite to head sway (builds 233-242)

With a stable world, moving the head sideways while looking at the sword made the hands slide 1-2
inches the opposite way. Capture analysis (feature tracking on native hand patches) showed the NATIVE
hands, not the rebuild, were placed with a stale head sample: the mod's own hand meshes were posed with a
fixed pose lag instead of the head sample of the view they were drawn into. Fixed by posing the hands from
the matched view's own head sample (`PoseFromView`), with ties between views at nearly the same position
broken by comparing all three rendered camera axes against the record's rotator. Accepted in build 242.

General lesson: **anything the mod draws into the scene must use exactly the head sample of the view it
is drawn into.** AFW makes a mismatch visible, because the rebuild assumes the native image is
self-consistent.

---

## 10. Submission, fallbacks and thread safety

### The held-eye path at submit (present thread)

```
if stereo frame && AFW enabled && pair pacing off:
    fresh = eye of this present's tag; held = 1 - fresh
    if afw::has_held(held):                        # checked BEFORE acquiring: never release an image unwritten
        acquire + wait the held swapchain image
        ok = afw::warp_held(held, fresh, freshSerial, image, w, h, tanH, tanV, &pose, &why)
        if ok:  projView[held].pose = pose         # the fresh generation's held-eye view pose
        else:   afw::copy_held(held, image)        # the held image as it is (rotation-only), or the fresh one
        release
if !heldWarped && heldBodyYaw on:
    rotate projView[held].pose by Ry(+d) about the fresh eye   # the stick/snap yaw fallback, exact for rotation
```

### The freshness guard

The rebuild refuses unless the fresh record is the newest capture (`seq == g_seq`) AND its grab serial is
the one the capture delivered THIS present. The first version compared record order only and accepted a
stale record (found by the adversarial review).

### The epoch

Any thread that changes what a held image means (warp toggled, method left, a setting that changes the
geometry) bumps an atomic epoch. The render thread drops both records when it sees a new value. Records
are never touched off the render thread.

### Fail soft everywhere

- Shader compile failure, missing `d3dcompiler_47.dll`, a D3D11 object refused: log it once with the
  reason, and the held eye stays rotation-only for the session.
- No depth for either image, no seed maps, no render target: refuse with a reason, counted on the beat
  line, and the caller copies the held image.
- A render-size change (DLSS on/off resets the device): every texture cached by size re-reads the real
  size from the texture itself (run 26: a pending clean-image slot kept its old size numbers after a
  swap, `CopyResource` refused silently, and a stale image circulated until restart).

### Never stall a VR frame

Every cross-API fence is polled once, never waited on. A not-ready fence means "not this time".

### The GPU timer

A ring of six timestamp-disjoint query sets around the three passes, read with `DONOTFLUSH`. Timing is an
instrument, never a condition: a refusal only blanks the number on the beat line.

---

## 11. Constants and their provenance

| Constant | Value | Where it came from |
|---|---|---|
| Seed grid step | 2 source texels | cost table (section 12); step 4 misses a one-pixel hand ring |
| Seed map size | target / 2 per axis | cost table |
| Sheet threshold | 1/9 of nominal source area per texel | host tests |
| Refinement steps | 3 (4 for the body hypothesis) | host tests |
| Consistency tolerance | 1.5 x depth texel | run 7 (upscaled depth) |
| Near-miss | 6 texels, world only | run 6 grate capture |
| Stale tolerance | 0.015 relative + 0.01 units | run 18 replay |
| Fill reach | 4..128 texels along the row, farthest WORLD seed | run 6, build 236 |
| Foreground gain | 0.911 | runs 6 and 14, two captures at different camera FOVs |
| Depth band (fallback) | 0.30 units (~0.69 m) | run-6 capture |
| Edge band | 25% of width from each side | run 22 |
| Held-hand reach | 1.2 m with the mask, 0.30 m without | runs 11, 25 |
| Stillness | 6 cm/s and 12 deg/s over 50 ms | run 21 |
| Held-UI threshold | 0.006 per channel | run 15 |
| Basis limit | 75 deg | run 11 |
| Turn limit | 5 + 2 x yaw per present | run 11 |
| Eye limit | 0.5 deg | design |
| Camera jump | 150 uu per present; flip vote 28 of last 32 still presents | run 8 |
| Metres per depth unit | 250 uu/unit / 108 uu/m = 2.315 | motion-vector calibration on the simulator |
| Pose history | 8 located view sets | AER run 1 |

---

## 12. Performance

Measured on an RTX 4070 Ti SUPER, eye target 2750x2850, host test (GPU timestamps, excluding the per-eye
depth copies):

| Grid step | Seed maps | Mean per rebuild | Host suite |
|---|---|---|---|
| 2 | half | **1.48-1.52 ms** | all pass |
| 4 | half | 0.97-1.02 ms | misses a one-pixel hand ring |
| 4 | full | 1.32-1.65 ms | misses a one-pixel hand ring |
| 3 | full | 1.84 ms | misses a one-pixel hand ring |
| 2 | full | 2.47 ms | all pass |

- The fixed-seed predecessor cost 3.05 ms (34 dependent depth fetches per world pixel).
- In game (run 5): 1.75-2.57 ms mean, 5.39 ms max. Read the `afw/warp: beat ... GPU` figure for the real
  cost; host numbers are informational.
- The D3D9 depth copy: 0.311 ms mean, 8.38 ms peak (the peak is a stall; keep fences non-blocking).
- Budget at 144 Hz is 6.94 ms per frame. The rebuild is about a quarter of it.
- A diagnostic capture writes about 175 MB per present at these sizes (2.8 GB for 16 presents) and
  stalls the frame on readbacks. Check free disk space before capturing; a full disk silently truncated
  one capture.

Pacing: when the game cannot reach the headset rate, unfilled slots go to the runtime's own reprojection
(Virtual Desktop's SSW on Quest). SSW works on decoded video with block motion and no depth: clean
standing and walking, smeared when running, the HUD warped with the world. That is what section 13's MSW
addresses.

---

## 13. Optional extras: the XR depth layer and the mod's own spacewarp (MSW)

### The XR depth layer (`XR_KHR_composition_layer_depth`)

- Must be enabled at `xrCreateInstance`, so it is an ini key read before the instance exists (default off),
  plus a live on/off.
- A depth swapchain per eye (D32_FLOAT or D16_UNORM, whichever the runtime lists).
- Each eye's depth is what that eye SHOWS: the rebuilt eye's from the compose's second render target (the
  chosen candidate's target-view depth), the fresh eye's from its own snapshot. Standard (not reversed)
  depth for near 0.05 m, far 1000 m; the sky sits at far.
- **Both eyes or neither**: a layer with depth on one eye only is reprojected two different ways.
- Host: within 3% on 100% of hand and world pixels; the control (the held eye's own stale depth) is at
  71% / 81%.
- Whether Virtual Desktop's SSW actually uses submitted depth is undocumented (VDXR forwards it to OVR as
  `EyeFovDepth`). Unmeasured.

### MSW: the mod fills missed display slots itself

- A thread owns the frame loop whenever the Present hook does not (a recursive mutex spans the hook's XR
  and D3D11 work; the thread `try_lock`s it).
- It rebuilds each eye from its OWN last image and depth for the slot's display time, using the same
  shader (one-source ladder), grid step 4 (a slot moves the image by millimetres to centimetres, so a
  coarse seed converges).
- Only TRANSLATION is synthesized in the pose: the image keeps its orientation; the head's rotation to
  the slot is the compositor's, which it reprojects exactly. The extrapolated body turn and walk go into
  the WORLD pixels only (run 10: putting the turn into the submitted pose turned the hands too).
- Body motion is measured between the two newest images on the XrTime timeline of their real
  submissions, with each image's own head rotation removed from its rendered basis. Capture arrival time
  measured delivery stalls, not game motion.
- The HUD stays as separate quad layers so the compositor keeps it crisp.
- A half-rate lock (real, synthesized, real, ...) is the default when the game cannot hold the full rate:
  a successful real stereo submit owes one synthetic slot, serviced under the same mutex by the worker or
  the next Present, whichever gets there first.
- Engages only when the game's own frame time exceeds 1.3 display periods (run 9: it throttled a
  106-135 fps game to 72 + 72).
- **Guards** (from the Cyberpunk VR frame-generation review): a slot whose two source images straddle a
  jump (camera over 3000 uu/s, or body turn over 1000 deg/s: a Blink, a snap turn, a cut) re-submits the
  last real frame instead of synthesizing; otherwise the turn is clamped to 25 deg per synthesized eye
  (an unbounded extrapolation reached 382 deg once). A "stick stop" halts turn extrapolation as soon as
  the right stick the game receives returns to zero (the images still show the turn for a frame after the
  stick is released). The ceilings are not measured; the guard line logs each window's maxima so a log
  can set them.

Status: MSW improves on SSW but has open faults (a one-frame world ghost on stick turns; hand jitter on
head sweeps). Treat it as a second project after AFW is solid.

---

## 14. Instruments: how every fault was found

This project's rule: **an instrument that cannot fail its own hypothesis is not evidence.** Several early
"passes" were retracted because the test could not have shown the fault.

### 14.1 The beat line (every 3 s)

One line that accounts for every present: rebuilds by kind (full = both sources, temporal only, fresh
only), every refusal by reason (no fresh image, not captured this present, no depth, no target, no seeds,
not ready), depth copies (taken at capture, taken late, missed), the world model (matrices used, refused
by basis / turn / eye / camera with the worst value of each), the foreground mask (rebuilds with it,
images with/without a foreground pass, mask unknown), the GPU time. Separate lines for the drawn mask,
the still-weapon rule, the held hands and the clean sources.

Every counter says what would make it move, and a zero that is expected says so on the line. Run 9's
broken mask printed `images with a foreground pass 0, without 415` the whole time; it was only read after
a wasted headset run. Read the beat line BEFORE the headset.

### 14.2 The debug tint

`afw debug on` tints the HELD eye only, by the rule that produced each texel (section 7 table). Every
visual fault was classified by looking at which colour it was: the grate's white dots were magenta (the
fill), run 7's edge dots blue and magenta, the wall stripes magenta.

### 14.3 Frame captures

A button and a command (`afw dump [n]`) write N consecutive presents (default 16), starting 5 s after the
press, to a local folder. Per present: the fresh eye's native colour and depth, the held eye's colour and
depth, both clean images, the rebuilt held eye, and a text header with both full records (poses, both
targets, the matrix, c5, the rotator, record id, writer, write and capture times, DLSS jitter, body yaw,
grips) and every switch. Raw rows, tightly packed. Local only: it is game output.

The ground truth for a rebuild `pNN_rebuilt` is `p(NN+1)_fresh`: the same eye, natively rendered, one
present later. Only STILL frames are comparable: with the head moving 0.05-0.15 deg per tick the score
reads 2-15% "differ", which is real motion, not error.

### 14.4 The replay tool

Runs the PRODUCTION shader (the same `afw_warp.cpp`) on a capture, with every lever overridable
(foreground FOV, stale tolerance, clean sources, edge hands, stillness, held hands), and scores each
rebuild against the next native frame, or writes tinted images. Every fix in runs 6-28 was verified on
the real captures before it went to the headset.

Traps: the replay's default foreground setting disabled the correction even when the capture header said
it was on (pass it explicitly); stillness is not recorded per frame (force it); its old "near band" score
counted signed (negative) foreground depth as world.

### 14.5 Host tests (ray-traced, with negative controls)

A D3D11 host program that runs the production shaders against a ray-traced synthetic scene: a far wall, a
near pillar, a thin bar fixed in the WORLD, and a "hand" quad fixed in TRACKING space. Each pixel's colour
ENCODES the surface point it shows (red/green = coordinates on that surface, blue = 1 on the hand), with
linear depth in alpha like the game's target. The held image is traced at the old instant, the fresh at
the new one, and the truth is the held eye traced at the new instant. Each case scores:
- **ghost**: the rebuild shows the hand where the truth does not;
- **missing**: the truth shows the hand where the rebuild does not;
- **wrong**: a world pixel showing another world surface where some source did show the right one;
- **error**: on agreeing pixels, how far the shown point is from the true one, in pixels.

Every fix adds a case AND a negative control that runs the same motion with the lever off and must show
the fault. The suite grew from 7 to 55 cases. Colour-based rules must be off in the host (the colours are
coordinates).

Retracted early on: a 7/7 pass on a flat scene with no occlusion (it could not fail on the ghost), and a
16/16 pass whose scenes had no thin or near occluders and no stale-record case.

### 14.6 The adversarial review

Before each round of headset testing, a separate reviewer tried to break the change on the host. It
found the thin-bar, thin-object and moved-weapon failures, the stale-record acceptance, and that the
planned run-5 discriminators could not tell a depth gain, an eye offset and a foreground projection apart
(for parallel eyes, disparity is `f B / Z`: all three produce the same disparity-gain error). It also
caught a rollout that changed several render behaviours at once.

### 14.7 Process rules that saved time

- One behavioural change per build, one named question per headset run.
- Every new render lever ships with a live on/off (a console word and a UI checkbox), so the tester can
  A/B in one session.
- Measure before theorising: read the log and the captures already on disk before proposing a cause.
- Prefer a falsifiable prediction over another capture: every fix states what the log and the headset
  should show if it worked, and what would refute it.
- Retain the reason an earlier theory failed (the FOV theory of 9.5 kept its number, lost its mechanism).

---

## 15. Every trap we paid for

1. **Fixed pose lag under alternating eyes** lands one eye a locate stale in position. Submit each image
   with its own generation's pose (4.2).
2. **Depth looked up late from a shared ring** fell back 60-70% of the time. Copy per eye at capture (4.4).
3. **The held eye alone cannot see behind a moved hand.** Two sources (7.1).
4. **Fixed seed depths miss thin and near geometry.** Depth-tested seed maps (6).
5. **Stale records accepted** because freshness compared order, not the present's serial (10).
6. **A depth band is not a foreground classifier** (9.2).
7. **"No copy" read as "no foreground"** when the detector had never once produced a copy (9.3). Absence
   of output from an unproven instrument is evidence of nothing.
8. **The pass is not where you think**: the crushed viewport is set before the target is bound; the arms
   draw into a different MRT slot (9.3).
9. **An empty mask is not "no hands"** (9.4).
10. **Your own hooks change the state you classify on**: the hands code widened the viewport before the
    draw reached the detour (9.4).
11. **The game sometimes draws the weapon without the marker you key on** (9.4).
12. **A plausible FOV explanation for a measured gain** was wrong; the number was right (9.5).
13. **Feeding a sensor that tracks the camera** put 23-degree tangents on a merchant (9.5).
14. **The mod's overlays ride the hands into the other eye**: use clean images, or quad layers (4.8).
15. **The matrix checks refused exactly while running and turning** because their limits ignored the lag
    of the cross-check source (8). Widen on a measured cause, never add hysteresis.
16. **Silhouette parallax read as motion** in the stale test (7.3).
17. **Foreground drawn on top of geometry behind it** broke seeds, fill and stale test separately (9.8).
18. **Render-size change** left a cached texture of the wrong size; `CopyResource` refuses silently (10).
19. **The constant buffer is declared in three places** (the HLSL `cbuffer`, the C++ struct with a
    `static_assert(sizeof == N * 16)`, and the buffer's `ByteWidth`). A too-small `ByteWidth` silently
    zeroes the new fields (one run lost an hour to it).
20. **Depth and colour sizes differ under an upscaler**: any ad-hoc analysis must handle it.
21. **DLSS/FSR on the hands**: with camera-only motion vectors, the hands' history is wrong whenever they
    move. Feed the foreground mask into the upscaler's "trust current colour" mask (DLSS
    BiasCurrentColorMask, FSR reactive mask). Under AFW an eye's history is two ticks old, so any object
    vectors need doubling.
22. **Don't stack runtime motion smoothing on AFW** (PureDark's note, confirmed in spirit by our SSW
    results).
23. **Native hand placement with the wrong head sample** looks like a rebuild fault (9.9).
24. **A range check is not a read guard**: a device reset unmapped a page between the check and the read
    (a crash in the hands code, not AFW). SEH-guard raw engine reads on paths that run near a reset.
25. **Readback captures stall the game** and can fill the disk: they are diagnostics, never a measurement
    of timing.
26. **The first frame after a jump**: under AFW the two eyes' images come from different presents, so
    after a Blink or a cut one eye's image is from before it. MSW holds the last real frame there; AFW
    itself relies on the camera-jump refusal (150 uu) and the fresh eye.

---

## 16. What is still open

- **A world band beside the hands during stick turns.** A fast turn uncovers world that was behind the
  hands in the held image and is outside or behind the hands in the fresh eye too. Neither source has it;
  it shows as fill and held fallback. Needs a third source (a reprojected background history).
- **The foreground gain's physical cause** (0.911). Most likely the foreground pass's alpha depth is
  about 9% off its geometry. A foreground depth that does not depend on the scene alpha (the mask redraw
  writing its own depth) would remove the constant.
- **Translucent effects over the hands** have no depth of their own and take the surface behind them
  (PureDark lists the same: volumetrics, hair).
- **NPCs that moved between images** keep a tick of lag in the held eye's world where the stale test does
  not catch them.
- **MSW**: a one-frame world ghost on stick turns, pacing unevenness at high frame rates.

---

## 17. Porting to Dying Light: a checklist

Dying Light runs on Techland's Chrome Engine (Direct3D 11 for the original; check which renderer the
build you target uses). Nothing about Dishonored's addresses, offsets or render passes carries over. The
algorithm does. Treat each step below as something to prove in your engine before building on it.

### Step 0: the frame contract

- [ ] Find the point where the engine renders one view (the equivalent of UE3's viewport draw) and a way
      to render a view from an offset camera. You need ONE render per tick with a per-eye camera, not two.
- [ ] Per-eye culling: does the engine cull from the camera you set? A right eye culled with the left
      eye's frustum shows popping at the right edge.
- [ ] Decide the eye on the game thread by strict alternation; carry it to the present with a tag (never
      infer it from timing). Restart on the left after any non-stereo tick.
- [ ] Every present is an XR frame. Submit the fresh eye with the exact head sample it was rendered from
      (generation-labelled locate history), and keep both eyes' view poses of that generation.

### Step 1: depth

- [ ] Find a readable depth for each rendered image. On D3D11 the hardware depth buffer is usually a
      typeless texture you can create an SRV on (R24G8 / R32 typeless). That is easier than Dishonored's
      alpha trick, but:
  - it is NON-LINEAR device depth: linearise it with that frame's projection (check for reversed Z: many
    modern engines use it);
  - check whether the engine uses an infinite far plane;
  - confirm what the depth contains at the time you copy it (after the opaque pass? after the viewmodel?
    the viewmodel often draws with a separate depth range or a depth clear).
- [ ] Prove the transport: read a grid of texels at the source and at your copy on the same frame and log
      whether they are identical.
- [ ] Copy each eye's depth at capture into its own texture. Key everything by a per-present serial.
- [ ] Calibrate metres per depth unit against something known (a doorway, the player's height) or from
      the projection matrix directly if you linearise from it.

### Step 2: the game camera per image

- [ ] Record per image: the view-projection used for the world (ideally camera-relative), the camera
      world position (watch the sign), and an independent orientation source to cross-check it.
- [ ] Record the body (stick) yaw per image, and its sign convention against OpenXR's.
- [ ] Write the four checks (section 8) before trusting the matrices; log every refusal with its axis
      and record ids.

### Step 3: the foreground

- [ ] Identify the first-person pass (arms, weapon, held items) by what draws it. Confirm by making it
      MOVE (toggle it off, offset it) and seeing exactly those pixels change.
- [ ] Build a drawn mask: redraw each viewmodel draw into a mask target with a constant pixel shader and
      the game's own vertex shader and depth test. On D3D11, a second draw with an extra render target or
      a separate pass inside your draw hook does this; save and restore state.
- [ ] Classify at the game's draw, before any of your own code changes state.
- [ ] Treat an empty mask as unknown, never as "no hands".
- [ ] Measure the foreground's projection: block-match the two native eyes' viewmodel pixels and compare
      their disparity with what depth predicts. A shooter viewmodel often HAS its own FOV; if so, feed its
      tangents (and only during plain gameplay, not in zooms or cutscenes).
- [ ] Check whether the viewmodel is drawn on top of geometry it is inside (weapon in a wall). If yes, all
      three "foreground outranks depth" rules (9.8) apply.
- [ ] Record the controller grips per image, matched by generation.

### Step 4: the rebuild

- [ ] Port the three passes (sections 6-7). Start with the fresh-source rules (1, 5) and the held world
      (3) plus the fill; add the stale test; then the hand rules one at a time, each with a host case and
      a negative control.
- [ ] Keep the constant buffer layout in one header shared by the HLSL and the C++ if you can; otherwise
      `static_assert` the struct size and derive `ByteWidth` from it.
- [ ] Implement the fallbacks first: has-held check before acquire, plain copy on refusal, body-yaw
      rotation of the held pose.
- [ ] Add the debug tint on day one.

### Step 5: instruments before the headset

- [ ] A beat line that accounts for every present and every refusal with a reason.
- [ ] A capture button (N consecutive presents: both images, both depths, the rebuild, both records).
- [ ] A replay tool running the production shader on captures.
- [ ] A ray-traced host test with the hand fixed in tracking space and the world fixed in the world, and a
      negative control per fix.

### Step 6: the things that will be different in Dying Light

- **Dynamic resolution and upscalers**: depth at the render size, colour at the output size. Work in UV
  and scale tolerances by the depth texel.
- **Parkour camera motion**: large, fast camera translation and roll. The camera check's per-present jump
  limit and the turn limit will need re-measuring; read the refusal maxima from the log first.
- **Head bob and camera shake** applied after the camera write: the cross-check source (your recorded
  rotator) will lag or differ. Size the limits from logged worst values, never guess.
- **Volumetric fog and particles**: no depth of their own; expect artifacts around the hands and on thin
  structures in fog, as PureDark reports.
- **Night, flashlight and UV light**: view-dependent lighting from a light attached to the camera may
  differ between eyes; the held-eye world keeps its own shading, which is correct.
- **TAA in the engine**: under alternate eyes each eye's history is two ticks old. If the engine's own TAA
  runs per eye with a shared history, it must be split per eye or disabled, and any object motion vectors
  doubled.

---

## Appendix A: the compose shader, annotated

Condensed from `afw_warp.cpp` (the real one carries the matrix model, the MSW hand rows and the held-UI
overlay as well). `prm*` fields are switches and tolerances from the constant buffer.

```hlsl
// Signed depth: negative = foreground (the mask), 0 = sky -> far.
float zH(float2 uv) { float z = heldDepth.SampleLevel(pointSamp, uv, 0).r;  return z != 0 ? z : 60000; }
float zF(float2 uv) { float z = freshDepth.SampleLevel(pointSamp, uv, 0).r; return z != 0 ? z : 60000; }
bool  isFg(float z) { return maskOn ? z < 0 : (fgDepthLimit > 0 && abs(z) < fgDepthLimit); }

// Fixed-point refine from a seed: s converges to the source texel that lands on target t.
float2 refineF(float2 t, float2 s, out float zt, out float err) {
    float3 m;
    [unroll] for (int i = 0; i < 3; ++i) { m = mapF(s, zF(s)); s = saturate(s + (t - ndcUV(m.xy))); }
    m = mapF(s, zF(s)); zt = m.z;
    err = m.z > 0 ? length((ndcUV(m.xy) - t) * targetSize) : 1e9;   // miss in target texels
    return s;
}

float4 compose(float2 t) {
    // 1. Seeds, refine, edge rescue (both sources).
    float4 kF = seedF.Sample(t);  sF = refineF(t, kF.a > 0 ? kF.xy : t, tF, eF);
    if (kF.a > 0 && (kF.a < 0.75 || tF > seedDepth(kF) * 1.05 + 0.01)) {     // sheet, or slid off the near side
        float2 sa = refineF(t, nearestGridNeighbour(kF.xy), ta, ea);
        if (ea < tol && (!(eF < tol) || ta < tF)) { sF = sa; tF = ta; eF = ea; }
    }
    // ... the same for the held source (refineH uses mapH: game matrices or XR poses + body yaw) ...
    bool okF = eF < tol, okH = eH < tol;
    bool bF = maskOn ? zF(sF) < 0 : tF < bodyDepth;
    bool bH = maskOn ? zH(sH) < 0 : tH < bodyDepth;

    // 0. Still weapon: the held eye's own shading where the fresh eye agrees on surface and depth.
    if (handsStill && okF && bF) {
        float2 sb = solveHb(t, zb, eb);                       // held hands fixed in tracking space
        if (eb < tol && isFg(zH(sb)) && abs(zb - tF) < 0.03 * tF + 0.005) return held(sb, 7);
    }
    // 1. Hands now, from the fresh eye's clean image.
    if (okF && bF) return freshClean(sF, 0);
    // 2. Hand parts the fresh eye cannot see (outside its frame, or hidden behind something nearer).
    if (edgeHands && (nearEdge(t) || nearHeldForeground(t))) {
        float2 sb = solveHb(t, zb, eb);                       // moved by the grips when available
        if (eb < tol && isFg(zH(sb))) {
            float3 m = projectIntoFresh(t, zb);
            bool outside = !inFrame(m);
            bool hidden  = !outside && abs(zF(ndcUV(m.xy))) < m.z * (1 - staleTol) - 0.005;
            if (outside || hidden) return held(sb, 4);
        }
    }
    // Stale: the held point, carried as static, is seen THROUGH by the fresh eye (it moved).
    bool stale = false;
    if (eH < nearMiss) {
        float3 m = projectIntoFresh(t, tH);
        if (inFrame(m)) {
            float zn = nearestFreshDepthAround(ndcUV(m.xy));  // 1-2 texels along the baseline, 1 across
            stale = !isFg(zF(ndcUV(m.xy))) && zn > m.z * (1 + staleTol) + 0.01;
        }
    }
    // 3. The held eye's own world.
    if (okH && !bH && !stale && !(okF && tF < tH * (1 - staleTol))) return held(sH, 1);
    // 4. Silhouette: keep the held near-miss over a farther fresh surface (parallax).
    if (!okH && !stale && !bH && eH < nearMiss && okF && tF > tH * (1 + staleTol)) return held(sH, 6);
    // 5. Fresh world (moved, or uncovered).
    if (okF) return fresh(sF, 2);
    // 6. Held fallback.
    if (okH && !stale) return held(sH, 3);
    // 7. Near-miss beats fill (world surfaces only).
    float mF = !bF ? eF : 1e9, mH = (stale || bH) ? 1e9 : eH;
    if (min(mF, mH) < nearMiss) return mF <= mH ? fresh(sF, 6) : held(sH, 6);
    // 8. Fill: the farthest WORLD seed within 128 texels along the row.
    return fill(t);
}
```

Seed-map vertex shader, condensed:

```hlsl
MOut vsmesh(uint id : SV_VertexID) {
    uint cell = id / 6, k = id % 6;                          // two triangles per grid cell
    uint2 c = uint2(cell % cellsPerRow, cell / cellsPerRow);
    uint2 off = k==0 ? uint2(0,0) : k==1 ? uint2(1,0) : k==2 ? uint2(0,1)
              : k==3 ? uint2(1,0) : k==4 ? uint2(1,1) : uint2(0,1);
    float2 s = (min(float2(c + off) * gridStep, srcSize - 1) + 0.5) / srcSize;
    float  zs = isFresh ? zF(s) : zH(s);
    float3 m  = isFresh ? mapF(s, zs) : mapH(s, zs);         // into the TARGET view
    float  dz = m.z / (m.z + 1);
    dz = isFg(zs) ? 0.5 * dz : 0.5 + 0.5 * dz;               // the foreground always wins, as the game draws it
    o.pos = (m.z > 0 && all(abs(m.xy) < 8)) ? float4(m.xy, dz, 1) : float4(0, 0, -1, 1);
    o.src = float3(s, m.z);
}
float4 psmesh(MOut i) : SV_Target {                          // flag stretched sheets across depth breaks
    float2 ax = ddx(i.src.xy) * srcSize, ay = ddy(i.src.xy) * srcSize;
    float area = abs(ax.x * ay.y - ax.y * ay.x);
    return float4(i.src.xy, i.src.z / (i.src.z + 1), area < nominalArea / 9 ? 0.5 : 1.0);
}
```

---

## Appendix B: the run history in one table

Each row is one headset run (or one capture analysis) and what it changed. "Run" numbers are the AFW
playtest sequence on the dev rig (144 Hz, Quest via Virtual Desktop).

| Run | Symptom | Cause found | Change |
|---|---|---|---|
| AER 1 | hands grow/shrink on fast head turns | fixed pose lag landed the right eye a locate stale | exact generation pose per image |
| 1-2 | AFW reaches 144/s; stick turns "zoom"; weapon drifts | held image lacks the game's yaw; rotation-only reprojection | held-eye pose rotated by body yaw |
| 3 | hands ghost on stick turns, drift on head turns | whole-image yaw rotates body-attached content | per-pixel depth warp, world/body split |
| 4 | hands still ghost; uneven motion | depth looked up late (60-70% fallbacks); held eye cannot see behind the hand | per-eye depth at capture; two-source rebuild |
| review | thin bar lost, thin object lost, moved weapon ghost, stale record accepted | fixed seed depths, order-only freshness | depth-tested seed maps, serial+epoch, stale test, independent matrix checks |
| 5 | hands: small copy in a jittering outline; grate holes white | (classified in run 6) | evidence build: captures, replay, refusal detail, fill tint |
| 6 | (captures) | foreground disparity gain 0.911; grate dots = fill | foreground tangents; near-miss beats fill |
| 7 | 1-texel outlines; sword shine; merchant FOV | silhouette parallax read as stale; upscaled depth; FOV sensor in a zoom | neighbourhood stale test; tolerance by depth texel; FOV fed only in gameplay |
| 8 | far sword tip / near wall flat and doubled; running blurs | depth band classifier; camera check refused while running | pre-foreground copy mask; c5 flip vote; XR depth layer |
| 9 | run-5 symptom again | the mask never engaged and "no copy" meant "no hands" | arm on viewport, copy at first draw; trust only a live detector |
| 10 | (log) | foreground draws into another target slot | MRT slots checked (still not found) |
| 11 | trails while turning | basis/turn limits below the rotator's lag | 75 deg basis, 5 + 2x yaw turn limit, one-source fill |
| 12-14 | hands FOV flicker | the 0.911 is a gain, not a FOV (draws measured at 103) | `AfwForegroundGain` |
| 15-16 | one eye's UI on the other eye's sword | overlays copied with the hands | clean images; held UI laid back |
| 17-20 | close face splits; far blade trails; spot flicker | depth band; empty mask; classification after our state change; full-range weapon draws | DRAWN mask; empty = unknown; classify at game draw; hands code marks its draws |
| 18 | walking NPC trails | stale tolerance too loose | 0.03 to 0.015 |
| 21 | still sword shine flickers | other eye's highlights | still weapon keeps its own shading |
| 22-23 | arm parts vanish at edges / behind the palm | the fresh eye cannot see them | held eye's own hands where the fresh eye cannot |
| 24 | weapon in a wall flickers | wall seed beat the blade | foreground seeds in the near half |
| 25 | (build) | held hands only valid while still | held hands follow the grips |
| 26 | aliasing, white dots, doubled sword after a DLSS toggle | stale clean-image texture after a size change | sizes read from the texture |
| 233-236 | second blade in the wall; striped outlines | fill and stale test treated the on-top weapon as depth | fill and stale test respect foreground identity |
| 239-242 | hands slide opposite head sway | native hands posed with a stale head sample | hands posed from the matched view's head; tie resolution by rotation |
