# AFW: is the masked second graph run (Plan B / near pass) viable? Verdict, what to do instead, and the ranked plan

Written 2026-11-02 by the second Claude thread on main `700a5db`. Read: BUGLOG 0.22.106-0.22.108b; `mod/src/afwob.h` (all of it); `xrafw.h`
`afwl` and the resolve's `own()` source; gotvr.cpp `r1::` (L13151-13399: BUG-11 / BUG-15 `resetBetweenRuns` / `hVcEnd`, BUG-15b `hPassBody`,
BUG-16 the pass table, BUG-17 `hRCtxFlush`), `hFvList` (L13409), BUG-14 `hSubmitGraph` (L13431), `hRVPostInner` (L14559-14612), `z0::`
(L17063+: FrameBegin / PREP / TAIL / BANK), `dep::onVel` (L1975+) and `hVelDo` (L1600). References: the project's PureDark AFW digest
(CombinedWarping = AlternateEyeWarping + PreviousFrameWarping with per-eye motion vectors; "first-person hands smear - prefer the spatial
source for near pixels" and the object-motion fix), MobFGSR-VR `multiplex.frag` (per-pixel depth-checked choice between "previous same-eye via
MV" and "other eye via projection"), SnowRunner-VR (stale-eye warp as the hole filler of DIBR), Meta ASW's failure classes.

## A. Viability - short answer: not in this container
A masked re-run of the render graph **inside one engine frame through an appended RenderView (V2)** is viable only for passes that are pure
consumers of per-frame data already built for run 1. Passes 0-13 are the **producers**: they fill the frame's view-constants object
(0x1434A26F0: BUG-11 counter, BUG-15 light lists - two of its fields are banked today; the rest are not), they allocate from the frame's linear
allocator (0x1EBAE48, begun by 0x5768F0 in GameTick's head and ENDED by 0x576A60 in the tail - z0's own note at L17093), and their jobs write the
per-frame upload ring from the worker threads (the crash site 0x4F825F <- 0x50D9BF). One frame = one allocator epoch = one upload region = one
exposure / light / instance-constant set. Running the producers twice in that epoch gives exactly the two results seen:
- run 2's constants / instance data land in the ring region run 1's GPU work is still reading -> the NATIVE eye comes out washed out (exposure /
  light lists replaced), with black objects and black hand parts (instance constants overwritten before the draw read them). 25 % fewer
  images: run 2's 1.6 ms plus the ring churn.
- the ring wraps / is re-allocated under the jobs -> the driver crash writing a mapped upload buffer.
Every past fix in this container (BUG-11, 14, 15, 17, 18) was one more shared per-frame object found by bisection; the list is not finite in
practice, and the fixes are all "bank run 1's copy, let run 2 overwrite, put it back" - which cannot work for the upload ring because the GPU
reads it asynchronously. The two symptoms are not two bugs; they are the container.

The project already has the RIGHT container: the same-frame **Z0 second half** (`z0::`), which re-runs GameTick's render half with its own
FrameBegin (a new allocator epoch), the PREP calls (the instance managers, grass, lights prepared again) and a frozen clock, and whose remaining
problems were temporal-history ones (kStamp / kTail / kBank), not corruption. Its cost is the problem: 15-17 ms CPU for the whole graph. A
masked Z0 half (passes 0-13 + 45-56) would still pay 0-13's CPU, and 0-13 holds the heaviest CPU passes of the frame (the P0 table: 6, 12, 1, 9,
10 = ~8 ms per render). So even in the right container, Plan B / the near pass costs ~9-10 ms of game thread per tick - the whole AFW budget.
That is why §D ranks a host-side route first.

