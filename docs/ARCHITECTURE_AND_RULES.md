# Architecture and working rules

This is the canonical source checkout. Build dependencies and instructions live here;
no separate AI handoff folder is needed. Local research, captures and installation
receipts are deliberately excluded from publication.

Build and publish from this checkout only after reconciling newer work made elsewhere.
Folder location and modification time alone do not establish which code is newest:
compare content and provenance, preserve the current mod/host fixes, and port reviewed
changes rather than replacing whole source trees. The launcher's production UI is now
`launcher/ui/`; `ui-kit/` is a design/reference copy, not the build input. Build the
exact staged source that will be committed and record the commit with artifact hashes.

## Architecture and file map

The game loads `xinput1_4.dll`; `GoTVR/GoTVRHost.exe` owns the OpenXR session
out of process. Their shared-memory contract is `mod/src/gotvr_shared.h`.
Rebuild and install both programs whenever that contract changes. Never mix layouts.
Current source version labels are DLL 0.22.225, host 0.18.99, shared layout 43.
A version label alone does not identify a build: use its commit and binary hashes.

| Source | Responsibility |
| --- | --- |
| `mod/src/gotvr.cpp` | Game hooks, camera/projection, body targets, combat/input, INI parsing and self-tests |
| `mod/src/host.cpp` | OpenXR session, frame scheduling, composition and AFW orchestration |
| `mod/src/xrafw.h`, `xrafw3.inc` | GPU AFW projection, seed maps and resolve passes |
| `mod/src/afwmath.h`, `afwseed.h`, `afwmotion.h` | Math and CPU references for AFW |
| `mod/src/afw_shader_cache.inc` | Generated shader cache |
| `mod/src/afw_live_policy.h` | Independent AFW experiment switches and guide-oriented defaults |
| `mod/src/xrafwcap.h`, `tools/afwscore/` | Capture format, CPU scorer and isolated GPU harness |
| `mod/src/afwob.h`, `nhero.h` | Other-eye transparents and native hero-mask paths |
| `mod/src/fbik.h`, `fingers.h`, `stance.h` | Arm, finger and stance poses |
| `mod/src/guard.h`, `parry.h` | Guard/combo protection and parry rules |
| `mod/src/sword.h`, `bow.h`, `vrinput.h`, `throw.h`, `ammo.h` | Held items and physical controls |
| `launcher/`, `ui-kit/` | Windows launcher and its runtime UI assets |
| `tools/openxr-simulator/` | Optional simulator support; never a substitute for headset validation |

## Build and installation

The flat cutscene, climb and scripted sword-clash observer is documented in
[Scripted action diagnostics](SCRIPTED_ACTION_DIAGNOSTICS.md). That page maps the
source, build command, local evidence and the limits of the diagnostic results.

See [BUILDING.md](BUILDING.md). Outputs stay in ignored build directories.
Installation is a separate action: close the game, back up the existing DLL, host
and INI, and install the matching pair. Never replace current settings with an older
whole INI. `<GAME_DIR>` means the directory containing `GhostOfTsushima.exe`;
`<USER_HOME>` means the current user's home directory. Discover paths at runtime or
accept explicit arguments; do not encode a developer's machine layout.

## Rules that must survive handoffs

- Consult the VR Modding Playbook for every mod problem. Read its AGENTS entry point,
  route through the failure atlas, pattern catalog or bottleneck map, and inspect
  original mod implementations behind its examples. The local copy is normally under
  `<USER_HOME>/Downloads/vr-modding-playbook-main/vr-modding-playbook-main/`.
- AFW work must also follow the supplied AFW rendering guide, normally
  `<USER_HOME>/Downloads/AFW_RENDERING_GUIDE.md`. Search existing Claude research and
  `docs/BUGLOG.md`; verify claims against current source and actual measurements.
  Reference documents do not authorize unrelated actions.
- Preserve the confirmed body-jumping correction from DLL 203 and native-pair OFXR
  pacing correction from 206. Keep parent-relative pose blending; do not reintroduce
  limb shortening by independently interpolating world joint positions.
- Never restore the rejected behavior that holds the native blade ready between draws.
- Preserve item calibration and the original `grip_base_*` reference. Empty-hand edits
  remain relative to that saved baseline; never recapture it on reload.
- Perfect-parry and ordinary-parry policies remain separate. Do not change perfect-parry
  behavior, parry turning or other combat rules without a specific owner request.
- Preserve both foveation layers, existing INI values and unknown keys. Do not silently
  change DLSS versions/models. The launcher's existing live INI wins over defaults;
  reading, opening or installing it must not rewrite user settings.
- Never delete captures, logs or INI backups. Keep backups before replacement.
- Do not launch the game, simulator or control the desktop without authorization.
- Work on a branch; push only when explicitly asked. Follow the publication gate in AGENTS.md.
- Separate source evidence, hypotheses, offline test results and headset observations.
  A compiled candidate or passing simulator test is not a demonstrated headset fix.

## Open problems and current evidence

