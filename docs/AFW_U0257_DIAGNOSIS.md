# AFW 0.22.59 / host 0.18.4 headset run (2026-10-29 08:08 video): what went wrong, in order

Written 2026-10-29 by the second Claude thread from: the owner's Virtual Desktop capture (158 s, 1920x1080 30 fps, one eye),
`GoTVR\gotvr.log` (0.22.59 built 09:48 - the code is NOT on GitHub; main is still at 0.22.56 d5563bf), `GoTVR\host.log`
(host 0.18.4), `GoTVR\gotvr.ini`, and for comparison the 0.18.26 alternate-eye log in `GoTVRMod\receipts`. Tags: `[LOG]`,
`[VIDEO]`, `[CODE]` (0.22.56 source - 0.22.59's AFW changes are not visible to me), `[INFERENCE]`.

Owner: "the FOV feels weird, weird ghosting and black outlines and edges, super choppy, the brightness kept flickering,
Jin's body jittered all over the place".

## 0. Four findings, ranked by how much of the picture they explain

| # | Finding | Explains | Evidence |
|---|---|---|---|
| 1 | **The headset is at 90 Hz and the game renders 55 eye images/s.** Each eye gets a native image at ~27 Hz; 35 of every 90 display frames carry no new image at all | choppy, Jin's body jitter, "FOV feels weird" (the two eyes are 18 ms apart in time), part of the flicker | host.log L29 `display refresh rates offered: 90.0 Hz (now 90.0 Hz)`; `AFW/10s: new native images 542 / 10 s` (= 54/s) against `host 90 fps of 91`; `SYNC/s: simulated ticks=54-57`; `AFWPACE/s: 46-52 started at once, 3-15 waited` = the game is the slow side `[LOG]` |
| 2 | **The game's TAA / DLSS history is RESET on every AFW tick** (`AA/s: game TAA resets = 54-57` = every render; in the 0.18.26 alternate-eye log it is 0 in every second of play) | pixelation / shimmer, brightness flicker (DLSS re-accumulating from one jittered sample each frame), jagged edges, more wobble | gotvr.log `AA/s: game TAA resets=57 | upscaler pass runs=57`; `TAA/s: ... history restored=0 saved=57 | resets=57`; `camera cuts=0` (so the engine did not raise it at CamT - something sets it later in the tick) `[LOG]` |
| 3 | **The hole fill: black where no covered texel is within 48 texels, smeared hand colour where only the NEAR side is within 48, dark lines along finger edges where a 1-texel crack resolves to the FAR side** | black outlines and edges, ghost-like smears beside the hands and the hilt | `[VIDEO]` consecutive frames at t = 3 s: 3 of 4 frames (the warped ones) show a 60-80 px band of stretched orange / dark streaks on the left of the right hand, stair-stepped finger edges with dark lines; the 4th (native) is clean. `[CODE xrafw.h L83-95]` the resolve: `R = prm.w` (48, 0.18.3), `farther()` picks the far side, `if (f == 0u) return po(black, 0)` |
| 4 | History preset 9 (same-frame's) is active under AFW: its bank saves a full-res copy every tick and restores nothing | cost, no benefit | `SYNC/s: history preset 9 PER-EYE CULLING + PER-EYE TAA HISTORY + VELOCITY`, `TAA/s: restored=0 saved=57` `[LOG]` |

Nothing in the log says the warp itself is slow (GPU 0.17-0.23 ms per build, 898 builds / 10 s, "not built" 0,
"same eye twice in a row" 0-5 / 10 s) - the pacing machinery works. The game is just not producing frames at the
display rate, and what it produces has no temporal history.

## 1. Finding 1 - 55 renders/s against a 90 Hz display

- The owner says VD was set to 72 Hz with SSW off. The runtime nevertheless reported `display refresh rates offered: 90.0 Hz
  (now 90.0 Hz)` and the host ran 900 frames per 10.0 s all run - VDXR was at 90 whatever the app showed (VD applies the
  rate at stream start / per-game profile; check the in-headset performance overlay next run). Either way the point is
  the same: the game is far below the display rate - 55 renders/s misses 17 frames a second even at 72. At 72 Hz the same game did 117
  unpaced renders/s in u0255 and 90-100 in u0256 `[LOG BUGLOG 0.22.56]`. Today: 55 at 90 Hz.
- 55/s is far below both earlier figures, so something besides the refresh rate got slower, or the GPU is now contended
  (VD encoding at 90 fps + the host at 90 fps + the game at BELOW NORMAL GPU priority: `game GPU scheduling priority:
  BELOW NORMAL (the headset streamer and GoTVRHost go first)` `[LOG]`). The log cannot say which: `PERF/5s` reports
  "game thread busy 0.00 ms per pair over 0 pairs" because the pair cap is off under AFW, and no GPU time is logged for
  the game's frame.
- **Check (no build):** the VD overlay's real refresh rate next run; nothing else to change on the VD side.
- **Build:** log game-thread ms per TICK and GPU ms per tick in AFW (the PERF line is pair-based and dark under
  `afw_pace`); then A/B with `fog_per_eye=0`, `history_mode=7` for AFW (finding 4), `vr_aa=taa`, to see what the 18 ms
  per tick is made of. Until the game makes the display rate, AFW cannot look right: every missed frame is a frame
  where both eyes are the runtime's reprojection of an old pair.

## 2. Finding 2 - a TAA/DLSS reset every tick

- `AA+0x1D40E` (the engine's "reset TAA" byte, read by AA_Resolve) is set on every AFW render; `hRes` counts it as
  `resets` and throws the per-eye bank away (`hist.ok = false`), so `restored = 0`. The Streamline / DLSS pass reads the
  camera cut `+0x7D8` as "reset history" `[CODE gotvr.cpp L10058-10063]`. Result: DLSS (vr_aa=DLSS, quality) runs with
  no history every frame = the raw jittered sample, shimmering, aliasing, exposure/brightness pumping between frames.
- Not from the preset (preset 9 has `global = 0`), not from `history_reset` (absent from the INI, default 0), not an
  engine cut at Cam_TemporalUpdate (`camera cuts=0`). So it is set **between CamT and the TAA / upscaler**, every tick,
  only in AFW. Candidates, in order:
  1. new 0.22.57-0.22.59 AFW code that forces a cut on the eye change (an `onModeSwitch`-style `g_flatCut`, or a cut
     when `eye != last eye`) - grep the 0.22.59 diff for `0x7D8`, `0x7DC`, `g_flatCut`, `histReset`;
  2. the per-eye camera chain (`dlss_eye_chain 1`, `taa_eye_chain 1`): `occ::chainRestore` is skipped on a cut and
     `BANK/s` shows the **right eye's bank never stores** ("right: age 0/0/0/0, own 0 ... stores 0 / 0 / 0") while the
     left stores every tick - the eye bookkeeping (`g_camEye` / `g_pairPhase`) may be stuck at 0 under 0.22.59's
     pacing, so every tick is "the left eye" to the banks and the engine sees the camera jump 6.4 cm each frame;
  3. the engine's own projection-change check: the asymmetric fov alternates L/R every tick - but it did in 0.18.26's
     alternate-eye too, with resets = 0, so this is least likely.
- Test: AFW with `afw_pace=0` (the 0.22.54 behaviour) - if `AA/s resets` drops to 0, it is 0.22.56+ code; then
  `dlss_eye_chain=0`/`taa_eye_chain=0`. A data breakpoint on `AA+0x1D40E` during one AFW tick names the writer in one run.
- Note `DLSSEYE/s: evaluates left 27 / right 27 ... the eyes alternate: 0` during play (good: two DLSS features), but at
  the end of the log (menu) it is `left 57 / right 0` - fine there.

## 3. Finding 3 - the hole fill (the black / smeared outlines)

From `xrafw.h`'s resolve (0.18.3) `[CODE L83-95]` and the video `[VIDEO]`:
- A hand at 0.4 m against ground at 2-3 m needs ~165 output px of disocclusion (f_px x IPD x (1/0.4 - 1/2.5)) = ~110
  render texels. The row search is capped at **48**. Beside the hand it finds the hand side first and the far side never:
  `farther(l, 0) = l` = the hand -> hand colour stretched across the hole (the orange streaks). Where neither side is
  within 48: **black** (`po(float3(0,0,0), 0)`).
- `ownIter` (this eye's own last image) should fill these, but B is 2 ticks old (36 ms at 55 Hz) and the hand moved, so
  `own()`'s depth agreement fails and it falls through to the stretch.
- Along finger edges the 1 x 1 splat leaves 1-texel cracks; the crack test needs BOTH horizontal (or both vertical)
  neighbours covered, which fails at a silhouette, so the texel goes to the row search, which picks the **farther**
  side = the background -> a dark line inside the finger.
- Fixes, cheapest first:
  1. **Never black.** Last resort = this eye's last image unwarped (0.17's fill) or the far side however far; black is
     the worst outcome of all of them.
  2. **Crack vs hole by width:** a gap of <= 2 texels takes the **nearer** neighbour (it is a splat crack inside a
     surface), wider takes the farther (a disocclusion). Or bring back the 2 x 2 footprint / a 3 x 3 nearest-depth
     dilation (MobFGSR) - the 0.18.1 cost problem was the second splat, not the footprint.
  3. **Search range from disparity, not a constant:** R = f_px x IPD / z_near_of_the_row (or just 128 with an early-out
     when both sides are found); or search a 1/4-res covered-map mip first and refine.
  4. For a hole whose far side is found, fill with the far side's colour reprojected **at the far depth** (it already
     does) but from B when B agrees at that far depth - the 4 x tolerance path - which gives the real background.

## 4. Finding 4 - preset 9 under AFW
`presetForMode` picks the same-frame preset (9) although AFW is alternate-eye; its TAA bank saves a 2560 x 2560 copy
every tick and never restores (finding 2 kills it anyway). Use preset 7 for AFW (the alternate-eye `history_mode`),
or a dedicated AFW preset: per-eye culling, engine TAA / per-eye DLSS, no bank.

## 5. What is NOT the cause
- The warp's cost or pacing machinery (0.2 ms, 898 builds / 10 s, 0 "not built", 0 timed-out waits) `[LOG]`.
- The pose lead (adapts to 22-31 ms, lag ~0) `[LOG]`.
- The depth layer (`depth to the runtime 1802 / 10 s` = both eyes every frame) `[LOG]`.
- `FINGERS/s ... time step 430-448` resets per second look alarming but the 0.18.26 log has the same (252/s): the hand
  stabiliser is stepped several times per tick with dt < 0.5 ms; pre-existing, not AFW.

## 6. Order of work
1. Why 55 renders/s: log per-tick game-thread ms and GPU ms under AFW, A/B fog_per_eye / history_mode 7 / vr_aa; confirm
   the real refresh rate in the VD overlay. If the game makes the display rate the choppiness and most of the body jitter
   go; what remains is findings 2 and 3.
2. Find and remove the per-tick TAA/DLSS reset (§2) - until then DLSS cannot accumulate and every frame shimmers.
3. Hole fill: never black, crack-vs-hole by width, range from disparity (§3).
4. Preset 7 (or an AFW preset) for AFW (§4); log per-tick game-thread / GPU ms under AFW (§1).
5. Then 90 Hz again, only if the game makes 90 renders/s at 72 first.

## 7. For the owner: handing this over
> Read `docs/AFW_U0257_DIAGNOSIS.md`. Four findings: the game makes only 55 renders/s (the runtime reported 90 Hz, the
> owner had set 72 - verify, but 55 misses either way: log per-tick ms under AFW); the TAA/DLSS history is reset on every AFW tick (`AA/s resets` = ticks; 0.18.26 AER had 0) - find
> the writer of AA+0x1D40E / the +0x7D8 cut; the hole fill goes black beyond 48 texels and smears the near side (§3 has
> the fixes); preset 9 is active under AFW. Do §6 in order. Also push 0.22.57-0.22.59 - main on GitHub is still 0.22.56.