## B. If someone insists on the engine route anyway
- **What must be isolated:** the frame allocator epoch (impossible to "bank": run 2 needs its own - only FrameBegin gives one), the view-constants
  object (all of it, not two fields), the upload ring cursor (0x50D9BF's owner), the exposure / adaptation state read by passes 45-56, the light
  binning (BUG-15's lend already), the per-frame renderable lists (BUG-17's duplication), the pass template (+0x28B8, done), and whatever the
  transparent passes bind from the frame object (F+0x1E9F0's flag, 0x1434C12A0's lists - z0's TAIL set). `r1::resetBetweenRuns` (L13189) and
  `hVcEnd` (L13214) cover the counter and the light lists; `hRCtxFlush` (L13380) covers the renderable lists; nothing covers the allocator or the
  ring - and nothing can, short of z0's FrameBegin.
- **The reliable way to see what run 2 overwrites** is not `obmask 1 / 2` bisection (each wrong mask is a crash and each hit is one more object):
  hook the frame allocator's alloc (RVA_FN_ALLOC 0x576E80 on 0x1EBAE48, as `hSubmitGraph` already calls it) and log, per run, the cursor at run
  1's end (the mark) and run 2's allocations; hook the upload path's writer 0x50D9BF and tag each write with `r1::inSecond` and the ring offset.
  One simulator tick tells whether run 2's allocations pass run 1's live region (the washed-out eye) or wrap the ring (the driver crash) - and
  that answer is "yes" by construction: it ends the question. Do run `obmask 1` once (0-13 only): if the native eye is still corrupted with no
  transparent pass at all, the producers alone do it, which is what the allocator argument predicts.
- Only workable form: the masked **z0 half** (own epoch) with 0-13 bisected down to the passes the transparents really need (the visibility jobs
  are per view already; the light lists for lit particles are pass 13). Expect 5-9 ms CPU per tick. Not recommended at 72 Hz.

## C. Mapping a near-field draw to its entity
The renderer record (view+0x13B0, 0x80 stride; +8 an object, +0x10 a bounds object) did not match entity pointers or the guessed +0x1E0 box.
Three things to try, in this order (the first is one line):
1. **Add the entities' render components and model instances to the near set**, not the entities: the registered render component is embedded at
   `entity + 0x130` (Comp_Register 0x59EA80, index at +0x138 - the 0.22.87 work), and a class-11's model instance is at `entity + 0x2F8` (vtable
   0x12113A8, the bomb work). A renderer record almost certainly points at one of those, not at the entity. `gatherSet` (afwob.h L81) adds `hero`,
   its children and the hand lock's models - add `e + 0x130` and `*(e + 0x2F8)` for each. `boxVt` (the draw objects' vtables near the camera) says
   which class the records carry: compare it with 0x12113A8 first.
2. **The empirical map, which cannot be wrong:** in flat with the dagger held, Ent_Hide (0x847DD0) its model for one tick and diff the view's key
   list of each opaque pass against the tick before (`view + 0x13C4 + pass * 8` ranges, keys at +0x13B8): the keys that vanish ARE the dagger's;
   dump their records (0x80 bytes) and read the fields that name it (its model instance, its bounds object, its world box). Same for Jin
   (Ent_Hide on `hero` for one tick - he is a child of nothing, his hide hides the arms). Ten minutes in the simulator; it also answers which passes
   draw the hands (expect 14 / 18 / 22 / 23 the G-buffer and 26 / 33 / 40 the shadow casters).
3. A better route than compaction, if the near pass is ever built: **visibility by flag**, not by key surgery. Ent_Hide's +0xE2 bit 0 keeps an entity
   out of the visibility jobs' lists; a near-only view could hide everything but the near set *for that view's visibility job only* if the job reads
   a per-view mask - it does not (one global flag), so this is a dead end unless the visibility job (0xB01776's worker) takes a filter callback. The
   key compaction (`afw::obCompact` at `atBody`) is the right mechanism once (1)/(2) give the map.

## D. The alternative that removes the ghosting on hands, held items and particles - ranked

### D1 (first, host side, 2-3 days, most of it offline): the temporal source with motion vectors - PureDark's CombinedWarping, which this host never had
Today the warped eye B is built from ONE source, A's newest image through A's depth (spatial), with B's own last image only as a static hole
filler (`own()` in the resolve, xrafw.h L124). For a hand that moved since B's last native image, that filler is a copy of the hand where it WAS:
the ghost outline, the smear in the disocclusion beside it, the double held item. PureDark's and MobFGSR's second source is the same eye's
previous native image **warped forward in time by its own motion vectors**; the per-pixel choice is depth-checked. The game writes exact motion
vectors every render (the velocity target `aa + 0xEA90` that `dep::onVel` already finds), and the mod already CORRECTS them for everything it
poses - the controller-rigid motion of the arms and held models (`rigidmv.h`, 0.22.77) and the summed object motion (`mvfix.h`) - for DLSS. The
hands are the best-case for this source: rigid, known motion, 13 ms extrapolation.
- **Game side (needs the game, half a day):** publish eye B's velocity with its depth: in `dep::onVel`, copy `vr` (the velocity resource, same size as
  the depth) into a second scratch and a per-slot shared RG16F image (the same fence / generation / seq plumbing as the depth image; shared block
  v31). The copy must be of the CORRECTED vectors (after rigidmv / mvfix write them, i.e. where DLSS reads them - `hVelDo`'s normal path).
- **Host side (offline-testable):** a second splat source in the warp: B_prev's texels displaced by `-v(q) * k` (k = ticks since B_prev - 2 under
  alternation; the "two ticks long" MVs of 0.22.61 are the same arithmetic) with B_prev's depth, into eye B's frame; the resolve's choice per pixel:
  **temporal (B_prev + MV) where A's warp has a hole, a silhouette fringe, the moving bit, or where the pixel is nearer than afw_near_m; spatial (A)
  elsewhere; nearest-depth wins on conflict; luminance gate against flicker** (MobFGSR's multiplex, PureDark's IgnoreMotionThreshold). Test it in
  the afwmath C++ mirror and with the raw captures already on disk (`cap_0_depth_a/b.raw`, `cap_0_velocity_a/b.raw` in GoTVR\) before the game
  sees it; the HLSL compiles in the Wine harness.