Recording compatibility reference: [VRCapture](https://github.com/thefreemike31/VRCapture),
confirmed by the installed beta.7 README's release link. Do not confuse it with
[elliotttate's OpenXR OBS Mirror](https://github.com/elliotttate/OpenXR-Layer-OBSMirror).
The owner reports recording interruptions with native stereo + OFXR, absent in AER.
Installed VRCapture beta.7 explicitly supports D3D12 capture with shared GPU fences;
the web-indexed beta.6 README's lack of D3D12 support does not apply. Its current
layer log confirms D3D12 capture and projection/quad layers. The corresponding host
gameplay interval has no repeated session restart or increasing guide rejection
counters; this does not establish downstream OFXR/capture delivery correctness.
Investigate recording reports, layer ordering, generated-frame forwarding and GPU
queue/fence ownership before changing runtime/session policy. Preserve recording
components and local logs; never publish them. AFW remains parked.

The rejected recording's report identifies an encoder safety stop, not loss of
VR detection: source copies continued, no missed 60 Hz output deadlines or
incomplete compositions were reported, then video/audio queue drops accumulated
and the encoder worker exited with code 3. This narrows investigation without
proving the encoder's underlying failure. The host previously promoted its entire
process to HIGH GPU priority, including OFXR synthesis. A compatibility candidate
uses NORMAL process scheduling during native FG when VRCaptureLayer is loaded,
retaining the HIGH headset-submission queue and restoring the previous process
class outside native FG. It changes no INI, registry, recorder configuration or
history-reset rules. Live recording acceptance remains required.

Native object fades: the old same-frame correction rewound the object stamp but
fed the right eye the already-advanced left fade, advancing it again (64 to 68).
Interior fades now replay the native output rules without a second temporal step
or shared-state write. Endpoint fades retain native evaluation so an object visible
only to the other eye can start its transition. Cut, signed parent-fade and output
flag behavior is checked against the mapped game's routine across 524,288 inputs.
This repairs a concrete binocular LOD fade discrepancy; it does not establish
that the owner's persistent left-eye shadow/light flicker is solved. The previous
paired shadow-history repair was installed and subsequently rejected by the owner
as a solution to that flicker. Keep that rejection attached to the hypothesis.

Subsequent owner recording (Nov 13, 14:16): left-eye shadow/light popping persists;
the owner explicitly reports the right eye is unaffected. The recording is eye 0,
not a simultaneous stereo comparison. Both this run and the preceding rejected run
report an actual 90 Hz runtime; the configured 72 Hz request was unavailable in
both. Do not attribute newly worse body jitter to a new refresh-rate change on
that evidence. Gameplay produced roughly 31–34 native pairs/s; body diagnostics
observe older hand tracking times than camera tracking times, but do not establish
the jitter's cause or magnitude. Preserve accepted tracking pending causal evidence.
VRCapture completed normally with no encoder safety fault, but reported 250
controller video drops; this is improvement over the previous failed take, not
proof of full recording compatibility. One early stereo guide gap was followed
by stable reset/rejection counters. The GPU scheduling candidate was active.

These remain unresolved; publishing source does not mean they are fixed or installed.

Native-stereo celestial glow: an off/on/off GPU capture reproduced the right-eye
moon query returning zero reference pixels while the left returned a visible moon.
Identical-camera controls matched. The native angular query builds a unit sky quad,
but the right-eye camera-relative VP contains a finite-world eye-origin translation.
`celestial_query.inc` removes that translation from a private camera copy only for
the two signature-checked celestial query calls. Local lamps, the world camera,
depth testing and AFW are unchanged. The live comparison restored the missing
right-eye halo, and disabling the correction reproduced its loss. A lowered-view
sample retained partial occlusion independently in each eye. The analytical
projection fixture and both focused-check configurations pass. This establishes
the captured moon-query repair, not headset acceptance or a general fix for
left-eye shadows, light culling or missing particles.

Native-stereo projection jitter: the right render freezes the game-camera cache
through `g_lockGame`. With jitter pairing disabled, that could preserve the left
render's raster jitter in the right render's identity-rect temporal-camera pass.
`hSlot43` now removes jitter in that recognized unjittered pass independently of
pairing, while retaining the eye's asymmetric projection and actual raster jitter.
An off/on/off still-view capture reproduced right-eye static-edge shimmer and
reduced its common-view difference from 9.14 to 1.29, returning to 8.78 when off.
Left-eye differences stayed near 1.2. This establishes the captured native-stereo
motion-matrix defect, not general shadow-culling or OFXR/headset acceptance.
AER/AFW policy, the saved jitter setting and both foveation layers are unchanged.

Native-stereo shadow validation: the velocity optimization can skip its private
pass when the engine already has the correct eye reprojection. Previously that
also cleared the private-velocity flag consumed by pass 25, which then rejected
its otherwise restored shadow history path. A producer stamp now distinguishes
valid native motion from absent motion, matching resource, render, eye and camera
matrices. This enables the existing shadow-history modes without duplicating the
velocity render. The ownership fixture and focused checks pass; visual shadow
acceptance remains open. Earlier fresh-history negative comparisons that did not
verify an applied override are inconclusive.

Native-stereo shadow fallback now validates matching motion before replacing
the engine's history image. Previously a failed motion check could abandon the
private camera after the image replacement had already occurred. The previous
eye can still be banked, but an unavailable current motion producer leaves the
engine's input intact. This is a source-level fallback consistency repair;
its contribution to the reported shadow flicker is not yet established live.
The isolated native shadow-buffer experiment remains opt-in: repeated captured
comparisons did not demonstrate a repair, so it must not silently activate on
every isolated launch.

Native same-frame shadow-history restoration now treats RT 0x1E and its
fr[10] companion as one sample. Both completed outputs are banked before
testing availability; neither is restored until both and matching motion are
available. Previously the companion was saved only after a main-mask restore,
allowing the first returning eye to combine its own mask with the other eye's
companion. A skipped temporal producer now invalidates both banks, preventing
old images from resuming against newer camera history. A replacement native
resource invalidates the pair even if its dimensions have not changed.
The policy fixture covers incomplete pairs and continuity gaps. This is a
source-level consistency repair, not demonstrated elimination of the owner's
shadow flicker. Per owner direction, do not use the simulator to seek this
artifact again; continue source/executable/capture review. AFW remains parked.

Light-source visibility remains distinct from geometry occlusion. A moving
identical-camera CPU-occlusion on/off/on comparison did not show a reversible
cure in the sampled forest. Actual tiled-light inputs have distinct parameter
and plane allocations, but that does not validate their GPU output lists.
The native producer takes a resource-access packet rather than a command list;
its consumer supports an asynchronous dispatch path. Establish the executing
queue and its completion boundary before interpreting any GPU list readback.
Native tile planes include their translation term; do not extend the celestial
direction-only correction to finite light culling.

The isolated `lighttiles` census observes the native VC tiled-record upload at
`0x77F340`. Its historical "light list" name is not proof that these are local
lamp records. Archived matching-stride shader consumers include projected
material and normal-map processing; identifying the active consumer remains
necessary. Matched tile membership and preserved descriptors validate that
particular upload path only. Full-record hashes also include unused fields:
their observed differences are not evidence of a lighting defect. Do not use
this probe to declare left-eye light-source culling fixed or excluded.

Native OFXR history retention: distinct headset tickets alone do not prevent the
producer from recycling an unconsumed eye image after a render stall. A bounded
timing trace reproduced that overwrite without duplicate paced ticks. The host now
acknowledges matching native guides after queuing its copies; the game allows at
most two unconsumed native pairs beside the displayed pair. GPU leases remain the
authority for safe resource reuse. The acknowledgment contains the render epoch,
and stale hosts, menus, unprimed history and epoch changes cannot hold this wait.
A 100 ms timeout releases it for that unchanged acknowledgment. Acknowledging only
after headset presentation was rejected because it reduced throughput. With queued
copy acknowledgment, a same-run off/on/off comparison held throughput near baseline
and stopped new history resets in the enabled interval; resets returned when off.
This does not establish fight or headset acceptance. The live `near.txt` command
`backlog 0` disables this queue bound without saving settings. Preserve validation
of consecutive motion history; do not hide genuine missing-frame resets.

Loading-transition crash investigation: a minidump identifies `trans::copyAt` calling
`GetDesc` through a released cached HDR target. The DLSS color target can remain the
same while the HDR target is replaced. Cache validity must therefore resolve both
engine records before dereferencing their remembered resources. The source now
relearns the HDR target independently, invalidates incomplete before/after pairs,
guards the other-eye consumers, and bounds failed rescans without sleeping.
The inaccessible-old-pointer fixture and focused checks pass; two isolated launches
reached gameplay without repeating this crash. This is not proof that all crashes
or the separately reported long loading times are fixed.

Flat loading/menu frames must not scan or copy AFW transparency targets or fold
an incomplete transparency pair into depth. Those operations now stop at the
flat-render boundary and invalidate their partial frame state; normal stereo
work resumes from a fresh pair. Guard fixtures pass. Live loading/menu windows
show zero before/after copies and folds, where an earlier loading trace showed
hundreds. This removes unnecessary work, but does not establish that startup or
save loading is faster. A control with the mod DLL removed also showed a lengthy
save load. Keep startup videos, menu presentation and save loading as separate
measurements; do not describe the owner's untested fast travel as a confirmed bug.
The isolated save-load comparison remained 29.31 seconds versus 29.27 seconds
before the boundary guard: no demonstrated loading-speed improvement.

Theatre placement also used a 150 ms wall-clock gap as an implicit menu exit.
Startup logs show repeated placements after slow runtime frames. A visible
theatre screen now retains its world anchor through stalls; leaving theatre,
tracking recovery or explicit recentering establishes the next anchor. Actual
host placement tests pass and the candidate host builds. This change has not
yet received live/headset acceptance and is not a fix for slow disk loading.

The fallback world HUD panel had the same 150 ms re-placement rule. It now
retains its anchor through missed acquisitions and slow frames; explicit UI
context changes, hidden-panel transitions, tracking loss and recenter control
replacement. Switching back from the game's authoritative room-panel pose also
starts a new fallback placement. Actual host placement tests cover preserved
position and recenter/reset behavior and are part of the focused test runner.
This candidate has not received live acceptance and does not establish that
individual bow, enemy or objective icons are stable.

Stationary physical draw: a live trace reproduced native motion state 1 being
deactivated before the player pressed the stick. Ownership must be established by
the physical draw, not by stick movement already being present at launch. Retaining
the idle movement controller as well as walking states allows subsequent native
input to accelerate normally. The bounded comparison changed 46 nonzero-stick draw
samples from zero speed to a peak of 2.739 m/s; varied-stick tests also reached the
consumer and decelerated on release. Preserve action/hero/frame ownership gates;
do not generalize this exemption to rolls, attacks or unrelated native animations.
Headset acceptance and the remaining interruption/sheath cases are still open.

1. **AFW outlines/streaks, armor highlights and distant geometry.** Quality-mode testing
   eventually restored much of the reported performance, but hand outlines and sword
   streaks persist. During the tint test, the ghost-hand outline was untinted, sometimes
   like a large nearby second hand; streaks were described as absence of tint near the
   hilt/blade. This is a discriminator, not proof of a particular resolve branch.
   Some native/world paths intentionally lack tint. Capture native color, depth and masks
   at the visible artifact before assigning blame. Per-lever AFW controls in this source
   have offline checks; full GPU comparisons and headset acceptance are still pending.
   An independent tilted-palm fixture also found valid background samples bypassing
   the guide's edge recovery. Source now restores that check; the live key
   `afw_r3_rescue_miss_only=1` restores the previous optimization. This repairs six
   interior fixture holes but is not a complete hand-artifact fix. Performance and
   actual-game A/B acceptance remain required before promoting this candidate.
   A later real-game capture reproduced missing palm strips while walking and rotating
   controllers. The native palms have valid near depth, but the drawn hero mask omits
   most bare skin while covering gloves and sleeves. Resolve-3 CPU replay matches the
   stored GPU output above 99.8%; a diagnostic depth-band classification removes the
   large palm strips. This identifies a mask-coverage problem, not permission to ship
   a distance-only mask (the AFW guide documents its wall/NPC failures). Repair and
   validate the drawn mask before attributing every strip to the resolve ladder.
   The mask investigation found that movement can expose skin renderers absent
   from the initial hide-difference set. Their draw bindings still identify Jin,
   but use either of two observed binding offsets. Source now recognizes both,
   requiring the exact player owner and binding identity. Repeated moving and
   fixed-pose off/on comparisons restored the missing palms; an actual AFW
   capture also lost the large interior strips. `afw_hero_owner_binding=0`
   (live `nhowners 0`) disables this correction. Small edge artifacts remain,
   and this result does not establish headset acceptance or solve armor shading.
   An outdoor capture also reproduces true black no-source gaps around moving
   hands and forearms after the normal 128-pixel row search is exhausted.
   The row-continuation candidate keeps the guide's six distances first, then
   searches farther on the same row only when no usable candidate remains.
   It accepts confirmed world seeds exclusively; it never stretches hands into
   background. `afw_r3_row_continuation=0` disables it, including through
   `hostlive.txt`. The initial replay removed 188,487/48,979 black pixels across
   the two eyes without changing colored pixels. Wide-occluder GPU parity passed;
   performance optimization and live/headset acceptance remain required. This
   does not reconstruct surfaces absent from both images or solve armor shading.
   A later bounded GPU readback test reproduced empty hero masks despite the
   published valid-mask flag (19 of 120 sampled frames). Clean individual
   captures do not establish this intermittent failure is fixed. The publish
   dispatch now explicitly transitions scratch depth into and out of UAV state
   before copying it; that alone did not fix the empty masks. A subsequent
   provenance test found all 8 empty masks in 120 samples coincided with a stale
   clear recorded in that same frame. CPU render-job ordering is not GPU
   submission ordering: that clear could erase other batches' completed hands.
   Cleanup now runs on the publication queue after game batches, including
   skipped/failed publications, with a separate nonblocking fenced list pool.
   New or uncleared twins cannot replay or advertise a valid mask until ordered
   initialization/cleanup succeeds. Three live tests (moving hands, deliberately
   skipped publication, held katana while moving) yielded 360/360 nonempty masks.
   This fixes the reproduced mask loss; it does not establish headset acceptance
   of every outline, streak or lighting issue. `nhstats N`
   requests at most 120 asynchronous diagnostic readbacks, logs pixel counts,
   writes no capture files and changes no saved setting; `nhstats 0` cancels.
2. **Movement jitter — owner reports basically fixed; investigation paused.**
   The owner explicitly redirected work away from this issue. Preserve the body
   corrections and do not resume jitter experiments without a new report/request.
   Historical investigation: body-under-head
   correction alongside animation, input publication and render clocks; do not reduce it
   to wrists or assume a single cause. Preserve accepted body fixes. Pace the game to one
   tick per headset frame in AFW, interpolate to the tick timestamp where rates differ,
   and require a smooth per-tick hand-delta trace in the simulator before headset promotion.
   Matched tick publication now uses one tracking packet and one game anchor for
   pre-animation arm targets and the render camera. Keep the independently evaluated
   native anchor for the next tick; feeding the selected render anchor back would
   freeze its animation/height evolution. `afw_tick_tracking=0` (live `ticktracking 0`)
   restores the earlier schedule. Two moving simulator traces passed with matched
   timestamps, no repeated samples and maximum hand residual below 0.07 mm; this
   does not establish headset acceptance or remove ordinary shoulder animation.
   AFW's bounded pose wait defaults to 50 ms, retaining the tracking-loss and stalled
   host bypasses. The hand filter coalesces finite samples within 0.5 ms without
   resetting to the raw pose or discarding elapsed integration time. Recenter,
   invalid tracking and clock reversal still reset; calibration is unchanged.
3. **Running camera height/shoulders.** Requested behavior is one third of the existing
   vertical drop with the existing smooth transition, extensible to dodge-roll height.
   Avoid feedback where the corrected camera becomes the next standing-height baseline;
   the earlier threshold/lift approach bounced. A candidate now scales the existing
   animation-height filter about an independently observed standing reference;
   the corrected height never feeds that reference or the filter. Repeated simulator
   sprint traces support the reduced drop. A confirmed double-dodge roll uses mode 16,
   action F64E1DFD6C32C8D1; its stand-up recovery is A1D13458236F7621. The isolated
   roll camera candidate reduced the measured drop to one third and maintained it
   through recovery in two simulator trials. Headset acceptance remains open, and
   the normal-body roll policy now preserves the last normal render pose through
   the first dodge without applying it, holds it only during the confirmed roll
   and recovery, then blends back using parent-relative transforms. A live off/on
   comparison retained normal body height through 127 roll and 233 recovery ticks,
   with essentially unchanged reduced camera minimum (118.86 vs 118.98 cm).
   `fp_roll_body=0` (live `rollbody 0`) disables only this body hold.
   Holding the normal pose alone left shoulders above the lowered camera. The
   body now follows the same camera-height delta through a separate render-only
   channel; the existing two-bone leg solver keeps the feet planted. Native
   animation height and the camera reference never consume this corrected pose.
   `fp_roll_body_camera_follow=0` (live `rollalign 0`) disables this alignment.
   The simulator comparison kept shoulders 24–27 cm below the camera; disabled,
   they reached 19 cm above it. Three-scale checks preserve foot orientation,
   foot position and leg lengths. This is not headset acceptance.
   `fp_roll_comfort=0` disables the roll
   correction; `fp_roll_drop_scale` controls the retained fraction (default one third).
4. **Menu presentation delay — owner reports apparent resolution.** The owner reports
   that the AFW shader change appears to have fixed the delay. Leave this path alone
   unless it recurs; do not attribute that improvement to the uninstalled shared-open
   retry below. Historically the desktop showed the main menu long before the headset.
   Distinguish layer/session readiness from projection/pose validity and shader preparation.
   Source now retries failed shared-image/fence opens with 125 ms to 1 s backoff,
   instead of permanently rejecting that generation after one failed open. A new
   generation bypasses the old delay. Different GPUs and failed runtime swapchain
   creation retain their separate rejection paths. Retry-policy tests and the host
   build pass; retained logs do not identify this failure as the owner's menu-delay
   cause, and live recovery/headset acceptance remain pending.
5. **Native stereo rain.** Either eye loses particles depending on view direction, including
   with OFXR off. Symmetric projection was a compatibility experiment, not an accepted fix.
6. **Input and item regressions.** Recheck blowgun ammo-change hand behavior, controller
   dropout sheathing protection, pause transitions and unintended flute actions against
   actual reports. Do not mark historical attempts accepted without testing.

For the active AFW repair sequence, preserve the review order: A) record Quality-mode
fight performance; B) attribute streaks with tint and independent live levers, preferring
row fill and still-only own-eye shading; C) pacing and timestamp-matched poses with the
simulator trace gate. One change per build, one question per headset run; document A/B
results before installation. The repository cleanup itself changes no gameplay behavior.

