# Fewer particles in the right eye (same-frame and alternate-eye, TAA and DLSS): diagnosis and the tests that settle it

> 2026-11-07 fact-check: this is historical hypothesis material. Later census
> and captures exist; see BUGLOG 0.22.167 / November 5 N7 and
> [the current evidence review](ARCHITECTURE_AND_RULES.md).
> Do not restore second-render simulation time based on this document.

Written 2026-10-31 by the second Claude thread. Evidence: BUGLOG 0.22.52-0.22.55 (owner: "the right eye has less particles playing than the left";
"TAA had the same particle issue"; "also with same-frame off" = alternate-eye; **0.22.55 under AFW: "the particles were fine in both eyes"**),
0.22.72's transparency research (the particles are drawn in passes 45-56: smoke / mist pass 52, embers / sparks 50-52, glows 47-49; pass bodies run
in chunks on child contexts / job threads), `hClock` (`gotvr.cpp` L2424-2427: the frozen right tick gets `dt = 1e-4` and four other clock fields
zeroed), `hPassBody` (L11715-11730: the PARTICLES/s census counts render items `view + 0x13C4 + pass*8 .. +0x13C8` per eye - never run with the
census on, so no numbers exist). Tags: `[FACT]` recorded, `[INF]` inference, `[TEST]` what to run.

## 1. What the evidence pins down

| Mode | Right eye's particles | What the right eye renders |
|---|---|---|
| AFW | fine `[FACT 0.22.55]` | a render of **its own simulation tick** (every tick simulated, one eye per tick) |
| Alternate-eye | fewer `[FACT]` | the **frozen** tick: the left tick's simulation state re-rendered with `dt = 1e-4` and clock fields `c[2], c[6], c[0xE], c[0x12]` = 0 |
| Same-frame (Z0) | fewer `[FACT]` | a **second render of the same tick** (variant N keeps the frame counter), queued behind the first |
| Flat / third person | fine | one render per tick |

The one thing the two failing modes share and AFW does not: **the right eye draws a simulation state that has already been "prepared for rendering"
once (same-frame) or was never prepared for this tick at all (frozen tick, dt ~ 0)**. The particle renderers of this engine prepare their draw data
per simulation step - a CPU culling / list-building job and a GPU simulation dispatch that writes positions and an indirect-draw count - and both
failing modes break the "one preparation per render" assumption. TAA vs DLSS makes no difference because neither touches that path `[INF]`.
It is not the second render graph's pass masking (alternate-eye has no second graph) and not the upscaler.

## 2. Two mechanisms - either or both `[INF]`

- **M1 - the CPU render list is built once per simulation step, for the camera of that step.** The particle / VFX update job (a per-tick job on the
  game thread or a worker) culls systems against the *current* view and appends render items for passes 45-56. In same-frame, run 2 (right eye)
  reuses the list built for run 1 (left camera): systems just outside the left eye's frustum but inside the right eye's are missing on the right
  edge - "fewer". In alternate-eye, a job that early-outs on `dt < epsilon` (or on one of the zeroed clock fields) leaves the left tick's list in
  place - same effect, every right tick. Signature: **PARTICLES/s right < left** (item counts).
- **M2 - the GPU particle data is consumed or ping-ponged per step.** The simulation dispatch writes the alive list / indirect args once per step;
  the draw consumes them (a counter reset after the draw, or a double-buffered state indexed by the frame counter). Run 2 of the same tick finds a
  consumed count or the other half; the frozen tick's dispatch with `dt = 1e-4` (or a zeroed field) may skip writing. Signature: **PARTICLES/s equal,
  the picture still short** - the items are issued, the GPU draws nothing (or a stale half) for some systems.

The `hClock` fields are the strongest single suspect for alternate-eye: `c[0]` (dt) is left at `1e-4` but `c[2], c[6], c[0xE], c[0x12]` are **zeroed**;
if the VFX update reads one of those as its own delta (an "effects time", a smoothed dt, an accumulated time), it does nothing on every frozen tick,
and whatever it would have rebuilt (list or buffers) stays as the left tick left it. AFW never freezes a tick - which is exactly why it is fine.

