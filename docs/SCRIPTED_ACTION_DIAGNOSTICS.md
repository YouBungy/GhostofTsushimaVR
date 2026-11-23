# Cutscene, climb and sword-clash diagnostics

This is the discoverable entry point for the flat diagnostic work. Source is in
this checkout. Run sheets, compiled observers and captured evidence are local-only
under `build/`; ordinary Git searches may omit them. An uncommitted working-tree
file is not available in a separate GitHub clone. No publication is implied here.

## Source map

| File | Responsibility |
| --- | --- |
| `mod/src/scripted_observer.h` | Bounded event ring, scene candidate, pair membership, root/camera samples, F6/file marks, four-second before/after windows |
| `mod/src/gotvr.cpp` | Signature-checked native hook installation and event producers, guarded by `GOTVR_SCRIPTED_OBSERVER`; separate diagnostic profile |
| `tools/build.py` | `--scripted-observer` build; requires an explicit output folder |
| `tools/analyze_scripted_actions.py` | Window validation, action occurrences, outcome/participant correlation, camera-writer joins and optional shadow yaw calculations |
| `tools/analyze_scripted_actions_test.py` | Parser and evidence-attribution fixtures |
| `mod/src/presentation_policy.h` | Production presentation policy; **not** a cutscene detector |
| `docs/SOL_MORNING_HANDOFF_20261109.md` | Local historical morning plan; not required to build the observer |

Do not confuse scripted boss binds with the existing physical blade-contact
`clashNow` logic. Outcome code 6 (“Bound”) is still a hypothesis, not an accepted
detector and not a reason to inject attacks or relinquish controller ownership.

## Native heavy-thrust records

The flat observer also supports `debug_heavy_stab_capture=1`. This read-only
setting defaults off and exists only in the observer build. It writes a unique
`native-strikes-<process>-<time>.jsonl` in the observer profile. No diagnostic
hotkeys are needed. It captures native attack records, owned copies of their
definitions and tags, the composed hit message, target health before/after, and
the active hero actions at hit entry. File output runs on the worker; native
callbacks only copy into a bounded queue. Drops and ambiguous compositions are
reported explicitly. The five existing saved attack templates stay locked.

The required comparison is one landed plain heavy and two landed Stone Piercing
Strikes on a living enemy. A missed swing, a guard, or an animation played with
no enemy cannot establish the native damaging-thrust record. This protocol does
not authorize changing the player's settings or starting a game.

```text
python tools/analyze_native_strikes.py <native-strikes-file.jsonl>
```

The analyzer checks payload sizes and identity, health loss, composition, action
ownership and dropped events. It returns success only with a repeated thrust
payload distinguishable from a plain-heavy control. This means the capture is
complete for review; it does not prove native replay or headset acceptance.
`tools/native_strike_capture_test.cpp` exercises the actual recorder with private
memory fixtures, including nested calls, action stop during delivery and overflow.
`tools/analyze_native_strikes_test.py` tests evidence rejection. The gesture core
in `heavy_thrust.h` is separately tested but is not yet connected to gameplay:
delivery requires the captured native thrust record first.

## Build and offline review

From this checkout, with a local llvm-mingw toolchain:

```text
python tools/build.py --compiler <llvm-mingw-bin> --scripted-observer --output build/scripted-observer-review
python tools/analyze_scripted_actions_test.py
python tools/analyze_scripted_actions.py <observer-log> --timeline
python tools/analyze_scripted_actions.py <observer-log> --marks <marks.csv> --timeline
python tools/analyze_scripted_actions.py <observer-log> --validate-session --timeline
```

New recordings embed labels directly as `SCRIPT_LABEL` rows. `marks.csv` has
`mark,label` columns and can annotate historical logs; do not invent labels for
events nobody observed. Mark numbers refer to the observed session.
Building and running parser fixtures do not start the game or simulator.

The observer uses `<GAME_DIR>/GoTVR-scripted-observer/gotvr.ini` and logs in that
directory. It is intentionally separate from the player's regular profile:

```ini
[gotvr]
play_mode=flat
xr=0
scripted_observer=1
hotkeys=1
debug_hotkeys=0
guard_trace=0
guard_trace_dr=0
debug_guard_research=0
debug_guard_drop=0
research_fx_hooks=0
```

Installation/testing requires current owner authorization. Back up the installed
DLL, host, profile and logs first, with the game closed. For this flat observer
leave the regular host in place; it is not an XR trial. Never overwrite the
regular INI with the diagnostic profile. Restore the production DLL afterward.