## Historical research to retain

### Current regression audit and candidate limits

The owner reports new camera resistance during head movement/grabbing compared
with their last personally tested comfortable build. That build's hash has not
been established. An installation receipt or the preceding Git commit is not
proof of that test baseline.

The audit found a camera compensation mismatch: an early native camera anchor
could be composed with a later native-yaw correction. The candidate retains the
anchor's matching correction and applies subsequent explicit user-turn delta.
`afw_anchor_hold=0` (live `anchorhold 0`) provides the comparison. This has math
fixtures and a physical-draw simulator A/B. A continuous 20-degree head sweep
deviated by up to 15.5 degrees with the correction disabled; enabled, its fitted
amplitude was 20 degrees with maximum residual below 0.00004 degrees. This
establishes that mismatch in the tested draw path, not headset acceptance or
coverage of every grabbing interaction. Direct simulator pose angles are radians;
use its timestamp-evaluated sweep for continuous-motion evidence.

Manual height now subtracts the world-scaled authored reference before applying
the requested physical height. Default height zero remains neutral. Empty-hand
reach permits a 50% extension ceiling only when neither hand holds an item;
existing item calibration is unchanged. Both changes have isolated fixtures.

Still open: armed/directional run and roll classification, preserving the full
gait oscillation while reducing only mean running drop, stale height observations,
retained draw-motion lifetime and continuous analog speed during draw/sheath,
backward-roll gliding, AFW edge outlines, and UI anchor timing. The native action
field is the **last launched action**, not guaranteed currently active animation;
do not use one hash comparison as an ownership/cancellation contract. Clearing
retained draw metadata when native deactivation actually occurs is implemented,
but does not establish that the game's missing deactivation is repaired.

