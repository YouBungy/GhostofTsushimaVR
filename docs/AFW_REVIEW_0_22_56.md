# Review: AFW in 0.22.56 / host 0.18.3 (commits 50c13b4, d5563bf on main)

Reviewed 2026-10-28 by the second Claude thread from the pushed code: `mod/src/gotvr.cpp` (afwPace, L2315-2322, call at
L2355), `mod/src/host.cpp` (AFW pick, leadNote, depth layer, AFW/10s), `mod/src/xrafw.h` (per-pixel warp, 270 lines),
`mod/src/afwmath.h`, the BUGLOG entries for 0.22.55 / 0.22.56. Graded against `AFW_PERF_AND_WOBBLE_HANDOFF.md` §3.
Tags: `[CODE]` read, `[LOG]` from the BUGLOG / simulator run, `[OPEN]` needs the headset log.

## Verdict

**Good. The three structural fixes are in and done the right way; the warp is now the cheap part (0.17 ms).** What
remains is small: one gating bug that can silently drop the depth layer, two pacing refinements, and the headset numbers
that confirm the gain. Nothing here needs a redesign.

| Handoff item | Status | Evidence |
|---|---|---|
| 3.1 one render per display frame | **Done** | `afwPace()`: an AFW tick waits (<= 20 ms) for a new, complete pose packet (`poseSeq` even and moved) - the host writes one per `xrWaitFrame`, so the packet IS the frame ticket `[CODE L2315-2322]`. Simulator: 66-83 renders/s against 90 Hz, waits 1-8/s, never the limit `[LOG]` |
| 3.1 strict eye alternation, no newest-fence pick | **Mostly** | `g_pairPhase ^= 1` still decides the eye and the host still picks the newer fence, but with one render per frame that is one new image per host frame, so the pick is forced. Repeats are now counted (`afw::nRepeat`, "the same eye twice in a row") `[CODE host L543]` - watch it (§2.2) |
| 3.1 `leadNote` in AFW | **Done** | called in the AFW branch for the newest left image `[CODE host L541]`; headset u0256: adapted to 26 ms `[LOG]` |
| 3.2 depth layer in AFW | **Done, with a gating bug** | warped eye: the resolve writes its depth to a second RT (`outD[e]`) and `depthOut()` copies it; native eye: `nativeDepth()` scales the render-size depth up (`dup` PS) `[CODE xrafw.h L81, L256-270]`. **But** `depthUse` requires `xr_depth_layer=1` in the INI (`S->depthLayer`, host L208) - with the README default 0, AFW sends no depth at all and the runtime's timewarp stays rotation-only (W1 comes back). See §2.1 |
| 3.3 per-pixel splat | **Done** | `splat` CS: 1 x 1 footprint, `InterlockedMax` on `asuint(depth)` (reversed-Z nearest wins, 1 = covered at infinity), map at render size; resolve closes one-texel cracks from neighbours `[CODE L45-52, L83-87]`. PureDark's shape |
| 3.3 own-eye history for static pixels | **Deliberately inverted, and correctly so** | 0.18.0 used the own image on 95 % of the screen and the owner saw wobble: anything animating showed at the eye's half rate (t, t, t+2) beside the other eye's t+1 `[LOG 0.22.56]`. 0.18.1 makes A (the other eye's newest) the picture and uses B (own last image) only for holes, checked against B's own depth (`own()`), found by Bowles-style fixed-point iteration (`ownIter`, 4 steps, 0.75 px) `[CODE L59-80]`. `afw_debug` bit 1 keeps the old choice for A/B. This matches PureDark's default too (AlternateEyeWarping as the picture, previous-frame for the rest) and it was the correct call for a game whose world animates every tick |
| 3.3 parallax-in-pixels edge test | **Moot** | no cells, no ratio test any more |
| 3.3 depth jitter term (W4) | **Not done** | acknowledged in the BUGLOG. Expected effect: ~0.5-0.75 output px silhouette crawl on warped frames. Low priority now; §2.4 |
| 3.4 warp cost | **Done** | timestamps around the warp, logged per 10 s: **0.17 ms** after the fixed-point fill replaced the 128-texel row search `[LOG]`; result kept per eye and only re-copied while sources and pose are unchanged (`lastKey`) `[CODE L204-205]` |
| 3.5 acceptance numbers | **OPEN - need the headset log** | §3 |

The constants-overlap bug (0.18.2's black warped eye: the native-depth pass wrote its 288 bytes at +256 over the warp's
`sz2`/`prm`) is fixed properly - its own 512-byte block plus a `static_assert` on the size `[CODE L207, L259]`. Good catch,
good fix.

## 2. What to change (small)

### 2.1 Make AFW imply the depth layer (the one real bug)
`host.cpp` L208: `bool lay = dk && S->depthLayer && xin::extOn(...)`. Change to `dk && (S->depthLayer || S->afwOn) && ...`
(or have the game DLL set `S->depthLayer = 1` whenever `vr_afw=1`), and log it. Otherwise a user with the default INI gets
AFW with rotation-only timewarp and reports the W1 wobble again. Check the owner's INI has `xr_depth_layer=1` today.

### 2.2 Tie the eye to the ticket, and stop double pacing
- `eye = ticket & 1` instead of `g_pairPhase ^= 1`, and carry the ticket in the `GvSlot` (one u32; shared block v27).
  Today a 20 ms timeout renders a duplicate pose with the *other* eye, and a late GPU frame makes the host repeat an eye;
  both are harmless but the ticket makes "same eye twice" structurally zero and lets the host pick by ticket when it
  matters (a late frame: warp both eyes from the last complete image instead of showing a stale one).
- `capPace(g_pairCap)` still runs on pair-phase 0 in AFW `[CODE hGameTick]`. At 72 Hz the pacer needs 36 pairs/s and
  `g_pairCapMin` is 36, so `paceAdapt` can lower the cap *onto* the pacer and the two waits stack (a missed frame every
  few seconds). With `afw_pace=1`, skip `capPace` and `paceAdapt` entirely - one pacer.
- `afwPace` spins on `Sleep(1)` (1-2 ms granularity): the render starts up to ~1.5 ms after the ticket on average. Fine
  for now; if the AFWPACE average wait ever matters, have the host `SetEvent` a named event after the pose write and
  `WaitForSingleObject` it (the host already owns `g_presEv` for the paired path).
- If `S->poseValid == 0` (tracking lost) the host publishes no ticket and every tick stalls 20 ms -> 50 fps. Skip the wait
  when `poseValid` is 0.

### 2.3 Log lines that decide whether the gain is real (read these from the next headset run)
- `AFWPACE/s`: `waited` should be most renders with an average wait of a few ms, `started at once` the rest, `gave up` ~0.
  If `started at once` dominates, the game is slower than the headset and the gain is bounded by the game thread
  (u0256 showed 22 ms per pair = 11 ms per tick; that is under 13.9 ms, so it should wait).
- `AFW/10s`: "the other eye built N" ~ host frames; "same eye twice in a row" ~ 0; GPU ms ~0.2; "not built" ~ 0; pixel
  shares: other eye ~97 %+, own ~1-3 % (holes beside the hands and the screen edge), fill < 1 %.
- `SYNC/s`: lead adapting (~25-35 ms), not 0 or 4.
- Host fps 72 of 72 with the game at ~72 ticks/s. Compare the GPU % (Task Manager / Afterburner) with same-frame at the
  same spot - the handoff predicted ~35-40 % less; nothing in the log measures it yet.

### 2.4 Later
- W4: sample A's depth with that frame's DLSS jitter removed (the mod knows the pair's jitter, `dlss::jit`).
- Virtual Desktop SSW must be Off (AFW_VIRTUAL_DESKTOP_SETTINGS.md) - with "Auto" the whole pacing is defeated on dips.

## 3. Headset test (5 min)
1. Same-frame, campfire + a building 10-20 m away, walk toward it 20 s; note GPU %, host fps, feel.
2. Ctrl+Alt+F12 to alternate-eye, Ctrl+Alt+W for AFW, same walk. Read the §2.3 lines. Expected: building steady (W1/W2
   gone), no half-rate cloth/leaves (0.18.1's choice), fog not popping (fog per eye in AFW), thin hole fills beside the
   hands only in Ctrl+Alt+D tint view (green only at silhouettes, red everywhere else, blue almost none).
3. Ctrl+Alt+D once (tint) for 10 s to confirm the pixel shares by eye; back to 0.

## 4. For the owner: handing this over
> Read `docs/AFW_REVIEW_0_22_56.md`. Verdict: good - 3.1/3.2/3.3 of the handoff are in. Fix §2.1 (AFW must imply the
> depth layer, else rotation-only timewarp returns), then §2.2 (eye = ticket & 1, skip capPace/paceAdapt under afw_pace,
> no wait when poseValid is 0). Then run §3 and paste the §2.3 log lines.