## 3. Tests, in order (simulator or flat; each is one run) `[TEST]`

1. **The census, finally.** `debug_particle_census 1`, stand at a campfire with smoke (the village), 20 s in alternate-eye, 20 s in same-frame
   (Ctrl+Alt+F12 toggles), read `PARTICLES/s` left vs right for pass 56 and for all passes 45-56 (extend the census to count passes 45-56, not pass 56
   alone - 0.22.72 showed pass 56 is only the sky glow). Right < left -> M1; equal -> M2. Cost nothing; this was the missing measurement in 0.22.54.
2. **The clock fields (alternate-eye only).** `near.txt` switch: on the frozen tick zero only `c[0] = 1e-4` and leave `c[2] / c[6] / c[0xE] / c[0x12]`
   as the game wrote them (one at a time if the first try changes other things - they were zeroed to freeze animation / physics). If the right eye's
   particles come back with one field restored, that field is the VFX delta: M1 or M2 via the early-out, and the fix is to feed the particle update a
   non-zero delta on the frozen tick while the rest stays frozen (see §4).
3. **Who writes the render-item ranges.** A write watch / log on `view + 0x13C4 + 45*8 .. 56*8` (the item ranges `hPassBody` reads): which function
   fills them, on which thread, once or twice per tick in same-frame, and whether it runs on the frozen tick. That function is the particle list
   builder; its early-out condition is the M1 cause.
4. **ExecuteIndirect counts (M2).** Log the indirect-args buffer contents (a small readback) of the ExecuteIndirect / DrawIndexedInstancedIndirect
   calls recorded in passes 45-56, per eye and per run: run 1 non-zero, run 2 zero (or half) = consumed per step; identical = not M2.
5. **Control:** the same campfire under AFW must show equal counts and equal pictures (it did in u0255).

## 4. Fixes by outcome

- **M1, same-frame:** run the particle list builder a second time with the right eye's camera before run 2 (the same-frame second half already
  re-runs the view-constant pass 13 and the occlusion setup with `camA` swapped; add the VFX list builder to what runs again, or widen its cull frustum
  to the union of both eyes for run 1 - the union-FOV trick the mod already uses for AFW rendering - so the one list covers both eyes; the few extra
  items cost nothing).
- **M1 / M2, alternate-eye:** give the particle update its own delta on the frozen tick. Cleanest: identify the field from test 2 and set it to the
  real pair dt on the frozen tick **only for the VFX update** (hook the update's read, not the global clock), so particles advance once per pair as
  before and the list / buffers are rebuilt for the right camera. Alternative with a cost: do not freeze the right tick (what AFW does) - double
  simulation per pair, the reason the freeze exists.
- **M2, same-frame:** bank the particle indirect-args / alive-count buffers after run 1's simulation and restore them before run 2's draws (the
  pass-25 / fog bank pattern: a `CopyResource` pair on the game's list), or skip the "consume / reset" step in run 1 so run 2 reads the same counts.
- **Or accept:** AFW is now the primary mode and does not have the bug; alternate-eye and same-frame are fallbacks. If the owner no longer runs them,
  log the census once for the record and close the item.

## 5. For the owner - paste to the main thread
> Read `docs/PARTICLES_RIGHT_EYE_DIAGNOSIS.md`. The right eye's missing particles are a "render without a fresh simulation step" problem: AFW
> (every tick simulated) is fine, the frozen alternate-eye tick (`hClock`: dt 1e-4, four clock fields zeroed) and same-frame's second render of the
> same tick are not. Run §3: (1) `debug_particle_census 1` at a campfire in alternate-eye and same-frame, counting passes 45-56 - right < left means
> the CPU list is built once per step for the left camera (M1), equal means the GPU data is consumed per step (M2); (2) restore the zeroed clock
> fields one at a time on the frozen tick; (3) log who writes `view+0x13C4+pass*8` for passes 45-56. Fix per §4: rebuild the VFX list with the right
> camera (or cull to the union frustum) for same-frame; give the VFX update a real delta on the frozen tick for alternate-eye.
