# DLSS in GoTVR's three stereo modes: what is wrong, what the references do, what to change

Written 2026-10-30 by the second Claude thread. Sources: a code audit of `dlss::` / `taa::` / `mvfix.h` / `jit::` on main `33cd62f`
(`docs/research/afw-refs/gotvr_dlss_audit.md`); NVIDIA's DLSS Programming Guide 310.5 and Streamline docs (`nvidia_dlss_rules.md`); the
code of PureDark's REFramework upscaler (RE4R/RE9 AFW, two instances), UEVR's Ghosting Fix and "decrement frame count", RE9's duplicate-NGX-feature
"wobbling fix", Unity HDRP's per-view DLSS, Unity PPSv2 stereo TAA, the Flat2VR AFR motion-vector gist, Luke Ross AER notes (`dlss_vr_mods.md`).
Tags: `[CODE]` read in GoTVR, `[NV]` NVIDIA's text, `[REF]` another mod's code or notes, `[LOG]` the owner's runs as recorded in the BUGLOG, `[INF]` inference.

## 0. Bottom line

GoTVR already does the two things every working stereo DLSS integration does - **one NGX feature per eye** and **this eye's own previous camera for
the motion vectors** `[CODE dlss::ngxH1, taa::sameEyeRun]` - but the second one is **off by default** (`dlss_eye_chain 0`), and even when on it only
reaches the mod's private velocity pass, not the G-buffer velocity of skinned and moving objects. So in every mode, the pixels of Jin's hands, the
katana, enemies and horses tell DLSS "I moved by the eye offset" while that eye's history is one pair / two ticks old: the trailing copy of the hands
the owner reports in every headset run. Second: with `dlss_jitter_pairs 0` (the owner's INI since 0.22.69) each eye sees only 4 of the game's 8 jitter
rows in alternate-eye and AFW - half the sample coverage NVIDIA's minimum asks for (18 at Quality), lopsided per eye. Both are the same class of bug
PureDark fixed in RE9 ("Upscalers Wobbling Fix": a duplicate feature + same-eye previous view-projection) and the Flat2VR gist describes for UE AFR.
§3 is the fix list in order; §4 the measurements that decide the two things still unverified.

## 1. The rule, and what each eye actually gets today

`[NV §3.17]` "DLSS natively supports multiple views, including VR, by creating multiple DLSS instances with one associated to each view ... have the
DLSS evaluation calls be made on the DLSS instance handle associated with the view currently being upsampled." `[NV §3.6]` "The motion vectors map a
pixel from the current frame to its position in the previous frame" - for a per-view instance, *that instance's* previous frame. `[NV §3.7.3]` jitter
"must know how the jitter for this frame was applied", in render-res pixels, within +-0.5, same axes as the MVs. `[NV §3.7.1.1]` phases = 8 x
(out/render)^2: Quality 18, Balanced 24, Performance 32, DLAA 8; engine minimum 16.

| Input | Same-frame (Z0) | Alternate-eye (frozen right tick) | AFW (every tick simulated) | Rule |
|---|---|---|---|---|
| Feature per eye | H0 left / H1 right `[CODE L2039-2041]` | same | same | PASS |
| History age | 1 pair | 2 ticks | 2 ticks | - |
| Camera MV, static pixels (private velocity run with `fakeCam`) | this eye, 1 pair back - correct | this eye, 2 ticks back - correct | correct | PASS (`sameEyeRun`, bank per eye) |
| **Camera MV, object pixels (G-buffer velocity)** | engine prev camera = **left render of this tick** for the right eye (IPD shift, zero time) unless chain on | **the other eye one tick back** unless chain on | same | **FAIL unless `dlss_eye_chain=1`** `[CODE L838-841, L1436]` |
| Object motion span | 1 sim tick = history span - correct | right (frozen) tick: **0 or 1 step - unverified** (`[CODE mvfix.h L12]` asserts reuse of the palette; RENDER_PLAN says rebuilt) | 1 tick vs a 2-tick history -> mvfix x2 within 3 m, gated | OPEN (§4.1) |
| **Jitter, pairing on** | both renders one Halton phase of 18, projection == told, unjit pass fixed | same, phase per pair | same | PASS (0.22.54) |
| **Jitter, pairing off (owner's INI)** | 8 rows, both renders the same row - fine | **4 even rows left / 4 odd rows right** `[CODE L1881, L2488]` | same | **FAIL** (the 0.19.50 defect, back) |
| Jitter scale after a feature recreate | `kx/ky` measured once, never remeasured `[CODE L1896]` | same | same | FAIL (§3.3) |
| Reset | game's reset forwarded to the other eye; mode / pairs / shadows changes reset both `[CODE L1998-2016]` | same | same | PASS, but chain / AFW / mvfix / unjit toggles are not in `md` (§3.5) |
| Exposure | the game's flags copied to H1; AutoExposure bit never decoded; nothing equalises the eyes | same | same (and it blinks at half rate under AFW) | OPEN (§3.4) |
| Fog / shadow / SSR | shadow mask per eye (default on); fog per eye only with `fog_per_eye 1` (default 0); SSR shared | same | same | OPEN |
| Streamline path (`slSetTag` etc.) | dead - the game uses NGX directly `[CODE L1847]` | - | - | remove |

The three references converge on the same recipe `[REF]`: two instances (PureDark RE4R/RE9: duplicate NGX feature, `handle[eye]`), **same-eye
previous view-projection written into the engine's "old VP" so the engine's own velocity pass outputs this eye's camera motion** (RE4R
`TemporalUpscaler`, RE9 `fix_motion_vectors`), **an independent jitter index per eye advanced only when that eye renders** (RE4R
`m_jitter_indices[eye]++`), auto-exposure off, and - for UE where object MVs span one frame - the object term summed over the intermediate frame
(PureDark `FixUEObjectMotion` with `InUEVelocityPrev/InDepthPrev`, range 3 m, dead-band 2.5) `[REF PDAFWPlugin.h L144-165]`.

## 2. Findings, ranked (file:line in `gotvr_dlss_audit.md`)

1. **B1 - object-pixel camera motion is cross-eye in every mode unless the chain is on; default off.** `fakeCam` only reaches the private
   `AA_Velocity` run; skinned / dynamic objects' velocity uses the engine camera's previous matrices = the previous *render*. Scenario: head still,
   Jin walking: the hands' vectors carry 6.5 cm of parallax, the history has them a sim step back -> the trailing hand. `mvWanted()` also requires the
   chain, so with the shipped default `dlss_afw_motion_fix` is inert and `DLSSMV/s` prints nothing. The 0.19.99 reason for turning the chain off
   ("objects in one eye only, more jitter") was that the chain also feeds culling and the other cross-eye temporal passes.
2. **B2 - jitter pairing off = 4 of 8 rows per eye** in alternate-eye and AFW (eye parity locked to counter parity). The owner judged the game's own
   jitter "calmer" before 0.22.54 fixed the unjittered-pass bug; the two were never compared again. Fewer sub-pixel positions looks calmer and aliases
   more (the 0.19.93 lesson).
3. **B3 - `kx/ky` stale after `render_size` / quality change** (F2 cycles it live): told jitter != rendered by the size ratio until restart.
4. **B12 - exposure never checked.** If the create flags carry AutoExposure (0x40), each eye estimates its own; under AFW the host alternates each
   eye's render and the other eye's warp -> a brightness blink at half rate (0.22.60 listed exposure as a suspect, never measured).
5. **B6 - live toggles that change the MV basis (Ctrl+Alt+E chain, Ctrl+Alt+W AFW, mvfix gate flips, Ctrl+Alt+V unjit) do not reset either feature** ->
   one smeared frame per eye and a confusing A/B.
6. **B7 - mvfix gate flaps** (ON at >= 50 % far pixels within 0.25 px, SUSPEND < 30 %; u1030b measured 40-50 %) and the `ST[3]` alternative
   pixel-centre convention is logged but never used; the depth ring entry `dep` picks is matched by size/format only. Until the far mismatch is
   explained (foliage vs convention), the x2 may double a convention error.
7. **B4 - the frozen right tick's object MVs in alternate-eye are asserted, not measured** (zero vs one step).
8. **B8 / C - redundant work:** with the chain on, the private velocity run and the three `prePass/postPass` copies duplicate the engine's own output;
   `mvfix` copies the depth a second time (`zT` beside `dep::scratch`). **B14** the Streamline hooks never fire on this title.
9. **B15** - 18 phases is right for Quality only; `PerfQualityValue` / `Width/OutWidth` are already read at creation.
10. **Missing in the references' list:** `InFrameTimeDeltaInMsec` - with per-eye features each eye's real interval is 2 ticks under alternate-eye /
    AFW; passing the game's 1-tick delta tells DLSS motion is twice as fast `[REF dlss_vr_mods §5.6, NV guide]` (check whether the game sets the key;
    if so, double it per eye).