## Existing local evidence

The latest pre-audit observer package is `build/sol-flat-camera-writer/`:

- `FLAT_RUN_SHEET.md`: complete native scene/control protocol.
- `manifest.txt`: supported game, observer DLL, profile and host hashes.
- `observer-gotvr.ini`: isolated profile template above.
- `xinput1_4.dll`: compiled historical observer, **not the current production DLL**.
- `legacy-replay.csv`: reanalysis of earlier smoke evidence.
- `camera-*.asm` / `gameplay-camera.asm`: local native camera research.

Earlier packages are `build/sol-flat-contact-result/`,
`build/sol-flat-pair-membership/`, `build/sol-flat-outcomes-store/` and
`build/sol-flat-scene-candidate/`. `build/sol-morning-status/STATUS.md` records the
other chat's complete progress and limitations. Use `rg --files --no-ignore build`
when explicitly searching this local evidence; do not publish its private logs.

The current independent review is recorded in
`build/audit-owner-regressions-20261109/AUDIT.md`. Review current source changes
as well as old binaries: the historical manifest does not identify a new rebuild.

## What an actual test must establish

First verify the fresh log's successful game-tick, action launch/stop, planner,
contact/outcome/target and SetLocalMatrix hooks. Check the scene and pair probe
verification messages. A missing hook is missing coverage, not a negative result.

Write a short UTF-8 label to `scripted-mark.txt` in the observer directory
**immediately after the event**; changing the file both labels and marks it.
Alternatively prepare the file before starting the game and press **F6** after
the event. A missing/blank label is rejected. Changes while a window is still
recording are rejected rather than merging unrelated events. Wait at least five
seconds after a mark, and allow four seconds of recording before the first mark.
Do not edit a prepared label during gameplay unless you intend to mark now.
**Do not use F8**: the earlier smoke test found that Cheeky consumes it.
Reject clipped, dropped, truncated or incomplete windows. The ring holds 32,768
events; each window logs its occupancy. This is additional headroom, not a promise
that arbitrary event bursts cannot overflow. Overflow/startup truncation fails
validation. No environment variable is required by the current observer: the
dedicated build and isolated profile above are the gates.

### Required recording sequence

Use `category:description repeat N` labels. Keep each eight-second window about
one event. Record **three separate repeats each** of `idle`, `walk`,
`plain_attack` (air swing), `climb`, `block` and `clash`. Example:
`climb:left ledge repeat 1`. Also record `hit_dealt:one normal damaging hit` and
`hit_received:one enemy damaging hit`. Do the controls before the target events
so failed probes are discovered early. These are recordings to perform during an
authorized game session, not events generated or inferred by the analyzer.

Run `--validate-session`. It exits with status 2 and lists missing evidence when
controls/repeats/labels are absent, a window is damaged, a clash lacks both
participants' action launches and plans plus attributed contact, or either hit
control lacks a matching health decrease for its victim. A health setter request
alone is insufficient: the observer records the stored health after the native
call as well as the requested value. An unrelated heal cannot pass the gate.
If a native path bypasses a hook, investigate that path; do not relabel a control
or weaken the gate to manufacture coverage.

Action launch/stop and planner rows now include non-Jin actors. The summary's
actor-events column and `--timeline` preserve ownership. Resolve the actual
opponent from contact participants, not from a nearby NPC's action or from a
reused pointer. Compare Jin's action occurrences across all climb repeats and
controls, then review the matched enemy/plan/contact sequence for clashes versus
ordinary blocks. Passing the recording gate does **not** assign hashes to climbing
or establish that outcome 6 means a sword bind.

| Question | Required positive observations and controls |
| --- | --- |
| Cutscene signal | Entry and exit of a visible in-engine cutscene; skippable and non-skippable where possible. Compare title/loading, pause/resume, dialogue, standoff, death/revive. A skippable registration pointer alone is insufficient. |
| Camera ownership | Same camera, preceding writer in the same native frame, parent, reset value, position and basis. Writer A38841 also occurred before ordinary gameplay; writer identity alone is not a cutscene tag. |
| Scripted sword bind | Repeated visible boss binds plus ordinary enemy blocks, hits and parries. Require attributed participants and action occurrence. Distinguish requested code, prior code, stored transition and return value. An unassigned code6 or air swing proves nothing about boss binds. |
| Climb facing | Same wall from left/right/head-on; entry, mantle, traverse, abort/drop. Include jump, grapple and balance controls. Validate native heading convention before applying a tween. |
| Movement | Draw and sheath at controlled input/terrain; the flat observer does not validate VR grip/input overrides. |

