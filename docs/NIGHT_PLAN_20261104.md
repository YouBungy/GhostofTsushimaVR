# Night plan 2026-11-04 - rendering modes, unattended (host 0.18.45 / DLL 0.22.168 on main)

For the main thread. Work the items IN ORDER, one at a time, each to its gate; the owner is away and will not answer.
This folds the main thread's own five open items into one list, adds the research thread's assessment of the push, and
fixes the order and the gates. STEREO_MASTER_PLAN.md §0 rules apply (simulator, captures, revert on regression, no
default flipped without a measured gate, push after every item, BUGLOG entry per item, nothing combat-side touched).

## 0. OWNER'S CLIP 2026-11-04 18:16 (headset, AFW, host 0.18.45) - "UNACCEPTABLE". This part comes BEFORE everything below.

Evidence: docs/afw_clip_20261104_hand_seq.jpg (4 consecutive crops, 12.0-12.4 s) and docs/afw_clip_20261104_blocks.png
(8.0 s). What is in the clip, each with its cause in OUR code - none of it is "AFW is hard", all of it is ours:

| What the owner sees | What it is | Where it comes from |
|---|---|---|
| 8-32 px square tiles along the hands' silhouettes and in the corners | coarse levels of the **hole pyramid** (afwpy, 7 background-only levels, 0.18.36) pulled up as whole texels into holes beside the hand | xrafw.h afwpy; `afw_hole_pyramid 1` default |
| a smeared second hand / sleeve beside the real one, dark outline | the other eye's image warped where it shows the arm with ground depth (DLSS trail) plus the hole fill from B's older hand | the warp of A + src 1/3 fill; the handoff note already names it |
| thin white outline round fingers over fog / bright ground | the transparent composite (src 4) and the silhouette AA taking the other eye's fog/ground colour onto the hand edge | afwl composite, `afw_trans_*`, edge AA |
| every edge "jitters all over the place" | the shown eye alternates native / warped every frame (36 Hz each); the forward splat gives a different silhouette each warped frame (splat cracks, speck rule, fringe rule all decide per texel per frame) | alternate-eye mode + the splat resolve |
| overall noise / smudge | the same: rule stacking at every silhouette, no sub-pixel consistency between a native frame and the next warped one | the resolve |

Why PureDark's looks fine and this does not (facts, from his public fork): (1) his warp is a **backward gather** per
destination pixel - no splat, no cracks, no speck test, no pyramid; (2) the primary source is **this eye's own previous
frame moved by the engine's motion vectors** (PreviousFrameWarping), the other eye only fills what that cannot
(CombinedWarping); (3) holes are filled by the nearest valid texel at full resolution, never by a coarse level;
(4) first-person meshes are handled by the engine's velocity buffer, and when that fails the shim renders them in both
eyes; (5) he ships ONE shader with six knobs, we ship ~40 keys that fight each other at every edge. Our resolve is
2,000 lines of rules accreted over 45 host builds; the clip is what rule stacking looks like.

### N-AFW-1 (tonight, first, 1 h): stop the two visible failures with what already exists - no new rules
- `afw_native_hands` back to **1** (nhero.h: the warped eye's arms, katana, held things rendered by the game from that
  eye's camera, verified in the simulator yesterday: correct disparity, no second copy, ~10 % ticks). The owner's "good
  enough" was before this clip; the clip overrules it. With native hands, also **exclude hero texels (the cyan tint
  class) from the warp of A** so the DLSS trail of the other eye's arm is never warped in.
- `afw_hole_pyramid` **0** by default. A hole beside a hand must be filled at full resolution (the row search / far-side
  stretch that exists) or left as the other eye at infinity - never a 16 px block. The pyramid's measured gain was
  -3 % "all" on one capture; the clip shows what it costs.
- `afw_fixed_eye`: build the TEST_LIST with both: alternating (today) and fixed eye (left always native, right always
  warped). Fixed eye has no 36 Hz native/warped toggle in the dominant eye; the owner decides in the headset.