The current candidate tracks a confirmed roll's native action object through its
own stop, rather than replacing it when a directional child action launches.
Simulator forward/backward/right rolls retained the camera/body correction at
all observed deep-roll ticks; left-roll and broader interrupt coverage remain
open. The observed sword-held run and recovery IDs now enter the same mean-drop
policy as unarmed running. Do not gate running on the run-start action's stop:
live traces show gait continuing after that stop.

The native height observer now rejects an already hidden/reused head pose and
checks the active pose buffer's joint count. The hidden head retains a neck or
render-corrected translation, so accepting it as fresh animation feeds our output
back into height calibration. An offline negative control reproduces reference
drift from that mistake. The guarded observer now has live evidence:
armed and unarmed running retain the reduced mean drop;
all four directional rolls held the body at every observed deep-roll tick. A
sword-held backward roll also returned to ordinary mode at zero speed. These
bounded simulator trials do not establish headset acceptance or every interruption.

A separate pause/resume regression discarded the standing reference while the
same skeleton resumed running. The negative trace had 588 running samples with
no reference and no correction. Calibration now belongs to the skeleton and
world scale, independently of transient camera-filter state and render epochs
(menus increment the render epoch). Missing/revalidated heroes still invalidate
calibration. The corrected pause/run trial retained its reference on all 472
distinct post-pause running ticks, with nonzero correction. Offline tests cover
stale-observation recovery without a sudden restoration step, scale/skeleton
changes and preserving gait bob. This establishes the reproduced reference-loss
fix, not acceptance of all running-height behavior in a headset.