The planner builder has directly produced candidates 3, 4 and 7. Other setters
can follow different paths. A code6 occurrence during ordinary controls falsifies
using code6 alone; a visible bind without an attributed event leaves hook coverage
open. Action/result/actor pointers can be reused; correlate occurrence sequences,
frame and participant identity, not addresses alone.

## Acceptance boundary

### Dedicated activity test mode

The observer build also accepts `[gotvr] diagnostic_test=1` in its isolated flat
profile. `tools/activity-diagnostics.ini` is a template. This mode disables old
hotkeys, F6 and automatic marker-file polling, even if old hotkey flags are set.
With NumLock on and the game focused, press a key immediately after the event:

| Numpad | Label |
| --- | --- |
| 1 | Cutscene |
| 2 | Scripted sword clash |
| 3 | Bamboo strike |
| 4 | Haiku |
| 5 | Hot spring |
| 6 | Climbing |

No modifiers are required. Each mark records the four seconds before and after
the press. Allow four seconds after entering gameplay before the first mark and
five seconds between marks. A held key creates one mark; overlapping windows are
rejected. For long activities, capture entry, a representative active moment,
and exit as separate marks. These labels are owner observations, not automatic
detectors. The mode is supported by the observer build, not a production recorder.

Target behavior after activity detection is validated: bamboo strikes stay first
person with native animation owning the body and sword while controller buttons
still answer the sequence; hot springs stay first person; haiku retain free head
look toward the scenery. Controller prompts must use the active interaction
profile and the actual mapped action, not the headset brand. Do not enable body
takeover from a recording label or an unverified action ID. Compare with ordinary
gameplay, pause, dialogue and death, and verify entry AND exit ownership.

An older review of `scripted_observer.inc` and kinds 0–11 does not describe all
current producers: the source is now `scripted_observer.h`, kinds 0–17. Its
concerns about real positive controls remain valid. Parser fixtures cover labels,
missing controls, both combat participants, mismatched health events, large
windows and clipping. An earlier observer passed a flat smoke test. The
later contact and camera-writer additions compile and replay old logs, but need
their own positive native events. None of this establishes a working cutscene tag,
climb-facing behavior, or first-person scripted clash implementation. Production
still has no verified cutscene-tag producer. No automatic camera/body takeover or
light-attack injection should be added from these candidate signals alone.

For review, consult the VR Modding Playbook via `AGENTS.md`, the AFW guide for
camera/pose ownership, and the original native research cited by the run sheet.
Reference material is evidence to check, not permission to run the game.


## Recorded activity policy (November 10)

The production policy is `mod/src/scripted_activity.h`; integration lives in
`gotvr.cpp` and `vrinput.h`. The observer runs the detector in shadow mode:
flat recordings do not enable VR body, camera or input modifications.

Evidence: 19 owner-marked windows cover cutscene, haiku, bamboo and scripted boss
clash. Windows 14 and 15 contain dropped rows and are excluded from acceptance.
The complete windows include bamboo entry and exit. Overlapping capture requests
were rejected rather than relabeled as independent recordings. Pose `object` is
validity, not mode; mode is in `code`.

- The recorded scene registration at module RVA `0x34D9AD0` must equal a member
  of this hero's native activity array plus `0x930`. Set/clear and both membership
  lookup signatures are checked before reading the contract. This covers the
  captured registered scene, not proof of all unskippable cutscenes. Black bars
  never select this mode. Death/ordinary third person retain the normal HUD panel.
- Haiku entry `36acf4b00df4fafc` claims its exact member and occurrence key.
  Normal idle/turn actions inside the poem do not release it. Membership removal
  or replacement does. Bamboo uses `a79e8259d4035073` / `a0f3b03604654264` with
  the same lifetime policy. Numeric membership keys are occurrence identifiers,
  NOT hardcoded activity enums.
- Jin's `a9ab2a9dfdfa1978` owns the native clash body from launch through stop,
  including the lead-in before pairing and the recovery after pairing disappears.
  Facing additionally requires native membership and that actual opponent's
  `2102e0d22d5dca56`. Both recordings contain this pair.
  Neither contains a contact-result row proving outcome 6. Do not synthesize a
  light attack, parry or damage event from that unsupported hypothesis.

Native-body activities retain the animated arms, body and held sword. They bypass
VR pose modifiers and combat gestures, but keep the hidden head and tracked view.
Their camera uses the native head anchor rather than stale body-under, rigid-head
or locomotion-height corrections. Native cinematic yaw is isolated using the
established standoff camera basis, with exit compensation. Clash adds one fixed
shortest-path entry tween; it does not continually chase the headset or enemy.
Sword motion history is invalidated during native ownership to prevent an exit
pose jump being treated as a physical swing.