- Gate: afwcap_8 / 10 NEAR and EDGE not worse than 0.18.45 default (pyramid off may cost 1-3 % "all": accept), plus
  simulator screenshots of the hand against ground and against fog with no tile and no white outline.

### N-AFW-2 (tonight, 4-6 h): one clean gather resolve beside the old one (`afw_resolve 2`), scored on the captures
Write a NEW pixel shader (keep the old behind `afw_resolve 1`; do not edit it) that does, per destination texel, in this
order, and nothing else:
1. **Own previous frame with motion vectors** (this eye's B, one tick old, its published MVs): backward search - start at
   uv, read B's MV there, step to uv - mv, repeat 3 times (the ASW / AppSW iteration), accept when the reprojected depth
   agrees within 2 % and the MV is finite. This is PureDark's PreviousFrameWarping and the W2 temporal source already in
   afwref.h - but as the PRIMARY source, not a patch.
2. **Other eye (A) by depth** where 1 is rejected: backward gather along the epipolar line - from the destination ray,
   march A's depth (8-12 steps, then 2 bisection steps) to the intersection; accept when the hit depth agrees. No splat,
   so no cracks, no speck rule, no fringe rule: an edge texel is taken from the nearest depth-consistent texel, point
   sampled, never blended across a depth step (depth-aware bilinear).
3. **Hole**: nearest accepted texel along the row from step 2's search, at full res; if none within R, the other eye at
   infinity. Never a coarser level.
4. **Hero / near mask**: texels the game marks hero (native hands on) are not sourced from A at all.
5. Transparents and the UI as today (same-moment transparents layer, the UI layer).
CPU mirror first (afwref.h, 100 % on the harness), then the shader. Gate: on afwcap_8 / 10 / 11 / 12, `afw_resolve 2`
beats `1` on EDGE and NEAR, within 5 % on ALL; PNG crops of the hand against ground show one hand, no tiles, no
outline. If it beats the old one, it becomes the default and the old keys stop mattering (leave them, log "ignored by
resolve 2"). If it does not beat it by morning, write the table, keep `1`, and the day's owner session decides.

### N-AFW-3 (tonight if N-AFW-2 lands, else tomorrow): edge stability between native and warped frames
Measure, with the dual harness (warp L->R under AER vs the native R, the research thread's AFW_HANDS_AND_VALIDATION.md
§2 - or afwscore on a standing capture): the EDGE error of consecutive frames must be the same within 10 %; a silhouette
that lands 1 px off every other frame is the "jitter". Fixes in order: sub-texel sampling of A (as done for the
temporal source in 0.18.42, hands -17..-70 %), no per-frame rule switching at a texel (the source chosen for a texel
must depend on depth agreement only, not on neighbours' coverage), then the silhouette AA only where both sources agree.

What NOT to do tonight: no new afw_* key that adds a rule to resolve 1; no CAS; no further pyramid work; no change to
the capture tool. Then continue with N0 .. N8 below (N1 is folded into N-AFW-1's gate).

### 0b. The main thread's "other AFW mods look better because they are built into the engine" proposal - verdict

The main thread proposed (20:50): (1) warp eye A's PRE-DLSS colour / depth / motion vectors to eye B inside the game's
command list, then run the DLSS + post tail a second time for eye B with B's own history, replacing the host's warp -
"PureDark's AFW looks clean because it warps inside the engine, before the upscaler, and then lets DLSS run on the
warped eye"; (2) Ghidra-profile the 23 ms game thread; (3) log the hand targets per eye tick and anchor them to the head
centre; (4) "step 1 removes the gaps behind the hands: DLSS fills them from eye B's history".

**(1) is built on a premise that PureDark's public source contradicts - do NOT start it.** From his UEVR fork
(research/stereo-refs/afw_aer_mods_2026.md §1, read from the code): one eye is rendered per engine tick; the plugin takes
its INPUTS from a hook on the DLSS evaluate call (Color / Depth / MotionVectors / Jitter at render size) and from UE's raw
velocity buffer, and warps the **hudless, post-processed, display-size colour** (`IsHudlessColor = true`) to the other
eye; it submits that warped colour plus a **warped depth** (`AFR_DEPTH_*` swapchain) to OpenXR. DLSS runs once, on the
rendered eye; the warped eye never goes through DLSS or the post tail. That is the SAME stage as our host warp. His clean
edges come from the gather warp with per-eye velocity (`FixObjectMotionVector`, `FromOtherEye` vectors with the
`ObjectMotionScale 2.0` N-2 correction), the same-eye previous frame as the primary source (CombinedWarping), the UI as a
separate layer, DLSS per eye with correct jitter, and 90 fps - not from re-running DLSS. Besides the premise, the cost:
a second DLSS evaluate (1.5-2.5 ms at 2816 Quality) plus the post tail every frame, inside the engine's frame - the same
family of second-run work as Plan B (AFW_SECOND_RUN_VERDICT.md), "several sessions" by its own estimate, unmeasurable
until finished. And DLSS does not inpaint: a disoccluded hole in its input is a hole in its output (it rejects history
where depth / motion disagree - the hole stays, now temporally smeared). So (4) is wrong for the same reason; the gaps
are filled by the own-previous-frame source at full res - N-AFW-2 step 1, in the host, tonight.

**(3) yes, first** - it is N2 Outcome A of this plan, in the simulator, one session, and it also improves AER's hand
depth if true. Log the wrist target and the body-under-headset offset in world space per tick with the tick's eye;
a half-IPD (32 mm) shift between eye ticks is the signature. If the hands do NOT shift, go to N2's Outcome M (world
motion between ticks -> N3), which is the research thread's expectation.

**(2) only as research after the AFW items**: the AFWTIME5/s / census lines already attribute game-thread time per
system; Ghidra is the right tool for N4 (the SSR temporal pass), N5 (the previous-jitter field in the camera block) and
for reading the game's own DLSS input stage if resolve 2 ever needs the pre-upscale depth - not for a profile tonight.

**Git:** the owner's rule stands for main. Ask him for ONE thing in the morning: a working branch (`night-20261104`)
that may be pushed freely, so the research thread can read tonight's code; until then, commit locally after each
item so a revert is one command.

### 0c. AFW_RENDERING_GUIDE.md (the Dishonored VR AFW write-up) - what it changes in this plan (added 2026-11-05)

The guide is a shipped, headset-accepted AFW (144 Hz, ~1.5 ms rebuild at 2750x2850, hands included) and its lessons
match this project's failures one for one. It is the reference design for N-AFW-2; where it differs from what this
plan said last night, the guide wins. Read sections 4, 6, 7, 9, 14 and 15 of the guide before touching the resolve.

**What the guide settles (and what it changes here):**
1. **The two sources and who supplies what (guide §7.1).** The WORLD comes from this eye's own previous image carried by
   depth + the game's camera motion (true stereo shading, each eye its own viewpoint); the HANDS come from the OTHER
   (fresh) eye's image, because only it has the hands at this instant - "the held eye alone cannot see behind a moved
   hand". That is the opposite of `afw_hands_own_m` (hands from this eye's previous image moved by MVs). Keep
   `afw_hands_own_m` as the fallback for frames without a foreground mask, but resolve 2's primary hand rule is the
   guide's rule 1 (fresh eye, clean image). Native hands (`afw_native_hands`) remain the best of all - the guide had no
   such option; with it ON, rule 1 is only needed where the native layer is missing.
2. **A foreground mask is the whole game (guide §9, eight runs).** Without knowing which texels are the player's arms /
   katana / held things, no ladder works. We already have the pieces: the near set by record pointer (afwob.h census),
   the hero draws nhero.h re-renders, the Batch_Draw hook. Build the guide's DRAWN MASK: redraw each hero batch into a
   mask RT right after the game's own draw (same VS, depth test LESSEQUAL, constant PS, no depth write), at render
   size, keyed by the eye image's frame, published with the image; the host signs the depth negative where the mask is
   set (one R16F carries both). Rules from the guide that cost a run each: an EMPTY mask is "unknown", not "no hands";
   classify at the GAME's draw before any mod code touches state; the mod marks its own hero draws (nhero, held models)
   as foreground; a candidate pass must be eye-sized.
3. **Seed maps, not fixed seeds or a full-res splat (guide §6).** Each source is forward-projected as a half-res mesh
   (one vertex per 2 source texels, two triangles per cell, SV_VertexID, depth-tested, with a "stretched sheet" flag
   from ddx/ddy of the source UV < 1/9 nominal area); then per target texel 3 fixed-point refinement steps + the
   edge rescue from the seed's nearest grid neighbour. Foreground seeds write the near half of the depth range so a
   hand pushed into a wall still wins (as the game draws it). This replaces both our splat (cracks, speck rule) and
   last night's "epipolar march" wording in N-AFW-2 step 2; it is 1.5 ms at a bigger eye than ours.
4. **The decision ladder, in the guide's order, each rule with a debug tint (guide §7, Appendix A).** 0 still-weapon
   keeps own shine; 1 hands from the fresh clean image; 2 hand parts the fresh eye cannot see (edge band 25 %, hidden
   behind nearer) from the held eye's own hands moved RIGIDLY by the controller delta (= this plan's N3 hand motion,
   now with a defined place in the ladder); 3 own world if consistent, not stale, fresh not clearly nearer; 4
   silhouette near-miss kept over a farther fresh surface; 5 fresh world; 6 held fallback; 7 near-miss beats fill
   (world only, < 6 texels); 8 fill = the FARTHEST WORLD seed along the row at 4..128 texels. Tolerance 1.5 x the depth
   texel (depth is at DLSS render size, colour at output size - exactly our case). The stale test with the neighbourhood
   minimum and a foreground fresh sample never making the world stale. Port the ladder as written; do not re-derive it.
5. **The hands' disparity gain (guide §9.5) is our "hands land 40-130 px off".** Their hand pixels carried 0.903-0.935x
   the disparity depth predicted while the world carried ~1.0x - a constant gain, physical cause never proven, fixed
   by one constant (`AfwForegroundGain 0.911` applied to the foreground's tangents). N2 gets the guide's measurement:
   block-match the two native eyes' hand pixels (same-frame stereo capture), divide the measured disparity by `f*b/z`
   from the depth, bin by depth. A flat ratio != 1 = a gain constant (one key, done); a ratio that grows with depth = an
   offset (the anchor hypothesis); ratio 1 at the same moment = world motion between ticks (Outcome M).
6. **Exact pose per image (guide §4.2) and every present an XR frame (§4.3).** Verify, don't assume: the warped eye must
   be rebuilt at that eye's pose OF THE FRESH IMAGE'S head sample and submitted with it, so both eyes claim one sample.
   Log hits/misses like their `xr: exact-eye-pose`. Under AFW no frozen tick (AER's dt clamp off).
7. **DLSS on the hands (guide trap 21): feed the foreground mask into DLSS's `Bias_Current_Color_Mask`** so the hands'
   history is dropped where they move - this kills the DLSS trail (hand colour over ground depth) that every warp of
   the native image carries, in AER too. The mod already hooks the evaluate and owns the parameters. New item N-DLSS-M
   below; cheap, high value, measurable on a capture (the hand-coloured band beyond the depth edge disappears).
8. **Instruments (guide §14): the beat line that accounts for every present with every refusal reason; the tint;
   captures; a replay of the production shader; a ray-traced host test with a negative control per rule; and an
   adversarial reviewer before every headset run.** We have the tint, captures, the CPU-mirror replay and the hourly
   audit. Missing: a beat line with refusal reasons (resolve 2 must ship with it) and the synthetic host test
   (N-AFW-4, after resolve 2 lands: a far wall, a near pillar, a thin bar, a hand quad fixed in tracking space,
   colours encoding surface coordinates; each rule gets a case and a negative control).
9. **Process (guide §14.7): one behavioural change per build, one named question per headset run, every lever with
   a live on/off, measure before theorising, state the falsifiable prediction before the run.** That is §0 and B2 of
   this plan said better; the audit enforces it.

**What the guide does NOT transfer:** UE3's alpha-channel depth, the crushed viewmodel viewport, the D3D9 transport,
the c5 sign, the 0.911 number itself. Everything engine-specific is re-derived here (we have real depth, DLSS,
per-eye MVs, and the arms are Jin's skinned body, not a viewmodel - the mask must come from the hero draws).

**Revised N-AFW-2 (replaces last night's steps 1-5):** three passes - seed map (fresh = other eye), seed map (held =
own previous image via depth + game camera delta, with the four matrix checks or the XR-pose fallback), compose with
the ladder above - plus the drawn mask (item 2) as its prerequisite and the beat line + tint on day one. Gate
unchanged: beats resolve 1 on EDGE and NEAR on afwcap_8/10/11/12, PNG crops show one hand, no tiles, no outline; and
the guide's own acceptance test - rebuilt eye vs the same eye's native image one present later on STILL frames.

### N-DLSS-M - the hero mask as DLSS's bias-current-colour mask (2 h, simulator; gate: a capture crop)
Build the drawn hero mask (0c item 2) at render size per eye; pass it as `NVSDK_NGX_Parameter_DLSS_Input_Bias_Current_Color_Mask`
(1 = trust the current colour) in the existing evaluate hook, both modes (AER and AFW). Gate: on a standing capture
with the hand moving, the hand-coloured band beyond the depth edge (the source of the "transparent outline") is gone
in the NATIVE image; afwscore EDGE improves on afwcap_8/10; no new WARN dlss lines. Key `dlss_hero_bias 1`.

### N-AFW-4 - the synthetic host test (after resolve 2; 3 h)
tools/afwscore gets a ray-traced scene (far wall, near pillar, thin bar fixed in the world, hand quad fixed in
tracking space, colours = surface coordinates, linear depth) and runs the production CPU mirror / GPU harness on it:
per rule one case and one negative control (the rule off must show the fault). Scores: ghost, missing, wrong, error px.
Retract any "pass" whose scene could not have failed (guide §14.5).

## A. Assessment of the push (0.22.152 - 0.22.168 / host 0.18.36 - 0.18.45) - what is good, what is not yet known

Good, and verified by the clean captures (afwcap_8 / 10 / 11 / 12, CPU mirror 98-99 % of the GPU, "INVALID REFERENCE"
guard): the whole 0.18.41/42 set is -24 .. -66 % ghost error against the 0.18.35 spatial baseline; the carriers are "own
image where still" (-27..-40 % standing / turning), the still-only far rule, the occlusion-checked transparent composite
and the sub-texel temporal sampling (hands -17..-70 %). CAS, Catmull-Rom, seam feathering, temporal clamp, thin splat
are correctly rejected. That is the first measured AFW work in the project; keep that discipline.

Not yet known: the two things shipped as DEFAULTS last night, `afw_hands_own_m 0.8` and `afw_hole_own_still 1`, were
judged in the simulator by eye and never scored on the clean captures (the 64 MB upload failed). A default that is
unmeasured is exactly what §0 forbids - N1 fixes that first. `afw_native_hands` (nhero.h, 335 lines, a real second
render of the arms from the warped eye's camera - the "batch replay" the research thread asked for, done the game's own
way) works in the simulator at ~10 % tick cost and is now off by default on the owner's word ("if the hands look very
much like AER that is good enough"). Keep it; it is the fallback if N1 scores badly, and it is the only correct hands.

The open question the main thread wrote down - "the other eye's hands warp to a different place than this eye renders
them (40-130 px) while the background lines up" - has NOT been measured at one moment yet (its own note says so: the
comparisons were AFW ticks, i.e. the other eye's image is one tick older). The research thread's reading, to be tested
in N2 and not assumed: the hands MOVE in world between those two ticks - they ride Jin's body (walking 2-3 m/s = 3.5-5 cm
per 58 Hz tick = 80-120 px at 0.5 m) and the controllers - and a depth-only warp of the other eye places every world-
moving thing where it WAS. 40-130 px is that, with the background static and therefore right. If so there is nothing
wrong with the arms per eye, AER's hand depth is already right (both eyes from one frozen state), and the improvement
is general: warp the other eye's texels by depth parallax PLUS their published motion vector (PureDark's
`AFW_FixObjectMotionVector`, `MotionVectorsType FromOtherEye`) - every moving NPC, horse and leaf lands right, not only
the hands. Two other candidates are measured by the same test (N2).

## B. The items, in order

### N0 - Preflight (30 min, gate: numbers written down)
Build host + DLL from main, simulator smoke run in AFW (walk, turn, draw the katana, 2 min, no fault), then
`afwscore` on afwcap_8 / 10 / 11 / 12 with the host's CURRENT ini values (gpuharness.inc) -> the baseline row
`0.18.45 default` (all / near / edge per capture) in docs/afw_retest_20261104/night.txt. Agreement must print >= 98 %;
if not, stop and fix the mirror's settings before anything else (a mirror that disagrees scores nothing).

### N1 - Score the two unmeasured defaults (1 h, gate: the better setting is the default)
Grid on the 4 captures: `afw_hands_own_m` in {0, 0.5, 0.8, 1.2} x `afw_hole_own_still` in {0, 1}; report all / near /
edge; `--png` crops of the right hand on afwcap_8 and afwcap_10 for the best and the worst cell (look at them: a stale
hand copy in B's temporal source shows as a second hand; the score's "near" alone can miss a sharp ghost).
Decision rule: keep as default the cell that is best on NEAR averaged over the 4 captures AND not worse than
`afw_hands_own_m 0` on ALL by more than 2 %. If 0.8 loses to 0 on near, set the default back to 0 and write why - the
owner's "good enough" was a simulator impression, the captures are the measure. Record the table in BUGLOG.

### N2 - Why the hands land off (2 h, gate: one of three outcomes written with its number)
One moment seen natively by both eyes: a same-frame stereo render in the simulator (stereo z0 / the burst capture, both
eyes from one tick, hands in view, standing, then walking with `stick`). Warp L -> R with the shipping warp, measure the
hand's horizontal offset against R (centroid of the near mask < 0.9 m, and the katana tip), and the background's.
- **Outcome M (motion):** same-moment hands line up within ~8 px like the background, AFW-tick hands do not -> the
  40-130 px is world motion between ticks. Fix = N3. Nothing to change in the arms.
- **Outcome A (anchor):** same-moment hands are off by ~f*0.032/z (94 px at 0.4 m, 63 at 0.6 m) -> the arm targets are
  composed from the EYE anchor, not the head centre (gotvr.cpp ~L14092 "the same composition as the eyes": `gm`), so the
  arms shift half an IPD between eye ticks. Fix: compose the wrist targets and the body-under-headset offset from the
  head-centre pose, once per pair; the frozen tick keeps them. This WOULD improve AER's hand depth. Gate: the same-moment
  offset drops to the background's.
- **Outcome D (depth):** the warp's depth at hand texels is not the hand's (read `DS` at the near mask: if it says > 1 m
  under the hand, the arms are drawn after the depth the host receives) -> find the pass that writes the arms vs the
  depth copy; until then `afw_hands_own_m` / native hands are the only fix.
Write the outcome and the measured px into BUGLOG; it decides N3.

### N3 - Other-eye warp with motion vectors (3-4 h, only after Outcome M; gate on captures)
The other eye's image already carries its per-eye motion vectors (shared v31). In the splat of A, move each texel by its
MV x (ticks between A and the target) before the depth parallax; cap at `afw_motion_range_m` and ignore MVs under
`afw_mv_move_px` (still world unchanged). This is the "FixObjectMotionVector" of the shipped AFW mods. Gate: afwcap_8 and
12 (walking) ALL and NEAR improve; 10 (standing) within +-1 %. If NEAR improves enough that hands from A beat
`afw_hands_own_m`, lower that default; else keep both (A moving right, hands still from own render). Add the CPU mirror
rule first (afwref.h), harness 100 %, then the shader.

### N4 - Screen-space reflections: one history per eye (3 h, simulator; gate: PEDIFF census)
Same route as the shadow mask / fog histories (`hook ShadowMaskTemporal`, `VolFog_Temporal`, `fog_per_eye_aer`): find
the reflection temporal pass (the offline note: reflection type 0x4E2, init 0x9A7C40; in the pass table it is the pass
whose history texture is read and written each frame between the G-buffer and the transparents), give it a per-eye bank
keyed on the eye of the tick, reset on mode change like the DLSS banks. Verify in the simulator with the PEDIFF /
PEDETAIL census (the two eyes' histories must diverge, each stable) and a tint screenshot of a wet surface / water in
both eyes. Ship ON by default only if the census is clean for 5 min and GPU cost < 0.2 ms; else key off, note it. The
look is for the owner's headset (TEST_LIST).

### N5 - Jitter pairing: the 0.3-0.6 px still-world motion vectors (2 h, simulator; gate: far match >= 99 %)
Hypothesis to test first: the velocity pass unjitters with the engine's PREVIOUS jitter from the camera constants; with
pairing the eye's real previous offset is a different step of the sequence, so still-world MVs carry (jitter_prev_engine -
jitter_prev_eye) = 0.3-0.6 px. The mod already sets each eye's previous-camera block (`hook UploadAlloc ... pass X's
previous-camera block set per eye`): find the previous-jitter field in that block (it changes every frame by one jitter
step; compare two consecutive frames' blocks) and write the eye's own previous jitter there under pairing. Gate: the
existing far-match number back to 99 % with `dlss_jitter_pairs 1` and 2. If the field is not found in 2 h, write where
you looked and leave `dlss_jitter_pairs 0` (the owner's current value).

### N6 - DLSS route A + the two cleanups (2 h, simulator; gate: DLSSAER/s)
Feed DLSS this eye's own previous camera (the per-eye bank) instead of the workaround; the two cleanups as listed in
DLSS_STEREO_PLAN.md. Gate: `DLSSAER/s` object-fix numbers no worse, no `WARN dlss: ... history is N frames old` lines in
5 min, right-eye held-model lag unchanged or better in the simulator comparison. Default ON only on that gate.

### N7 - Parked items, time-boxed research only (1 h each, no defaults)
- Right eye's missing particles in AER: where passes 45-56 build their draw lists (the Batch_Draw / pass bind table
  hooks); log per eye the list lengths for one minute; write the finding. Fix later.
- AER leaves: compare the right eye's leaf model choice (the S2 census shows identical object lists in same-frame; in AER
  it is the frozen tick's LOD / wind phase - log the LOD level per eye for the leaf batches).
- Native-stereo leaves: needs the owner's spot - TEST_LIST item, nothing tonight.

### N9 - Smoke / fog billboards rolling with the head (2-3 h, simulator; gate: a screenshot pair)
The main thread's diagnosis is right and its proposed route is the standard one: view-facing sprites take their
right/up from the camera basis, so a rolled headset rolls every smoke column and fog sheet; engines fix it per effect
("vertical billboard" / world-up alignment - the Unity / Unreal / Meta threads it cites), and Luke Ross avoids it by
rolling the whole camera. For us the fix is in the CONSTANTS, not the shaders, and the mod already has the hook:
`hook UploadAlloc (pass X's camera block set per eye)` patches per-pass camera blocks. Method:
1. In the simulator, roll the head 30 deg (near.txt / a research key) beside a campfire; dump the camera constant block
   bound to the transparent / particle passes (45-56) and find the fields that equal the view matrix's right and up rows
   (or an explicit cameraRight / cameraUp pair - look for two float3/float4 that rotate with roll but not with the
   view-projection). Ghidra on the particle vertex shader's constant layout confirms which fields the billboard code
   reads.
2. For those passes ONLY, write a de-rolled basis: right = normalize(cross(worldUp, forward)), up = cross(forward,
   right); leave the view-projection (used for positioning) untouched. Key `fx_billboard_level 1`, default on only if
   step 3 passes. If the shader derives the basis from the view matrix itself (no separate fields), do NOT de-roll the
   view matrix (that moves every particle); instead write the finding and park it - that case needs a shader patch.
3. Gate: simulator screenshots at 0 / 30 deg roll - smoke column stays vertical to the world, its position unchanged
   (compare against the 0-roll frame counter-rolled); no change to shadows, fog volume or water. Headset look is the
   owner's.
Note the "smoke/fog tilt fix" it already installed uncommitted tonight: commit it to the branch so the audit can see
what it is; if it de-rolls the whole particle camera, step 2 above replaces it.

### N10 - Body jitter when starting / stopping (1-2 h, simulator; gate: the trace)
The lead in the log is real: `fp_body_follow` turns Jin's drawn body to your forward only while moving, with
`fp_body_turn_speed` 1440 deg/s (a 168 deg turn in ~0.12 s = the jump), and STOP TRACE shows body-follow going
-12 -> 0 and the hips correction swinging at every stop. Fix: no state switch at the speed threshold - make the
body-follow weight a continuous function of speed (ramp over 0.4-0.6 s, hysteresis 0.3 / 0.6 m/s) and cap the turn at
~360 deg/s so the facing slews instead of snapping; keep the resolved facing when stopped (no return to the model's
168 deg) until the head deadzone rule asks for a turn. Reproduce first with `stick` walk/stop scripts and the STOP
TRACE; gate: drawn-yaw changes < 15 deg per 100 ms across every start / stop in the trace, no oscillation while
standing. Keys only, defaults on if the trace passes.

### N8 - Close (30 min)
BUGLOG entry per item with numbers; docs/TEST_LIST_<version>.md for the owner's headset (what to look at, which key
toggles it: hands, reflections, jitter, particles); install the built host + DLL on his PC only if N0-N3 gates passed and
the simulator smoke run is clean, with md5s and the backup folder written in BUGLOG; push.

## B2. The audit loop (the owner is asleep; this replaces his review)
- Work on the branch `night-20261104` (create it from main). Push to it after EVERY item (and after every revert).
  Never push to main.
- A scheduled auditor (the research thread, a fresh session every hour at :07 from 22:07 to 09:07 ET) fetches the
  branch, reviews every new commit, and commits `docs/audits/AUDIT_<time>_<sha>.md` + `docs/audits/LAST_AUDITED` back
  to the branch with findings tagged PASS / FIX / REVERT / NOTE and a final `NEXT:` line.
- **Before starting each item, and at every item's gate: `git fetch origin night-20261104` and `git pull --rebase`;
  read every audit file newer than the last one you read.** A FIX is done before the next item starts; a REVERT is
  `git revert` of that commit (do not argue with it in the branch - write one line in BUGLOG if you disagree, the owner
  decides in the morning); the `NEXT:` line overrides your own order for the next item.
- Never edit docs/audits yourself. Commit messages must start with the item id (`N-AFW-1:`, `N2:` ...) so the audit can
  map commits to gates.

## C. Rules for the night (short form of §0)
1. One item at a time; an item that misses its gate in its time box is reverted to the committed state, written up, and
   the next item starts. No "while I'm here" changes.
2. Defaults change only with a capture number (N1, N3) or a clean census (N4, N6). Everything else ships as a key, off.
3. Every number goes in BUGLOG with the capture it came from; a simulator impression is written as "impression".
4. The owner's gotvr.ini is not edited except for new keys with their defaults.
5. Combat code (gotvr.cpp cbt/parry/strike) is not touched tonight.

## Handoff
```
Read <USER_HOME>\OneDrive\Documents\GoTVRMod\docs\NIGHT_PLAN_20261104.md. Section 0 first: my 18:16 clip is unacceptable - do N-AFW-1 (native hands back on, hero texels out of the warp, hole pyramid off, fixed-eye in the test list), then N-AFW-2 (a new gather resolve, afw_resolve 2, scored on the clean captures), then N-AFW-3, then N0 -> N7, N9 (smoke billboards), N10 (body jitter), N8. One item at a time to its gate, revert and move on when a time box runs out, no new rule keys on the old resolve, BUGLOG + push after every item, TEST_LIST for my headset in the morning. Work on branch night-20261104 (create it from main, push to it after every item, never to main). Section B2: an auditor commits docs/audits/AUDIT_*.md to that branch every hour - before each item, fetch and read any new audit, do its FIX items first, git-revert anything tagged REVERT, and follow its NEXT line.
```