Menu exit input quarantine is independently testable with isolated
`menurelease 0/1`: discrete buttons held across the context transition stay
suppressed until released; grips and analog movement retain their ownership.
Helper tests pass. The latest paired live menu trials did not reproduce a deep
dodge in either condition, so do not claim this fixed the reported roll issue
from that comparison alone.

Whole-body diagnostics must use the pelvis, neck and shoulders, not just wrist
target error or the trace's `root` field. That field is the native scene-node
origin, not a transformed skeleton joint; its correction is necessarily zero.
The analyzer now reports the shared torso movement and native/corrected lateral
components separately. The isolated profile supports session-only `bodyunder`
and `headrigid` controls (`0`/`1`, `-1` restores the INI) and records their exact
pose-stage adjustments. Stable wrists alone do not establish stable arms/torso.

`sword_draw_live_input` defaults to 1 in the source candidate. Its additional
hook installs only when enabled and all required native signatures match. It
feeds the game's constrained planar request to the retained walking descriptor
only during the owned draw action, and disables the older root-speed boost.
The isolated profile retains its separate `katananative` A/B switch. Forward
and backward stop/resume traces consumed current requests, including zero;
a natural sheath remained in ordinary locomotion and responded to live input
without this draw bridge. Collision, interruption and headset coverage remain
required; do not infer them from successful compilation.

AFW world-color footprint rejection now defaults on in the source candidate,
with `afw_r3_world_color_footprint=0` available for comparison. It excludes
hand-marked bilinear color taps from world shading while preserving foreground
shading. Targeted GPU checks and a coherent live-policy replay pass; this is
not proof that every displaced outline is removed. Thin-world depth gathers
also now normalize against the allocated texture size and clamp to the valid
depth region at its edges. The prior normalization could sample unrelated
depth when the valid viewport occupied only part of its allocation. Preserve
that distinction in replay tools as well as production shaders.

CPU/GPU output parity proves equivalence, not absence of visible AFW outlines.
The current shader cache matches a fresh compilation. Diagnose silhouette color
footprints, depth/hero ownership and native temporal artifacts from the same
capture before assigning the owner's untinted outline to a particular branch.
Current candidates are source changes, not accepted or installed gameplay fixes.

Earlier AFW research found torn capture inputs when the game rewrote its ring during
readback. Require coherent snapshots before drawing CPU/GPU conclusions. A color/depth
mismatch can carry a pre-existing hand trail through an otherwise correct warp; check
native sources as well as resolve masks. Native-hand and older-own-eye experiments had
mixed outcomes across versions, so historical simulator successes do not establish the
current headset fix. Rendering more than one game eye per displayed AFW frame can erase
the intended performance gain; count produced, consumed and discarded frames explicitly.

The native camera's gameplay-local transform and render-world/projection state have
separate consumers. Preserve that ownership boundary rather than writing HMD state into
all camera fields. Existing seam documentation remains in CAMERA_FINDINGS.md,
D3D12_TRANSPORT.md, INPUT_OWNERSHIP.md, ADDRESS_REGISTRY.md and VERIFICATION.md.
Historical right-eye particle research is a lead; current evidence affects either eye.

The themed item wheel uses Photo mode, Call horse and Play flute; a quick tap heals.
Preserve premultiplied-alpha rendering, the font license and runtime font fallback.
The old integration prompt is not an instruction to migrate existing user settings.


## Owner follow-up, November 10: current priorities and evidence

This section supersedes older open-status claims above. Owner reports that a PC
restart resolved long loading; do not reopen that investigation without recurrence.
Claude's bow-attached UI correction and running head stability are accepted by the
owner. Preserve both. AFW quality/performance research is explicitly parked.

Current candidate changes (not a production installation):
- Running mean-drop fraction is one half, preserving Claude's bob/filter policy.
  Rolls remain one third. Running hilt acquisition multiplier is 3 rather than 2;
  held grip and item calibration are unchanged.
- World-attached UI crop-center offsets are resolved at the UI image's head pose
  before anchor rebasing. Late billboard rotation no longer translates that crop
  center between image updates. The accepted handPoint route is unchanged.
  Offline tests reproduce the old center movement with a held image. This does
  not prove every native UI-anchor/canvas sampling mismatch is repaired.
- Roll ownership cannot survive same-address action reuse or an owner/epoch change.
  A stopped recovery action no longer holds the normal render body forever merely
  because its ID remains the last-launched hash. This is render ownership, not a
  claim that native physics has been repaired in every interruption.
- Bow gesture evaluation advances once per fresh controller snapshot, avoiding
  hand-speed spikes from repeated XInput polling of unchanged tracking.
- Elbow wipe consumes a synchronized saved rendered forearm, not the mutable
  world-joint buffer that can be restored to native animation. Entry uses a swept
  tip crossing with continuity guards. The owner confirmed elbow wiping is intended
  and also requested a flick alternative. blade_flick=1 adds a still/flick/settle
  detector, outside combat, with small hand travel and a two-second cooldown.
  Both routes request the existing native clean chord; blood removal itself still
  needs a positive in-game observation. Do not describe the request as that proof.
- diagnostic_test=1 in the separate flat observer profile selects numpad 1 cutscene,
  2 scripted clash, 3 bamboo, 4 haiku, 5 hot spring, 6 climbing. Legacy diagnostic shortcuts are
  disabled in that mode. See SCRIPTED_ACTION_DIAGNOSTICS.md and the dedicated
  tools/activity-diagnostics.ini. These are labels, not verified activity detectors.