Activity input routes canonical buttons directly to gamepad prompts, preserving
native sequence logic. Held buttons, grips and triggers require release across
ownership changes. The native sequence remains authoritative. The rejected
controller legend has been removed, including during clashes. Replacement of
the actual bamboo sequence glyphs is still open; do not claim the legend or
its removal implements controller-correct sequence prompts. Simple controllers
lack the full button set and require additional bindings. Haiku head direction steers native selection with
the established camera-stick signs; the view remains independently head tracked.
Right-stick input overrides automatic selection steering.

Offline validation:

```text
python tools/build_combat_checks.py --compiler <llvm-mingw-bin> --deps deps
clang++ -std=c++17 -static tools/replay_scripted_activity.cpp -o replay.exe
python tools/replay_scripted_activity.py <local-observer-log> --runner replay.exe
```

Replay feeds actual complete records to the production C++ policy. It does not
invent launch events from activity labels or fill damaged capture windows. Gaps
between windows remain unobserved, even if native occurrence identity persists.
Fixtures also cover unrelated participants, action-address reuse, death, hero
replacement, invalid observations, input release and tween/gaze directions.

Headset acceptance still required: scene skip/exit/death, a full bamboo sequence
and retry, all haiku choices and exit, and boss bind entry/exit while gripping the
katana. Verify prompt readability, free head motion and absence of exit attacks.
The recordings do not establish hot-spring/climbing detectors or universal scene
coverage. Cutscene fade transitions remain a separate open item. AFW is parked.


## Animation-independent paired combat (November 11)

The owner identifies the recorded boss as probably Ryuzo, not confirmed. Do not
label these captures as multiple-boss validation.

An additional path no longer requires the recorded hashes. Entry requires one
native member that is a live hostile character, active actions on Jin and that
same opponent launched in the same native frame within 50 ms, and a Jin action
no older than 1500 ms. Scene and standoff ownership exclude entry. Hostility uses
the native attitude helper or actual-combat registry evidence, never proximity
or the hit-any override. This recognizes a shared paired-combat contract, which
may include synchronized hostile takedowns; it is not proof of a clash-only enum.

Once entered, the exact member/key owns the native animation even if the enemy
stops being hostile. After membership disappears, only the same live Jin action
occurrence can retain recovery. Stop, address reuse, death and owner replacement
release it. Scene entry clears retained pairing. The bounded action registry
records occurrence serials and evicts the oldest entry when full; eviction cannot
extend recovery. Known recorded hashes retain early entry before membership.

Unknown variants still require native pairing to appear. The recording has about
300 ms of lead-in before that point. No claim is made that every boss publishes
this contract or that unfamiliar lead-ins are already covered. A different boss
must establish that evidence. Do not replace this gap with guessed outcome IDs.

Observer event 18 (ActivityGate) records member, selected action, detected kind,
hostility proof, standoff exclusion, snapshot validity, member count and paired
ownership. It runs in flat shadow mode, allowing positives and plain block/attack
controls without enabling VR animation ownership. Existing captures lack this
hostility proof. Replay's explicit --fixture-partner option supplies synthetic
proof and replaces both known hashes; it tests policy independence only, not
another boss or live native classification. Normal replay never invents proof.

Offline checks cover 32 arbitrary animation pairs, missing/wrong partner,
ordinary unpaired attacks, mismatched launch frame/time, stale actions, scene and
standoff exclusion, changed membership, recovery, address reuse, death, actor
replacement and capacity eviction. Existing complete owner windows are replayed
unchanged, with dropped windows excluded. VR acceptance remains required.

## Assassination availability comparison

In the flat observer profile with `diagnostic_test=1` and NumLock enabled, press
**Numpad 7** when the game visibly offers assassination. Press **Ctrl+Numpad 7**
when it does not. These create distinct available/unavailable owner labels in
the existing four-seconds-before/four-seconds-after recordings. They do not
press attack or infer eligibility from enemy proximity. Wait five seconds
between marks. Compare the same enemy from eligible and ineligible positions,
plus an ordinary combat enemy as a negative control. Keep the game focused.
Held keys, focus changes and Ctrl+Alt legacy chords do not create new marks.

These labels record the owner's observation; they are not an automatic
assassination detector. Correlate the native action and actor state with the
actual prompt before using a field to gate Y.
