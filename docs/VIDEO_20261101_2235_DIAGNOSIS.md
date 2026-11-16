# The 22:35 video (VirtualDesktop.Android-20261101-223531): what is on it, what causes it, and the 3 switches that prove it

Written 2026-11-02 by the second Claude thread. The clip is 4.2 s, 125 frames (30 fps), one eye, a village at night, standing still, looking
toward a brazier; an armoured NPC at the far right edge of the view. Read with it: the newest `host.log` / `gotvr.prev.log` on disk (a 0.22.98 /
host 0.18.19 session from ~01:35, AFTER the video - the video's own logs were overwritten; the settings are the same: `afw_late_warp=1`,
`afw_render_union=1`, `cull_occ_per_eye=1`, 72 Hz, render_size 2560).

## 1. What the frames show (three things)
1. **The NPC at the right edge pops in and out** - present for 1-3 recorded frames, gone for 2-4, in irregular runs (crop montage of frames 1-60).
   The brazier, the fence and the huts never pop. So it is not the game's streaming / LOD: one object, at the edge of the view, flickers at about the
   rate the game makes images (26-53 new eye images a second against 72 headset frames in the log).
2. **The whole view jumps between two slightly different viewpoints** from frame to frame (the fence at the left edge is in some frames and not in
   the next; the huts shift a few pixels), with a **teal band at the left edge** in some frames (frames 3-5 of the 7-frame sample): the image's edge
   has been moved and the uncovered strip shows through.
3. The game's **quick-fire popup ("STICKY BOMB" + the D-pad glyph)** is up at the start and comes back at the end ("WATER S..." beside it).

## 2. Causes, in order of likelihood, each with its proof in the log and its switch