Evidence for this candidate: all three profiles compile; focused offline checks,
20 observer parser fixtures, and the headless launcher height/scale test pass.
Gesture fixtures cover swept entry and flick activation/rejection at 30/60/90/120 Hz.
A bounded simulator bow pose produced one BOW (gesture) request and then rearm
suppression. Native bow-animation acceptance was not separately recorded.
Two early run/jump/dodge attempts were airborne and are invalid roll evidence.
A landing-timed attempt entered confirmed roll/mode 16, applied body hold, and
returned to mode 1. It ended near a rock face: zero final speed is not sufficient
free-space evidence for the reported infinite slide. Keep that owner regression open.
The game was closed and original installed binaries restored after testing.
Only the two requested production INI values changed, with a local backup.

Still required: free-space and sword-held run/jump/roll interruption checks; headset
acceptance of world UI, elbow wipe and flick; labeled native activity positives and
controls before bamboo body ownership, controller-specific sequence prompts, haiku
and hot-spring first-person behavior can be enabled. Do not invent action IDs from
activity names or mistake flat UI labels for verified native ownership signals.


## Recorded activities, November 10 continuation

Owner recordings now support candidate cutscene, bamboo, haiku and paired-clash
policies; details and reproducible checks are in SCRIPTED_ACTION_DIAGNOSTICS.md.
These supersede the earlier statement that no activity positives were available.
The two dropped bamboo windows are not acceptance evidence. Do not reinterpret
runtime member keys as semantic enums or revive the unproven clash-outcome-6
hypothesis. Native animation owns the body/sword during first-person activities;
HMD tracking retains ownership of the view. Activity input has entry/exit release
quarantine. Shared protocol v41 appends prompt ownership, preserving old offsets;
the DLL and host must ship together. No unrelated INI values or AFW code changed
for these systems. Offline replay/build success does not establish VR acceptance.

This activity revision is installed as a matching production DLL/host pair after
backing up both binaries and both profiles' INIs. Settings hashes are unchanged.
All three profiles compile, focused combat/input checks and 20 observer parser
fixtures pass. The clash body includes its pre-pair lead-in and post-pair recovery;
facing requires the matched opponent and caps peak turn speed at 120 degrees/s.
The local build/activity-systems-20261110 folder contains the raw recording,
replay results, build logs and LATEST_INSTALL.txt pointing to the backup/receipt.
No game or simulator was launched for this activity implementation. Headset
acceptance and unrecorded activity/scene coverage remain open as documented.


The November 11 clash candidate additionally recognizes synchronized native
hostile pairs without animation-ID matching. See SCRIPTED_ACTION_DIAGNOSTICS.md
for the gates, recovery ownership, observer evidence and limitations. The owner
thinks the recorded boss was Ryuzo. A second boss and unfamiliar pre-pair lead-in
remain unverified; synthetic hash replacement is not cross-boss acceptance.

The November 11 paired-combat candidate is installed as a matching production
DLL/host after all three builds, integrated checks, policy fixtures and 20 parser
tests passed. The initial integrated check caught an unavailable frame-counter
read; launch observation now validates and reads the native simulation counter,
not a virtual per-eye counter. Installation backed up both profiles and binaries;
all INI hashes stayed unchanged. Regular play_mode=vr, xr=4, vr_same_frame=1 are
already set. Local build/universal-clash-20261111/LATEST_INSTALL.txt identifies the
receipt. No game was launched and cross-boss/headset acceptance remains open.


## Owner VR rejection, November 11 (active, not accepted)

The installed activity build is rejected as complete. Preserve every item below
until demonstrated; do not mistake compilation for a fix. AFW remains parked.

- Remove activity legend/debug panel, including clashes. Actual bamboo sequence
  glyphs must represent the active VR controller; a legend is not a substitute.
- Ryuzo combat slowdown: saved local logs show about 32–35 stereo pairs/s, second
  render about 14.6 ms. No evidence yet that the paired-action detector caused it.
- Blue attacks must not become held blocks. Logged blue contacts are parries or
  rejected defence, not outcome 9; owner symptom still needs a discriminating test.
- Cutscene/fast-travel exit facing; black fade out/in around scene ownership.
- Bow acquisition requires reaching over the shoulder, not squeezing at the chest.
- Billboard roll with head; left-only lit smoke; left-eye object/shadow pop-in.
- Cutscene bar framing and world-panel UI sharpness.
- Native idle animations intermittently appear at rest.
- Desktop recording mirror: owner clarified 16:9 crop of existing image, no extra
  render or wider headset FOV; desktop_mirror_widescreen defaults on.

Current uninstalled candidates: activity legend removed; shoulder-side/back/height
reach gate; physical-input-only idle activity detection; native classified-normal
requirement for injected block fallback; yaw-only scene/load alignment; v42 scene
fade handshake; desktop-only 16:9 GPU crop. New mirror GPU fixture proves cropping
and unchanged source pixels. Fade policy and bow reach fixtures pass; integrated
checks pass at this stage. Production compiles. No live acceptance or installation
for this regression batch yet. Local evidence: build/activity-regressions-20261111.

Follow-up evidence: the isolated native-stereo run displayed the desktop 16:9
mirror and reached idle hold weight 1.00 with controller inputs released. The
initial attempt lacked the isolated-profile opt-in and ran without mod hooks;
it is not VR evidence. Focusing the simulator preview paused the game, so that
preview is not gameplay-image evidence either. All temporary binaries/profile
files were restored with matching hashes, and the regular INI hash is unchanged.
The GPU mirror fixture additionally covers square/ultrawide letterboxing and
unaltered source pixels. Fade acknowledgments now require a recorded upload;
a full overlay budget cannot silently omit the transition layer.

The saved owner fight log does NOT establish healthy frame generation: near the
recorded clash (25693906–25697875), guide status 4 means invalid_input in the
bundled OFXR source, while later status 6 means used. History-gap reset counts
rose from 200 just before the clash to 500 later in that combat interval; these
are per-eye cumulative counts, not 500 separate stutters. Native production was
about 29–32 pairs/s in the surrounding host windows. Guide acceptance/used counts
are not generated-frame presentation receipts. Added input-rejection detail to
the existing ten-second status log; continuous generated output still requires
bridge-side presentation evidence. Do not hide gaps by claiming skipped-frame
motion vectors reference the last displayed frame.

Further regression-batch checks (still uninstalled):
- The host now releases unselected, GPU-complete candidate image leases directly
  after pair selection. Selected images and outstanding GPU reads remain leased.
  The fixture includes the actual host lease implementation and verifies that
  writers cannot reclaim an in-flight image. This removes an avoidable producer
  stall; its contribution to Ryuzo performance has not been measured live.
  New drop counters distinguish allocator, texture-lease and pending-present loss.