- **Why this beats everything else:** the hands get a source with the RIGHT eye, the RIGHT moment (extrapolated 13 ms with exact rigid motion) and
  no disocclusion (it is the same eye); A remains the source for the far field where the warp is already fine. No engine state is touched. It is the
  design the shipped AFW uses. Risks: MV quality where the mod's fixes do not reach (cloth, hair: falls back to spatial by the depth check); the
  splat's texel coverage (the 0.18.22 surface fill applies to the temporal source too).
- Keep alternate eyes for it (fixed-eye has no native B_prev; under fixed eye the temporal source is A_prev warped spatially + temporally - a
  weaker second source). Measure both; the owner judges in 20 s.

### D2 (one day, host side, offline-testable): make the fixed-eye mode worth choosing
Fixed eye (Ctrl+Alt+A) kills the 36 Hz blink by construction, which is why it reads better the moment the warp is imperfect. Its weakness is the
right eye's permanent disocclusion fill. Give it D1's temporal source from A_prev (the left eye's previous native image, forward by its MVs,
projected to the right eye) as the filler instead of nothing; foreground-biased dilation at silhouettes (the near surface extended one texel
across the edge - MobFGSR `Dilate.comp`), and the layer budget's near texel rule. Then A/B D1-alternate against D2-fixed in the headset.

### D3 (particles, mostly done): keep 0.18.26's same-moment transparents; do not reopen Plan B
`afw_trans_src 2` already takes fire / sparks from A's newest image through the nearest surface (0.2 % of pixels, same moment). What is left on
particles is parallax placement of depthless fire (a few px at 2 m) - acceptable - and the cover gate's misses. Plan B's "exact transparents for
eye B" costs the container problem of §A; with D1 in place, the temporal source also covers particles attached to the hands (the lit fuse, the
blade's fire) because they move with the MVs of what they ride on. Leave `afw_other_trans` off and remove its install burden (the faulted-flag
dance) once D1 ships.

### D4 (last, weeks): the near-field pass in the z0 container
Only if D1 + D2 are not enough for the hands: the masked z0 half (own allocator epoch, PREP, frozen clock) with 0-13 bisected to what the near
passes need, the near set by C.1 / C.2, the keys compacted by `obCompact`, B's near colour + depth into the existing layer (`GV_LAYER_NEAR`,
the host's composite already takes it). Budget it at 5-9 ms of game thread per tick before starting: at 72 Hz that is the whole margin.

### Not worth doing
- Lower-rate second full frames for the hands (D's option 2): a hand at 24 Hz against a 72 Hz background reads worse than a warped hand.
- More silhouette rules in the splat (0.18.23 / 0.18.25 / specks): the frames showed each rule trades one artifact for another at the same 36 Hz.

## E. Offline vs the game
| Work | Offline (Wine tests, afwmath mirror, raw captures) | Needs the simulator / game |
|---|---|---|
| D1 host: temporal splat source + the per-pixel choice | yes - afwmath mirror, `cap_*_velocity_*.raw`, HLSL compile | the final look |
| D1 game: velocity publish (shared image v31) | the shared-block layout test | yes (the copy, the fence) |
| D2 fixed-eye filler + dilation | yes | the A/B |
| C.1 / C.2 record map | - | 10 min flat |
| B's allocator instrumentation | - | one simulator tick |
| D4 | - | weeks |

## F. For the owner - paste to the main thread
> Read `docs/AFW_SECOND_RUN_VERDICT.md`. A: the appended-V2 second run inside one engine frame is not viable for passes 0-13 (the producers:
> frame allocator 0x1EBAE48 / view constants / upload ring written by jobs) - the washed-out native eye and the driver crash are the same
> cause, one frame = one allocator epoch; the only correct container is z0's second half (own FrameBegin), and that costs ~8 ms for 0-13 alone.
> Stop Plan B / the near pass in V2. B: if anyone insists, instrument 0x576E80 / 0x50D9BF per run instead of mask bisection. C: add `e + 0x130`
> (the render component) and `*(e + 0x2F8)` (the model instance) to the near set, and get the map empirically - Ent_Hide the dagger one tick,
> diff the pass key lists. D, ranked: (1) PureDark's CombinedWarping, which the host never had - publish eye B's CORRECTED motion vectors
> (rigidmv / mvfix, from `dep::onVel`'s velocity resource) with its depth, and add a second splat source: B's previous native image displaced by
> -v * ticks, chosen per pixel where A's warp has a hole / fringe / the moving bit / is near, depth-checked, luminance-gated; testable offline with
> the afwmath mirror and the cap_*_velocity raws. (2) Give fixed-eye the same temporal filler from the left eye's previous image + foreground
> dilation, then A/B the two in the headset. (3) Keep 0.18.26's same-moment transparents; leave afw_other_trans off. (4) The near pass only in
> the z0 container, budgeted first.