## 3. Changes, in order

### 3.1 Per-eye camera motion for ALL pixels (fixes 1) - two routes, pick by R0
- **Route A (the references' way):** write this eye's previous view-projection into the engine's "previous camera" fields that the **G-buffer
  velocity shaders** read (the `+0x2C0` reprojection and `+0x400..0x42C` constants `sameEyeRun` already produces), through the constant-buffer upload
  that carries them to the geometry passes (as `hFalloc` / `tl_p25Gate` already does for pass 25 `[CODE L1555, L1608]`), and leave `+0x180 / +0x380 /
  +0x560` (culling, HiZ, the passes that broke in v80) on the engine's chain. R0: one capture with `Insert` (the velocity dump) of a walking Jin, head
  still, chain off vs this patch: the hands' |mv| must drop from ~parallax to ~0.
- **Route B (if A's upload is not found in a session):** keep `dlss_eye_chain 1` as the default whenever `vr_afw 1` or alternate-eye with DLSS, and
  bank the remaining cross-eye consumers per eye (SSR / AO / previous depth) the way pass 25 and the fog already are - the v80 complaint was those,
  not the chain itself.
- Either way: `DLSSMV/s` prints "motion fix idle: dlss_eye_chain 0" when that is why; README gains `dlss_eye_chain`.

### 3.2 Jitter (fixes 2, 3, 9)
- **`dlss_jitter_pairs 2`: the game's own 8 offsets, 8 per eye.** Reuse the pairing machinery: a per-eye phase counter advanced on each render of
  that eye (RE4R's `m_jitter_indices[eye]++` `[REF]`), the row written from the game's own table values (`orig[]`) instead of Halton, in `project()`
  and `beforeUpscale()`. Then the headset A/B the owner never got: pairs 0 (today) vs 1 (Halton 18) vs 2 (game table, full coverage per eye), all
  with the unjit fix on. The DLSSJIT/s line gains a per-eye 8-bin histogram of `counter & 7` at evaluate so mode 0's 4-row defect is visible in one line.
- Phases from the quality mode: `8 * ceil((OutWidth / Width)^2)` from `ck[]` at creation instead of the INI 18.
- `jit::reset()` in `hNgxCreate` (feature 1) and whenever `RVA_RSIZE` differs from the measured size - re-measure `kx/ky`.
- Keep both eyes on the same phase in same-frame (they are one moment); in alternate-eye / AFW a shared phase has no meaning - per-eye sequences are fine `[NV: no stereo phase rule]`.

### 3.3 Object motion under alternate-eye / AFW (fixes 6, 7)
- **Sum, don't double:** PureDark's `FixUEObjectMotion` takes the intermediate (other-eye) frame's velocity + depth and adds the two one-tick object
  displacements `[REF VR.cpp L135-136]`. `mvfix` already copies this tick's MV and depth; keep the previous tick's pair (one more copy, or reuse
  `dep::scratch`'s ring) and compute `obj = (mv - cam)_now + (mv - cam)_prev` reprojected through the depth, falling back to x2 where the previous
  sample is missing (disocclusion). Accelerating hands and the swung katana stop over- / under-shooting.
- **Dead-band** `dlss_afw_motion_min_px` stays (0.5); add PureDark's **ignore threshold** semantics on the summed term (2.5 px at a 2160 reference) so
  sub-pixel noise on static geometry is never amplified ("static world gets worse" `[REF gist]`).
- **Range:** 3 m is UE's first-person heuristic; GoT is third person with enemies at 3-10 m. Make it depth-adaptive: full fix to 10 m, fading to 0 by
  20 m (far foliage noise is what the 3 m protects against; test with the far-match % per depth band).
- **Gate:** median residual of low-|mv| far pixels (not the 50 % count), hysteresis (ON at median < 0.15 px, OFF at > 0.6 px for 90 passes), and
  auto-pick the pixel-centre convention from `ST[2]` vs `ST[3]` once; verify the depth ring entry is the one `AA_Velocity` bound (match by pointer at
  the bind, not by size). R0 for 6: indoors, no wind, head still: far-match must be > 90 %; if not, the mismatch is convention / ring, not foliage.

### 3.4 Exposure (fixes 4)
- Decode the create flags at creation and log them (HDR, MVLowRes, MVJittered, DepthInverted, DoSharpening, AutoExposure).
- If AutoExposure is set: `dlss_auto_exposure 0` clears bit 0x40 on **both** features and the game's `Exposure` texture (it is among pass 59's inputs
  `[LOG BUGLOG L659]`) is what DLSS gets - one value for both eyes, as Unity passes one `preExposure` to both views `[REF HDRP DLSSPass.cs]` and
  RE4R sets `enableAutoExposure = false` `[REF]`. `[NV §3.9]` lists exposure error symptoms: ghosting of moving objects, blur / banding, exposure lag.
- Measure: a 1/64-grid mean-luma readback of each eye's DLSS output per second (L, R, |L-R|) in `DLSSEYE/s`; under AFW |L-R| > 1 % is the blink.

### 3.5 Reset and warm-up (fixes 5)
- `md` at L1998 gains `g_dlssEyeChain`, `g_afw`, `mvfix::enabled`, `mvfix gate state`, `g_jitUnjit`: any change resets both features once.
- `onModeSwitch`'s camera cut counts `Cam_TemporalUpdate` entries, not slot-43 calls, so both eyes get the cut (B5).
- Warm-up windows as PureDark `[REF]`: 30 frames after a pause / menu / flat context, 90 after a render-size or mode change, before the mvfix gate may
  turn on and before `afw` trusts B.
- **History-interval self-check** `[REF gist]`: a ring of {eye, tick, feature} per evaluate; a WARN line when a feature's previous evaluate was not the
  same eye exactly one pair / two ticks ago (a dropped or doubled frame), with an automatic `Reset` on that feature.

### 3.6 Remove redundant work (fixes 8)
- `velWanted()` and the `prePass/postPass` swap off when the chain (or 3.1 route A) already gives the engine's velocity pass this eye's camera:
  one full-screen velocity pass and three full-res copies per eye-frame saved.
- `mvfix::atVel` reads `dep::scratch` instead of copying into `zT`; the stats readback once per second, not per evaluate.
- Delete the Streamline hooks and `hSLC` or gate them behind `dlss_streamline_debug` (B14).

### 3.7 Same-frame (Z0) specifics
- Variant N keeps the frame counter for the second render (the analogue of UEVR's "decrement frame count ... fixes motion vectors in the right eye"
  `[REF FFakeStereoRenderingHook.cpp L3418]`) - PASS. But the right render's **object** camera term is the IPD shift at zero time unless 3.1 lands;
  with 3.1 the right render's engine "previous camera" must be the right camera of the previous tick (bank[1]), not this tick's left.
- Both renders one jitter phase - keep.

### 3.8 Hand-off to the warp (ties into AFW_REVIEW_0_22_72 D1/D2)
- Once 3.1 / 3.3 exist, `mvfix` already has `obj = mv - cam` per pixel at render size: publish it (R16G16_FLOAT or an R8 "moving" mask at 2.5/2160)
  beside the depth so the host's resolve can (a) skip the history blend / own-image sources on moving pixels (PureDark's mask 10 `[REF shader 42]`),
  (b) later advect B by object motion (ET's `v - camV`). This is the one missing input for the warp's remaining double-image sources.

### 3.9 Cost and presets
- `[NV §2.4]` DLSS J/K at 4K output: 4090 1.06 ms, 4080 1.49, 4070 Ti 1.97, 3080 Ti 2.06, 3070 3.17 (per evaluate; ~linear in output pixels).
  GoTVR evaluates at `render_size` per eye (3072^2 = 1.14 x 4K): **~1.2-3.6 ms per eye-frame** depending on the GPU - once per tick in alternate-eye /
  AFW, twice in same-frame. Per-eye output above the headset's recommended per-eye size buys nothing after the compositor's resample: set
  `render_size` to ~1.0-1.2 x the runtime's recommended width (log it: `xrEnumerateViewConfigurationViews` recommended vs `render_size`).
- Presets `[NV §3.12]`: K default for Quality/Balanced/DLAA (310+), M for Performance, L sharper but "more expensive", J "slightly less ghosting at the
  cost of extra flickering". VR communities (DCS, MSFS) settled on J/K over C/E/F for ghosting. Keep `dlss_preset` K unless the owner prefers J's trade.
- Sharpening: keep DLSS's off `[NV: deprecated]`; if crispness is wanted, sharpen the warp output in the host (PureDark `AFW_Sharpness 0.6` on the
  warped eye only) - never into DLSS's input.

## 4. Measurements that decide the open items (one simulator session + one headset log)
1. **B4 right-eye object MV (alternate-eye):** head still, one katana swing, the `Insert` velocity capture on an odd tick: |mv| on the blade = 0 or one
   step? Zero -> apply the summed object term (3.3) to the right eye in alternate-eye too.
2. **mvfix far-match indoors, no wind, head still:** > 90 % or the gate validates a convention error (3.3).
3. **Per-eye output luma** (3.4) in AFW: |L-R| per second.
4. **Jitter histogram per eye** with pairs 0 / 1 / 2 (3.2) and the headset A/B: shimmer on thin edges (ropes, grass tips), stability of the hands.
5. **Hands trail test** for 3.1: walking, head still, chain off vs on vs route A: the DLSS double of the hands must vanish; `DLSSMV/s` near fixed px
   should drop toward 0 when the camera term is right (the fix then has little left to add).
6. The 0.22.72 kunai "band" (owner: a see-through trail behind the held kunai; BUGLOG: "most likely the upscaler's history on a see-through object"):
   with 3.1 the kunai's camera term is right; if the band stays, it is the transparent trail with no MV `[NV §3.15: objects with missing motion vectors]`
   - cover > 0 pixels could be given the `pInTransparencyMask` / `pInIsParticleMask` inputs the eval struct carries (R0: does the DLL honour them for
   preset K? the guide only documents BiasCurrentColor for F).

## 5. Order
1. 3.1 route A R0 (a session) -> route A or B (a day). 2. 3.2 pairs=2 + histogram + reset on recreate (half a day), headset A/B. 3. 3.5 resets +
self-check (an hour). 4. 3.4 exposure decode + luma line (an hour; the fix if auto). 5. 3.3 summed object motion + gate (a day). 6. 3.6 cleanup.
7. 3.8 moving mask to the host. 8. 3.9 render_size vs recommended.

## 6. For the owner - paste to the main thread
> Read `docs/DLSS_STEREO_PLAN.md` (sources in `docs/research/afw-refs/gotvr_dlss_audit.md`, `nvidia_dlss_rules.md`, `dlss_vr_mods.md`). Two
> root causes: (1) object pixels (hands, katana, enemies) get cross-eye camera motion in every mode because `fakeCam` only reaches the private
> velocity run and `dlss_eye_chain` defaults to 0 - §3.1: write this eye's previous camera into the G-buffer velocity constants (route A), else
> default the chain on and bank SSR/AO per eye; (2) with `dlss_jitter_pairs 0` each eye sees 4 of 8 jitter rows in alternate-eye/AFW - §3.2: a
> per-eye phase counter over the game's own table (`pairs 2`), phases from the quality mode, re-measure on feature recreate. Then §3.5 (reset on
> chain/AFW/mvfix/unjit toggles, 30/90-frame warm-ups, history-interval WARN), §3.4 (decode create flags; one exposure for both eyes; per-eye
> output luma line), §3.3 (sum the intermediate frame's object motion instead of x2, 10 m adaptive range, median gate), §3.6 (drop the private
> velocity run + swap under the chain, one depth copy, delete the Streamline hooks), §3.8 (publish `mv - cam` to the host for the warp's moving
> mask). Run §4's measurements first - items 1 and 2 decide two of the fixes.