- Blue-block fallback requires classification of the current contact, not a
  cached prior attack. Fixtures cover a native block-capable but blue-tagged attack
  and a failed current classification after a previously normal attack.
- The full-view UI shader no longer applies the HUD additive-black key to native
  cinematic bars/fades. The actual shader GPU fixture verifies opaque black and
  white survive in full-view mode while HUD black still becomes transparent.
  This does not establish that cinematic framing is correct.
- Failed effect upload allocation cannot masquerade as complete initialization;
  allocated resources are released and no missing upload is dereferenced. UI
  pipeline format-change failure also clears its previous ready flag.

All three profiles and focused checks passed before the final host-only changes;
the updated common host compiled and was copied to each candidate output. The
UI GPU fixture is tools/ui_black_key_gpu_test.cpp. Regular installed files and
INI values were not changed by these background checks. Remaining live and RE
work above stays open, especially actual bamboo glyph replacement, per-eye
lighting/pop-in, billboard roll, UI sharpness, framing and fight performance.

Owner correction, November 11: install completed, checked builds by default;
do not withhold installation merely because other issues remain unresolved.
Installation does not close those issues or establish headset acceptance. Keep
backups, install with the game closed, preserve settings, and never push without
explicit authorization. This supersedes earlier interpretations that every open
issue must be solved before installing a checked increment.

The activity-regression production DLL and matching host are now installed.
Both destination hashes match the candidate binaries; both profiles' INI hashes
are unchanged. Backup and receipt: local
build/activity-regressions-20261111/install-20261111-110040.
No game was launched for installation. The unresolved work above remains active.

November 11 owner rejection after installation: stuttering persists; cutscene
orientation is wrong; load/respawn must align the drawn body with the headset;
after death dodge healed and the native sword appeared to sheathe. These are
active regressions, not acceptance of the preceding batch.

The saved 11:03 run proves the stale Iron Will gate: new hero/full health at
30388359, then another Iron Will D-pad-down injection at 30391515. The old gate
used a six-second downed timestamp. The repair reads current hero health, rejects
invalid/missing heroes, living low-health heroes and flat/menu contexts. The
first integrated check exposed an unguarded hero-global read without a game;
that read is guarded and the focused suite subsequently passed.

Cinematic yaw now has an entry reference independent of gameplay turn hold;
head motion within the scene remains free and gameplay compensation is retained.
New-hero observation arms alignment until a valid living first-person hero is
available, covering respawn/initial load without relying on a 30-m camera jump.
All three profiles compile; the matching production pair is installed with
hash verification and unchanged INIs. Local backup/receipt:
build/death-facing-regressions-20261111/install-20261111-111519.
These orientation changes still need headset acceptance.

Stutter evidence: OFXR queue mismatch counter rises to 292, invalid rejects to
298 and history-gap resets to 126 by 30383781. Game publications in sampled
windows have busySkip=0. Do not declare the early lease release a complete fix.
Investigate guide publication versus GPU submission/consumer queue ownership;
queue_mismatch can also mean no compatible candidate, not only pointer mismatch.
The sword state remains DRAWN in the mod through respawn; a native sword sound
occurs after the erroneous healing request. Preserve that distinction rather
than resetting or blindly toggling the physical sword state.

November 11 resumed review found three additional source defects. Effect upload
scheduling consumed its dirty signature before swapchain acquisition; it now
commits after upload recording and retries acquisition failures. Opaque-frame
acknowledgments are bound to the transition request that produced the image,
so an older black frame cannot acknowledge a new scene transition. The actual
host scheduler fixture covers the retry and stale-receipt cases.

OFXR history is now preserved when neither eye acquires a replacement image;
partial acquisition, unguided replacement, stale production and invalid native
context still retire it. Policy fixtures cover each case. This removes one
unnecessary reset path, not a demonstrated repair of the owner's fight stutter.

Idle suppression incorrectly counted persistent capacitive finger contacts and
an unbound grip as native action input. The idle gate now checks action buttons,
trigger and radial stick motion; an explicitly bound grip still counts. Fixtures
cover the held-sword touch bitfield, all resting finger bits and deliberate input.

All three profiles and the focused suite pass for this batch. Local build hashes,
source hashes and remaining tests are in build/resume-20261111/receipt.json and
remaining_work.json. These outputs are not installed: the game drive was absent
from both normal and elevated filesystem checks. No regular INI was changed and
no game was launched in this resumed session. Recheck actual installed files
and back them up once access returns; preserve current settings. No new headset
acceptance is implied, and all remaining issues listed above stay open.

Drive access subsequently returned. The resumed production DLL and host were
installed with backups and matching hashes; the regular INI stayed unchanged.
The local install receipt is build/resume-20261111/install-20261111-154844.
The isolated OFXR test then exposed an independent simulator defect: its runtime
rejected nonempty explicit API-layer lists after the loader loaded the layers.
The repaired runtime passes instance creation with OFXR and the no-explicit-layer
control. See tools/openxr-simulator/explicit-layer-create.patch. This does not
establish frame-generation presentation or resolve the owner's stuttering.

The subsequent bounded isolated run reached gameplay with OFXR ready, no reported
control errors and increasing used-guide counts. Queue mismatches stayed zero;
history-gap resets and invalid-input rejections still increased. It was not a
combat reproduction and does not close performance work. Idle suppression reached
full hold with inputs released. The game/host were closed, logs retained, and the
production DLL plus original isolated host/INI/simulator restored with matching
hashes. Regular settings were preserved. Bridge-side logging needs the module's
`ofxr_bridge.ini` (underscore), not a hyphenated filename in its profile folder;
the latter does not enable the pinned bridge flight logger.

November 11 repeat-frame repair: native DLSSG previously released a new XR color
image even when repeating the same game pair, while guide publication correctly
deduplicated that pair. The host now keeps the already released pair, original
pose and matching depth when both identities, epoch, freshness, published guides
and released swapchains match. New/partial/stale/context-changing pairs follow
the normal acquire and history-validation paths. AFW is unchanged.

All three profiles and focused checks pass. A bounded isolated comparison in
the same stationary scene recorded 896 successful native DLSSG evaluations and
no guide-rejection events in the measured window; host invalid rejects stayed
zero. The earlier build accumulated invalid rejects in that scene. This does
not establish Ryuzo performance, headset acceptance or compositor delivery.
The production pair is installed with unchanged INI and verified hashes; local
receipt: build/resume-20261111/repeat-pair/LATEST_INSTALL.txt. Game/host closed.

