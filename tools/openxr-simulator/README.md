# Testing GoTVR without a headset: the OpenXR Simulator

[elliotttate/OpenXR-Simulator](https://github.com/elliotttate/OpenXR-Simulator) (MIT) is an OpenXR runtime that
shows both eyes in a desktop window. GoTVRHost 0.16.5 can use it **for the host process only**, so Virtual
Desktop stays the system runtime for everything else.

## Use

1. Put the simulator in the game's `GoTVR\simulator\` folder:
   - `openxr_simulator.dll`
   - `openxr_simulator.json`:
     ```json
     { "file_format_version": "1.0.0",
       "runtime": { "name": "OpenXR Simulator", "library_path": "./openxr_simulator.dll" } }
     ```
     The `./` matters. A bare `openxr_simulator.dll` is searched on the system path, not next to the
     manifest, and the loader fails with "File not found" (found under Wine, 0.16.5).
2. In `GoTVR\gotvr.ini`, inside `[gotvr]`, set `vr_runtime=custom` and
   `xr_runtime_json=simulator\openxr_simulator.json`. Back up their prior values
   and restore them after testing. Do not append these under `[controls]`.
3. Start the game normally. `host.log` shows `runtime: OpenXR Simulator Runtime 1.6.0`.

The host sets `SIMXR_DATA_DIR` to `GoTVR\simulator\data`, but do not assume the installed
runtime honors it. The installed 1.6.0 runtime has also been observed using
`%LOCALAPPDATA%/OpenXR-Simulator`. Verify the active directory through command consumption
and fresh output timestamps. The simulator's command files include:
- `screenshot_request.json` with `{"eye": "both", "capture_id": "a1"}` gives `screenshot.a1.bmp`.
- `head_pose_command.json` and `controller_pose_command.json` set the pose (see the simulator's MCP
  README).

Controller command fields are numeric: `hand` is 0/1 and `buttonA` is 0/1,
not a hand name or JSON boolean. The local patch also accepts `buttonB` and
`stickClick` (0 released, 1 pressed, omitted leaves unchanged). `grip` is an
analog squeeze from 0 to 1, with 0.5 as the click threshold. An omitted grip
leaves its state alone. Send `grip: 0` explicitly in cleanup. This input reaches
the normal OpenXR action and the matched tracking packet. Always release
test buttons in cleanup. Include the intended position/yaw/pitch in each command:
omitting pose fields restores the upstream defaults. Controller positions are
`posX`, `posY`, and `posZ`, not `x`, `y`, and `z`. For example, a stationary right
controller command is `{"hand":1,"posX":0.2,"posY":-0.3,"posZ":-0.4,"yaw":0,"pitch":0,"grip":0}`.
Unknown position keys silently leave the upstream defaults in use; a consumed
command alone cannot validate a requested hand position. A command acknowledgement
confirms consumption, not that the game performed the requested action.
For menu confirmation use the right controller's `buttonA` press and release.
The isolated `near.txt` command `pad MASK MS` uses the timed **combat** input lane;
`vrin::padImpl` deliberately clears that lane in flat/menu contexts. Its log can
therefore confirm a requested press without the menu receiving it. Do not remove
that safety gate or infer broken controller bindings from this diagnostic.
The `pad` parser also masks its argument to 16 bits. It cannot send the synthetic
stick bits used by `requestChord`: `pad 200008 250` sends only D-pad right, not
the draw/sheath gesture. Do not count that request as a native sheathe trial.
In particular, the runtime can consume a complete short press while the game's
thread is stalled. A double-tap test needs evidence that the game saw both edges
and entered the intended action; prompt file consumption alone is insufficient.
Write commands to a temporary file in the active data directory and atomically
rename them into place. Record the time each edge was consumed: a delayed release
or second press invalidates a double-tap test even when every command eventually
succeeds. Cleanup must supersede an unconsumed press with a release.

Direct head/controller `yaw` and `pitch` values are **radians**, and positions
are metres. The continuous `pose_sweep_command.json` instead names its angle
fields `yaw_amp_deg`, `pitch_amp_deg`, and `roll_amp_deg` in **degrees**, with
`freq_hz` and a Boolean `enabled`. Prefer that timestamp-evaluated sweep for
smooth rotation tests; repeatedly writing direct poses creates discrete steps
and cannot establish smooth tracking. Disable the sweep explicitly in cleanup.
Verify command units against the installed runtime before interpreting large
body/camera deltas as a mod regression.

The Khronos loader ignores `XR_RUNTIME_JSON` in an elevated process (game run as administrator). The
host logs a warning when that happens.

### Startup checks

A direct game launch can hand off to Steam and exit successfully while Steam
waits at a custom-arguments confirmation. Check Steam's pending window and
launch log before retrying or treating the short-lived process as a game crash.
The executable contains `-nolauncher`, but that alone does not validate the route:
one local attempt crashed during swapchain initialization, while the same test
pair subsequently reached gameplay through the game's normal Play button.
Retain the crash as an unresolved startup observation; use the demonstrated
normal route for the next gameplay test.

The native launcher's Play button destroys that launcher window. A failed refresh
of its old window handle can therefore follow a successful click. Enumerate fresh
game windows and inspect current logs before retrying Play or launching again.

## Build (MinGW, same toolchain as the mod)

```sh
git clone https://github.com/elliotttate/OpenXR-Simulator
(cd OpenXR-Simulator && git checkout 1f5fd6f)   # v1.6.0, the commit runtime.cpp.patch is made against
git clone -b v1.4.360 --depth 1 https://github.com/KhronosGroup/Vulkan-Headers vulkan-headers
cd OpenXR-Simulator && cp ../tstat.h src/ && git apply ../runtime.cpp.patch
F="-O2 -std=c++20 -DWIN32_LEAN_AND_MEAN -DNOMINMAX -D_CRT_SECURE_NO_WARNINGS -DUNICODE -D_UNICODE -Iinclude -I../vulkan-headers/include"
x86_64-w64-mingw32-g++ $F -c src/runtime.cpp -o runtime.o
x86_64-w64-mingw32-g++ $F -c src/flicker_detector.cpp -o flicker.o
x86_64-w64-mingw32-g++ -shared -static -static-libgcc -static-libstdc++ -o openxr_simulator.dll runtime.o flicker.o \
  -lopengl32 -ld3d11 -ld3d12 -ldxgi -ld3dcompiler -ldwmapi -lmsimg32 -luxtheme -lgdi32 -luser32 -lole32 \
  -lshell32 -lcomdlg32 -lcomctl32 -ladvapi32 -lwinmm -ldxguid -luuid
```

## GoTVR addition: temporal-stability capture (`tstat.h`)

### Explicit API-layer creation repair

Apply `explicit-layer-create.patch` after the existing runtime patch when testing
explicit layers such as OFXR. The simulator previously returned
`XR_ERROR_API_LAYER_NOT_PRESENT` whenever the instance creation request contained
layer names, even though the loader had already loaded those layers. The repair
removes that runtime-side blanket rejection; loader validation remains intact.
A loader-only instance-create/destroy test failed with OFXR on the original
runtime and passed on the repaired runtime. The no-explicit-layer control passed
on both. This establishes instance creation, not graphics/session compatibility
or frame-generation quality. Use the isolated test profile, not a system runtime
replacement, and preserve the original simulator binary.

Write `tstat_command.json` with `{"id": "a1", "frames": 180}` into the data folder. Over the next N fresh
composed frames it records the following:
- `tstat_a1.json`: each eye's mean |luma change| between consecutive frames, each eye's mean per-pixel
  standard deviation, each frame's mean luma per eye, and the frames the mirror skipped.
- `tstat_a1_diff.bmp`: the mean change per pixel (×8). It shows shimmer, crawling shadows and flicker.
- `tstat_a1_max.bmp`: the largest single-frame change (×2), which shows one-frame flashes.
- `tstat_a1_mean.bmp`: the converged image, which shows ghosting and doubled objects.

With the head held perfectly still by the simulator, any change between frames is the renderer's own
(foliage wind and rain aside). This makes A/B tests of TAA and DLSS settings objective. The left half of
the window is the left eye.

The capture reads the D3D12 preview readback, which is at window size (`window_width` / `window_height`
in `data\settings.json`, written while the game is closed).

## GoTVR addition: the preview honours the declared field of view (2026-11-05)

Upstream's preview blits each projection view's whole `imageRect` into its half of the window and ignores the view's declared `fov`.
A headset compositor maps the image through that fov. In GoTVR's AFW mode the two kinds of eye image are declared differently:
- the native image over the union of both eyes' frustums plus `fov_margin_deg` (`afw_render_union`);
- the warped image over the runtime's own per-eye frustum.

Upstream's preview therefore drew every other frame of an eye zoomed by 1.39 x 1.11. The tstat / screenshot / burst numbers of alternating
AFW measured that switch, not the warp. `CropToViewFov` (runtime.cpp) blits only the part of the rect inside the eye's view frustum, so the
preview matches a headset for any image declared over a wider frustum. A frustum declared narrower than the view is left as before.

The projection log (`projection_log_dump_request` -> `projection_log.json`, the last 64 frames) also records view 1's pose (`pose1`) and
whether each view carries a depth layer (`depth`).

## Limits on simulator evidence

### Independent command notifications

The local patch gives input, preview capture, and UI pointer readers separate
cursors into a command-notification generation. Previously, `xrSyncActions`
could notice a new controller command and `xrEndFrame` could clear the shared
pending flag before `xrWaitFrame` read it. The regression check exercises both
consumer orders; neither consumer may acknowledge work on behalf of the other.
This repairs the test runtime, not the game's controller handling.

### Timestamped sweep patch

The local runtime patch now stores the sweep start in integer QPC nanoseconds,
subtracts before converting to seconds, and evaluates the head sweep at the
timestamp supplied to `xrLocateViews` or `xrLocateSpace`. A scoped timestamp
keeps the requested VIEW base and both eyes coherent without changing the
preview's current-time sampling. `pose_time_test.cpp` includes the patched
runtime translation unit and tests the actual locate entry points without
starting a session or game. Compile it with the runtime's source/include paths,
Vulkan include path, `flicker_detector.cpp`, flags and libraries listed above.

Controller commands can additionally specify `velocityX`, `velocityY`, `velocityZ`
(metres/second in the controller-offset axes) and `durationSeconds`. The runtime
evaluates this bounded linear sweep at the requested locate time, including its
velocity, and holds its endpoint. Duration is limited to ten seconds and velocity
to one metre/second per axis. A normal pose command cancels the sweep. Use this
instead of repeatedly sending pose files for a smooth-motion jitter gate; the
offline test checks constant deltas, repeated timestamps and both endpoints.

The upstream head sweep does not rotate the
controller offsets with its effective head angles. Fixed controllers during a
head sweep therefore represent world-stationary controllers, not hands attached
to the swept head. Do not interpret that deliberate test motion as tracking lag.

The pinned upstream source has limitations relevant to AFW and tracking tests.
Verify the installed binary and local patches before assuming identical behavior:

- `xrWaitFrame` uses a fixed 90 Hz period. An INI display-rate request does not prove
  the simulator changed rate. Record actual runtime cadence alongside game ticks.
- The unpatched built-in sweep converts absolute `GetTickCount64()` uptime to float before
  subtracting its start time. Long uptime quantizes the trajectory. `xrLocateViews`
  and `xrLocateSpace` use current state rather than evaluating that trajectory at
  the requested timestamp. This sweep cannot prove smooth interpolation or prediction.
- Application-only keyboard polling checks the host process, not the game process.
  Use acknowledged commands or bounded mod test controls and verify actual movement.
- Keep the game foreground during movement and button trials. Activating the simulator
  preview can pause the game and stop its input polling even while commands are
  acknowledged. Inspect captured files without focusing the preview; do not classify
  that focus-loss pause as an input-gesture regression.
- Fixed head/controller poses isolate animation/body movement from tracking movement;
  they cannot validate moving-controller latency.
- A consumed stick command is not proof of locomotion. Verify native speed and root
  displacement; dead zones and game context can leave Jin stationary. Keep such a
  run as a stationary control, not a successful movement-jitter test.
  The game's `near.txt` stick diagnostic also suppresses an identical repeated
  five-value command, even after its duration has expired. Send an explicit zero
  reset between runs or vary the bounded duration, and verify the new stick log.
- Separate GPU-fence stalls from tracking noise. A long native tick can advance the
  camera filter while the drawn hands still use the preceding anchor. Record the
  actual tick intervals and per-axis body deltas; aggregate maxima conceal this.
- Preview and temporal statistics use resized desktop composites, not headset output.
  They do not reproduce headset distortion or compositor timewarp. The FOV patch
  handles a wider submitted frustum; a narrower one remains a limitation.
- The title's “waiting for stereo projection” describes the projection FPS counter,
  not whether the runtime is presenting. Quad-only theatre menus can already be
  visible with that title. Verify the actual composite and submitted layer types.
- Rain, foliage and animation affect temporal statistics with fixed tracking. Compare
  matching scenes and hand regions. Exclude GPU stress tests from performance runs.
- Coherent AFW captures may contain native eyes from different game ticks. Matching
  pair labels do not make these eyes simultaneous ground truth.

Record binary hashes, active data directory, actual rate, test inputs and capture
completeness for each A/B. Simulator acceptance is separate from headset acceptance.