### 2.1 (1 and 2 together) AFW's edge hole on a "moving" object: the NPC is outside the other eye's image and the hole filler is refused for it
In AFW every headset frame shows the NEWEST eye image in its eye and a WARP of it in the other. When the newest image is the **left** eye's, the right
eye is built from it - and an object at the right eye's far right edge lies **outside the left image** (the eyes' frustums differ by the IPD plus
the per-eye asymmetric FOV). That is a hole; holes are filled from the right eye's own last image... **except where the depth marks the object as
moving on its own** (0.18.13: "what moves on its own is never filled from this eye's older image" - characters are marked). So on every
left-sourced frame the NPC's place shows the background behind it: the NPC vanishes; on every right-sourced frame it is back. 1-3 frames on /
2-4 off at 30 fps recorded against 26-53 images a second is exactly that cadence. Why only now: `afw_render_union=1` is supposed to widen each
render to cover both eyes so the edge content exists in both images - **check it is in force**: the log should say so at start (search `union`
in gotvr.prev.log: today's log has no union line at all), and the AFW/10s line should show holes filled "with its own last image" far below
the 956-1268 per 10 s it shows (that count IS the edge strips being filled every frame). Also `cull_occ_per_eye 1` ("each eye tests against its
own last depth image", PEROCC/5s: "no own image yet (frustum only) 29 of 34 renders") can cull an edge object out of one eye's render even with
the union view (the union widens the camera, the per-eye occlusion test still uses the eye's own depth image, which does not cover the strip).
**Switches:** Ctrl+Alt+W (AFW off) for 20 s - the NPC must stop popping; then AFW on with `cull_occ_per_eye=0` - if it stops, the per-eye culling
is cutting the edge; then `afw_render_union` checked in the log. The fix, whichever it is: the union view must really cover the OTHER eye's
frustum plus the warp margin, and the moving-object rule must not refuse the fill where the source image has **no sample at all** (outside its
frustum is not "an older copy of a moving thing" - it is nothing; fill it from this eye's last image, or leave it, never the background).

### 2.2 (2) The late warp is ON in the headset and mis-registers: identity 53-59 % where the simulator gave 100 %
host.log: `late warp ON`, `late-warp identity 58.97 % ... 53.45 % of the sampled pixels within 1/255 of the native image (the late warp moved the
image 0.32 mm / 0.136 deg on average, at most 5.73 mm / 2.07 deg)`. 0.22.69 turned the late warp OFF because "it broke the stereo in the headset";
0.22.73 finished it and it is on again by default (`afw_late_warp=1` in the owner's INI, `afw_late_v=2`). With a still head the identity check
should read ~100 % (it did on the simulator, 0.22.78); 53 % with 2 deg moves means the pose the late warp reprojects TO is not the pose the image
was rendered AT (plus the headset's own prediction) - every headset frame the picture is shifted by a different small amount, alternating with the
other eye's warp built from the same image: the frame-to-frame **jump**, and the **teal strip** at the left edge is the image moved right with
nothing behind it. **Switch:** Ctrl+Alt+B (view bit 3: late warp off) for 20 s: if the jump and the strip stop, the late warp is misregistering
in the headset (Virtual Desktop's own reprojection then warps a second time - the 0.22.69 finding). Fix candidates: use the **ticket's** pose (the
one the game rendered with, `poseFrame`) as the source pose, not the pose packet nearest in time; apply the late warp only to the NATIVE eye's
pose delta (rotation only, as VD's timewarp does) and leave translation to the runtime; or default it off again until the identity reads > 95 %
in the headset. The identity line is the acceptance test.

### 2.3 (3) The quick-fire popup: the hip's selection is written the game's way, so the game shows its wheel
The hip quick list (0.22.92) writes the game's quick-fire selection at a cycle / throw; the game answers with its "selected" popup (the item
name + D-pad glyph) - the same HUD the owner asked to keep off for the kunai in 0.22.60 ("don't have the HUD activate when I grab / am holding
kunai"), which the direct kunai avoids by not opening the wheel. Two fixes: write the selection only at the throw (not at the cycle), and cut the
popup's rectangle from the HUD panel while a hip throwable is held (it is a canvas object - the census names its class; a `world_ui_class` row
with a 0.5 mm cut-only quad hides it with no code). "WATER S..." is the next item's name scrolling in: the same popup.

### 2.4 Also in the log, not the cause of the clip
- `RATE WARNING`: 26-53 new images a second for 72 Hz (69-73 %). The rate is the AFW rubric's first item; it makes 2.1 worse (more frames per
  image) but does not create the pop. `specks replaced 6241-6666 per warp` is high (the rubric expects hundreds): the speck rule is firing on real
  texture (night, noise) - worth a look after 2.1 / 2.2.
- `WUI DROP: no UI image 3` and 2036 world-UI elements over 721 frames: the world UI is fine in this session.

## 3. What to send after the next session
The three 20 s trials (AFW off; late warp off; `cull_occ_per_eye 0`), each with a note of what the NPC and the edge did, plus `gotvr.log` /
`host.log`; the lines that decide: `AFW/10s` (holes filled with own last image, late-warp identity %), the `union` line at start, `PEROCC/5s`.

## 4. For the owner - paste to the main thread
> Read `docs/VIDEO_20261101_2235_DIAGNOSIS.md`. The 22:35 clip shows (1) an NPC at the right edge of the view popping in / out at the image rate,
> (2) the whole view jumping between two viewpoints with a teal strip at the left edge, (3) the game's quick-fire popup. (1): AFW edge hole - on
> left-sourced frames the NPC is outside the left image and the moving-object rule refuses the fill from the right eye's own last image, so the
> background shows: check `afw_render_union` is really in force (no union line in the latest log) and that `cull_occ_per_eye 1` is not culling the
> edge strip (PEROCC: "no own image yet (frustum only)" 29 of 34); never fill an out-of-frustum hole with the background. (2): the late warp is ON
> again in the headset with identity 53-59 % (simulator 100 %; 0.22.69 turned it off for exactly this) - reproject from the ticket's rendered
> pose, rotation only, or default it off until the identity reads > 95 % in the headset. (3): write the hip's quick-fire selection only at the
> throw and cut the popup's rect from the HUD while a hip throwable is held. Trials for the owner: Ctrl+Alt+W, Ctrl+Alt+B, `cull_occ_per_eye 0`,
> 20 s each, then send both logs.