Prior-art checks: Cyberpunk VR's Framegen/Presenter.cpp at revision
e91394502e1cd1c10e95243f8f6a5b8ac4cb1a9e distinguishes repeated captures and native
frame identity, and explicitly rejects an external OFXR layer when its own
generator is enabled. It is a contract reference, not an external-OFXR recipe.
Rever's binding-queue workaround is already substantially represented in the
pinned bridge's runtime binding-queue path; do not apply its old-version switch
blindly. OFXR's UEVR delivery research also distinguishes generated work from
frames delivered to the compositor. Preserve those evidence boundaries.

November 11 activity pause repair: scripted activities returned before advancing
menu-exit ownership. The integrated input fixture reproduced a fresh A press
being blocked after pause inside Bamboo, with wasFlat still true. Shared context
handling now runs before the activity return. Held menu presses remain blocked;
release and repress reaches the native activity. Full checks and all three
profiles pass, and the pair is installed with backups and unchanged INI. Local
receipt: build/resume-20261111/activity-pause/LATEST_INSTALL.txt. This is offline
input-path proof, not acceptance of native bamboo glyph replacement. Playbook
INPUT-002 / FAIL-INPUT-002 supplies the press-owner transition principle.

November 11 world-UI publication repair: the host already rebases world icons
from their UI image anchor into the shown scene anchor, but native stereo
publication did not provide the latter (only AFW did). The native publication
paths now attach their exact-frame anchor inside the slot seqlock. Missing or
flat frames remain invalid; scene poses, guide fields and AFW publication are
unchanged. Bow/hand-attached UI retains its separate handPoint mapping.
The integrated fixture verifies native metadata, missing-frame/flat rejection
and the 7-cm scene/UI movement correction. All profiles/checks pass; a bounded
isolated run found valid anchors in 597/597 sampled native gameplay records.
There were no visible world-icon targets in that scene, so visual acceptance
remains open. The installed pair and backups are recorded in local
build/resume-20261111/native-ui-anchor/LATEST_INSTALL.txt. Regular INI unchanged;
isolated files restored with matching hashes; game and host closed.
Prior art: the playbook UI chapter links VRExpansionPlugin revision
4e52c69393271f3abce11d22c5265aa14373cb6e, VRStereoWidgetComponent.cpp: its explicit
transform/texture descriptor and optional prior-transform delay were verified
in source. The engine-specific tracker/world workaround was not copied here.

November 11 combat follow-up: failed contact classification previously left the
attacker cache at an earlier normal attack. The later HitProc fallback also
accepted unknown as blockable. Failure now revokes cached block permission, and
that fallback requires verified normal classification. Native successful
defence and blue parry outcomes are preserved. Integrated regression checks and
all three profiles pass; installed with backups and unchanged INI at local
build/resume-20261111/blue-hit-fallback/LATEST_INSTALL.txt. A real blue-attack
combat run is still required for acceptance.
The longer native-UI test also exposed periodic OFXR history gaps (invalid
rejects 24, per-eye resets 26 at the last sampled gameplay status, queue mismatches
zero). The earlier clean ten-second window is not sustained-stutter acceptance.
Keep frame cadence and producer/consumer history work open.

November 11 cinematic framing repair: full-view UI used scene FOV including
off-screen render margins. It now selects raw runtime lens FOV (before render
symmetry) and the existing display-time locate when available, with rendered
view fallback only if tracking views are unavailable. Shared binocular plane,
UI source pixels and full fade coverage remain. Actual host selector and
coverage fixtures pass, production builds, and the common host is paired with
the unchanged checked diagnostic DLLs. Installed with unchanged INI at local
build/resume-20261111/cinematic-framing/LATEST_INSTALL.txt. Actual cinematic
framing still needs visual acceptance.

Native OFXR pacing now accounts for a newer host pose actually consumed by the
camera after the tick-start wait, matching the existing AFW accounting principle.
Wrap, odd-sequence and stale-sample checks pass. A bounded two-minute native
simulator run added no guide rejection or history reset after startup; the newer
packet path did not trigger, so this does not establish a causal performance gain
or close the combat/compositor stutter issue.

`menu_projection_non_native` now supports `2` to disable the menu-background
projection in every mode. `0` preserves it only for native same-frame and `1`
enables it in all modes. Both the retained-scene and blank fallback paths use
the same selector. This does not disable actual menu quads or transition fades.
The mode matrix passes offline; owner settings are not rewritten on installation.

Detected fast travel now queues the same readiness-gated facing request as
respawn/cutscene exit. The old distance-based load path called alignment before
first-person ownership was ready. An actual input-build fixture reproduces that
early recenter before the change and verifies deferred, retained, once-only
alignment afterward. Ordinary pause-menu direction preservation is unchanged;
headset transition acceptance remains open.

November 13 owner video follow-up: the recording intentionally shows the left eye;
the owner reports the right eye is clean and changed Virtual Desktop to 90 FPS /
90 Hz. Do not reject that report because two recent host logs both show 90 Hz.
The video-matched native/OFXR run delivered roughly 31-34 new stereo pairs per
second during gameplay, not 90 native pairs. One early history gap was followed
by stable counters. This does not prove the cause of body jitter or left-eye
lighting loss. VRCapture completed this recording, with output repeats/drops;
recording compatibility is not fully accepted.

Native tracking follow-up: early body publication previously ran only in AFW.
The native path now prepares the coherent head/hand snapshot before the body
update and retains its anchor across both native render IDs. Epoch, owner,
activity, age and teleport guards remain. The independently observed native
anchor feeds the next tick, avoiding feedback into the height filter. Calibration,
bone lengths and height parameters are unchanged. Focused checks pass in normal
and isolated profiles; the isolated pair builds and is installed with a backup
and identical INI hash. This is a timing candidate, not headset acceptance.
Local receipt: build/lighting-followup-20261113/install-20261113-143521/receipt.json.

Lighting investigation: native FrameView calls 5836F0 at 5A0922 in both eye
renders. It clears owner+280 and toggles owner+288 on every call. Therefore the
claim that the right eye simply reuses the left eye's cached SLightParams is not
supported. The frame-end routine 580B50 copies parity-selected CPU upload buffers
(+5A8/+5E8) into common GPU destinations (+638/+678) via 4FAE70, which records
CopyBufferRegion and resource transitions. Async queue ordering and upload-buffer
retirement still require evidence; double buffering alone neither proves nor
rules out a lifetime fault. Follow Direct3D 12 multi-engine fence ownership:
https://learn.microsoft.com/en-us/windows/win32/direct3d12/user-mode-heap-synchronization
The isolated build automatically records a bounded first-gameplay consumer census
(16 dispatches and at most eight producer pairs, ten seconds). No GPU readback,
INI edits or simulator shadow hunt. Left-eye shadow/light popping remains open.
