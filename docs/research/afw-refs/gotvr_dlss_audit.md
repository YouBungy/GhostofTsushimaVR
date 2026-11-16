I have what I need. Here is the audit.

# GoTVR per-eye DLSS audit (origin/main 33cd62f)

Scope read: `mod/src/gotvr.cpp` `namespace dlss` (L1832-2134), `namespace taa` (L1297-1710), `namespace occ` bank/chain (L819-848), `hCamT` (L789-808), `hSlot43` (L11199-11449), `hSLPass` (L11781-11791), `hGameTick` (L2445-2489), `secondHalf` (L15333-15387), `dep::onVel` tail (L1812-1816), the per-second log block (L16080-16160), INI reads (L480-561), `mod/src/mvfix.h`, `docs/BUGLOG.md` DLSS sections, `docs/research/afw-dlss-research-0-22-68.md`, `docs/RENDER_PLAN.md`, `README.md`. No `docs/DLSS*.md` exists.

Terminology used below: **H0** = the game's NGX feature (`ngxH0`), **H1** = the mod's right-eye feature (`ngxH1`), **chain** = `dlss_eye_chain` (`occ::chainRestore`, L797/L847), **private velocity** = the extra `AA_Velocity` run with `fakeCam` (L1431-1439), **pairing** = `dlss_jitter_pairs` (`dlss::jit`).

Important framing fact: the game does not use Streamline for DLSS. It calls NGX directly (BUGLOG 0.11.1, L1847-1850). So everything in `dlss::` built on `slSetTag / slSetConstants / slEvaluateFeature / slDLSSSetOptions / hSLC` (L2048-2108) is dead for this title: `optsSecond` is never set, `remapNow()` is never true, `nConstFake` counts a function whose output goes nowhere. NGX `EvaluateFeature` takes no camera matrices at all; the only camera-dependent input DLSS gets is the motion-vector texture. This matters for section A: "constants per eye" is not a thing on this path.

---

## A. Per-mode input tables

### Shared facts (all three modes)

| Item | What the code does | Refs |
| --- | --- | --- |
| Feature handles | Game creates H0 (`hNgxCreate`, L1970-1985). First evaluate with `g_camEye==1` creates H1 from the *evaluate* parameter object, with the game's creation keys copied on first (`ckWrite`, L2031-2037). Left evaluates go to H0 (L2041), right to H1 (L2039). | L1970-2043 |
| Eye selection at evaluate | `rightEye()` = `g_camEye.load()==1` (L1846); `g_camEye` is written at `Cam_TemporalUpdate` on the game thread (`g_camEye = g_pairPhase`, L792). Pass 59's pre-callback records the evaluate inline on the game thread (L11764-11766), so the read is same-thread, same-tick. | L792, L1846, L2026-2041 |
| Jitter: who writes | Game thread, `hSlot43`: `dlss::jit::project(g_pairPhase, g[8], g[9], jx, jy)` (L11428) replaces P20/P21 (`g[8]/g[9]`, L11429-11430) with `kx*hx[eye], ky*hy[eye]` and writes the table row `row(counter)[0..1] = hx, hy` (L1903). Render side (pass 59 pre-callback, still game thread): `jit::beforeUpscale()` (L1911-1920) rewrites `row(counter)` with `toldFlip(g_jitTell, hx[e], hy[e])`. The game's upscaler reads the row into `Jitter.Offset.X/Y` (L1859). | L1880-1920, L11426-11430 |
| Jitter: sign/y | Table row is in render pixels; projection gets `kx = bmx*2/W` (pixel to NDC, sign measured, L1896). Game's own path tells DLSS `(row.x, -row.y)` for a projection offset `(+row.x, +row.y)` (y-down for DLSS); `DLSSIN/s` `d1` is the y-down check and reads 0.000 px on the simulator (BUGLOG 0.22.25, L2008-2010). `g_jitTell` default 0 (no extra flip). | L1908, L2008-2010 |
| Jitter: `dlss_jitter_unjit` | `Cam_TemporalUpdate` runs slot 43 twice: once with the sub-rect `+0x694` set to identity (unjittered; the source of `+0x2C0` reprojection and `+0x400` velocity constants) and once jittered (L781-787). `unjitPass()` (L1873) = inside CamT, first slot-43 call, rect == (-1,-1,1,1). With `g_jitUnjit && g_dlssJitPairs && state==1` that call gets `jx=jy=0` (L11428) instead of the paired jitter, so the MVs carry no jitter step. Only relevant when pairing is on. | L1873, L11427-11428 |
| Pairing gate | `project()` returns the game's own jitter unless `g_dlssJitPairs && ngxH1 && state>=0` (L1881). State 0 measures 12 agreeing frames across 8 row offsets, else refuses after 60 (L1884-1898). `kx/ky` are computed once and never remeasured (`jit::reset()` is never called in production, only self-tests). | L1869-1899 |
| Depth | Always the game's own per-render depth (ring entry, L1826); nothing per-eye needed, each render has its own. | L1826 |
| Reset | `evalEye` (L1997-2018): `md = mode*100 + jitPairs*10 + shadowsPerEye` change -> `resetPend[0]=resetPend[1]=1` (L1998). Game's `Reset==1` on eye e -> `resetPend[1-e]=1` (L2001). Pending on e and game not asking -> `Set("Reset",1)`, evaluate, `Set("Reset",0)` (L2016). Game asks Reset from `cam+0x7D8` (sig at L2162 `cmp [rsi+0x7D8]`). Steady AFW: game asks 0/s (BUGLOG 0.22.60 L5707-5709). | L1986-2018 |
| Exposure | Whatever the game passes at evaluate (exposure texture, BUGLOG L659). Create flags are copied to H1 (`ck[6]`), so if the game sets `AutoExposure` (BUGLOG 0.19.50 L3418 says "plus depth-inverted / auto-exposure from the game") each feature estimates exposure from its own eye's history. Nothing in the mod reads or equalises exposure between eyes. Flags are logged as a raw int, never decoded. | L1959, L1973, L3418 |
| Sharpening | `DoSharpening` (bit 32) cleared at creation for both features when `dlss_sharpen=0` (L1976-1977). | L1974-1977 |
| Preset hint | `ngxPresetHint(params)` on the game's creation params (L1935-1945); copied to H1 via `ck[8..13]`. J/K refused when DLL < 310 (L1937). | L1935-1945, L1959-1960 |
| `DLSS.Enable.Output.Subrects` | Read at creation (`ck[7]`), written onto the evaluate params before H1's creation, then restored to whatever the evaluate params had (L2033-2035). Only restored if it existed on the evaluate params (`was[k].ok`) - otherwise stays set, harmless for evaluate. | L1959, L2031-2035 |
| Output | The game's upscaler output slot `0x141EBA130` (`RVA_SLOT_UPS_OUT`, L11788), one per render; the publisher takes the back buffer per eye. H1 writes the same output resource as H0 would. | L11788 |
| Fog / shadow / SSR / bloom histories | Shadow mask pass 25 per eye when `perEyeShadows()` (= `ownMotion()` under DLSS, L1426) and `dlss_shadows_per_eye` (default 1), mode 6 = history with the engine's previous camera (L519-522, L1554). Pass 24/26 banks exist but default off (`dlss_prepass_per_eye`/`dlss_ssfx_per_eye` 0, L512, L515). Fog per eye only with `fog_per_eye=1` (default 0, L538) and only in same-frame or AFW (L1683). SSR: no per-eye history (research doc "Not done 5"); `fp_ssr_off` turns it off in first person. Bloom: not touched anywhere. | L1426, L1462, L1506, L1561, L1683 |

### Mode 1: same-frame (`stereo_z0`, `g_zPhase >= 0`)

| Eye | Feature | Projection jitter / told jitter | Motion vectors | Reset | History age |
| --- | --- | --- | --- | --- | --- |
| Left (render 1, `g_pairPhase=0`) | H0 | Pairing on: phase `pair % 18` (pair++ at eye 0 on a new counter, L1901-1902); projection and table row both `hx[0]`. Pairing off: the game's row `counter&7`. Variant N keeps the counter for render 2 (L15348), so both renders read the same row. | Static pixels: private velocity with `fakeCam` = `rep` from `sameEyeRun` on `bank[0]` (L1308-1313) = left camera of the previous tick (BANK/s confirmed "own, 1 frame old"). Object pixels (G-buffer skinned/dynamic velocity): the engine's prev camera = `Cam_StorePrev` at this tick start = the **right render of the previous tick** (L838-841) unless chain on. Object motion: 1 sim tick = correct span for a 1-pair history. | As shared | 1 pair (the previous tick's left render) |
| Right (render 2, `g_zPhase=1`) | H1 | Same phase as left (`hx[1]=hx[0]`, L1902). Row written again with `g_camEye=1` at `beforeUpscale`. | Static: `bank[1]` = right camera of the previous tick (stored at this tick's `Cam_StorePrev` with `g_camEye` still 1 from the previous second half, L838-841; BANK/s "own"). Object pixels: engine prev camera = `Cam_StorePrev` inside `secondHalf` (Z0S 6, 0x59C710, L15353) = **this tick's left render** -> camera component is the IPD shift at zero time, unless chain on. Object motion: the frozen clock in `secondHalf` (L15346) means current pose == left render's pose -> object motion 0 if the palette is rebuilt, or P(prev)->P(now) if the frozen render reuses the left render's palette (RENDER_PLAN L13-15 says rebuilt once per tick, stamped by the counter, which variant N keeps -> reused). Not captured; see B4. | As shared | 1 pair |

Evaluates per tick: 2. `evOtherHalf` (L2027) checks the game thread half vs eye; not reported as nonzero anywhere in docs.

### Mode 2: alternate-eye (`xr=4`, `g_zPhase<0`, `!g_afw`), right tick frozen

| Eye | Feature | Jitter | Motion vectors | Reset | History age |
| --- | --- | --- | --- | --- | --- |
| Left (even tick, simulated) | H0 | Pairing on: new pair each left tick, phase shared with the following right tick. Pairing off (owner's INI since 0.22.69, BUGLOG L5315-5318): `counter&7`, and because `g_pairPhase ^= 1` every tick (L2488) while the counter increments every tick, the left eye only ever sees the 4 even rows. | Static: private velocity, `bank[0]` = left camera 2 ticks ago (correct for a 2-tick history). Object pixels: engine prev camera = the frozen right tick's camera (previous tick) -> camera component = IPD shift plus one tick of head motion, **not** the 2-tick left-to-left motion, unless chain on. Object motion: previous palette = right frozen tick's = pose P(n-1), current P(n): one sim step = 2 ticks = correct span. | As shared | 2 ticks |
| Right (odd tick, frozen) | H1 | Same phase as the left tick of its pair (pairing on). Pairing off: only the 4 odd rows. With a Halton-2 x axis the even and odd halves sit on opposite half-pixels (L1861-1862). | Static: `bank[1]` = right camera 2 ticks ago (correct). Object pixels: engine prev camera = this pair's left tick (IPD shift, zero time) unless chain on. Object motion: pose unchanged in the frozen tick -> 0 if the palette is rebuilt with the frozen pose, or P(n-1)->P(n) if the palette is reused (mvfix.h L12-13 asserts the latter; RENDER_PLAN L13-18 reads as the former for TAA). Unverified by capture. | As shared | 2 ticks |

Evaluates per tick: 1 (2 per pair).

### Mode 3: AFW (`g_afw`, `g_zPhase<0`), every tick simulated

| Eye | Feature | Jitter | Motion vectors | Reset | History age |
| --- | --- | --- | --- | --- | --- |
| Either (alternating per tick) | H0 / H1 | As alternate-eye. Note the two eyes are now different moments, so "shared phase per pair" has no physical meaning; harmless. Pairing off -> 4 rows per eye. | Static: private velocity with this eye's 2-tick camera (correct). Object pixels: engine chain = previous tick (other eye) unless chain on; `mvWanted()` (L1992) *requires* `g_dlssEyeChain`, so the AFW fix implies chain on. Object motion: 1 tick (every tick simulated), history 2 ticks -> `mvfix` adds `(mv - cam)` once (`extra=1`, k[18], mvfix.h L195) for pixels with reversed-Z depth `> near/range_m` (3 m) and object motion > 0.5 px, only when the gate is ON (`enabled==1 && gate.state==1`, L192). Far moving objects (> 3 m) keep half-length vectors. | As shared. The AFW on/off toggle (Ctrl+Alt+W) is not in `md`. | 2 ticks |

Evaluates per tick: 1, plus one `mvfix` compute dispatch and 2 copies per tick.

---

## B. Correctness findings

Severities: **H** high (visible artefact, likely in the owner's setup), **M** medium, **L** low, **?** unverified claim that needs a measurement.

### B1. (H) Object-pixel camera motion is wrong in every mode unless `dlss_eye_chain=1`, and the default is 0
- `fakeCam` only reaches the mod's private `AA_Velocity` run (L1436) and the shadow passes. The G-buffer velocity written for skinned/dynamic objects uses the engine camera's previous matrices, which `Cam_StorePrev` fills with the **previous render's** camera (L838: "prev slots := current = the camera of the LAST tick, i.e. eye g_camEye"). In alternate-eye/AFW that is the other eye one tick back; in same-frame the right render's "previous" is the left render of the same tick.
- So for pixels covered by Jin's arms, the katana, enemies, horses: camera component = IPD shift (plus 0 or 1 tick of head motion) while DLSS's history for that eye is 2 ticks (or 1 pair) back. This is exactly BUGLOG 0.19.98 (L4398-4402). 0.19.99 reverted the default to 0 because the chain also feeds culling and the other cross-eye temporal passes (L4409-4411, 0.20.1 L4414-4417).
- Scenario: head still, Jin walking; the hands' vectors say "moved by 6.5 cm of parallax" while the history shows them where they were a sim step ago -> the trailing hand copy the owner keeps reporting.
- `mvWanted()` (L1992) requires the chain, so with the shipped default the README's `dlss_afw_motion_fix 1` is silently inert; `DLSSMV/s` prints nothing because `nRun` never increments. The README table (L201-204) does not list `dlss_eye_chain` at all.

### B2. (H) With `dlss_jitter_pairs=0` (the owner's current INI) each eye sees only 4 of 8 jitter phases in alternate-eye and AFW
- Eye parity is locked to counter parity (`g_pairPhase ^= 1` L2488 vs counter +1 per tick). `project()` returns early (L1881) so the game's `counter&7` row is used. This is the 0.19.50 defect verbatim (L1860-1862): a lopsided 4-sample pattern per eye, different per eye. 8 phases is also below the 18 the guide wants for Quality (L1863).
- The owner found the game's own jitter "calmer" (0.22.49/0.22.69). The 0.19.93 lesson applies (L1913-1915, BUGLOG L4343-4347): fewer distinct sub-pixel positions looks calmer and aliases more. The two have never been compared in the headset since 0.22.54 fixed the unjittered-pass bug (BUGLOG L5315-5318). Same-frame variant N is unaffected (both renders read the same row, 8 phases each).

### B3. (M) Pairing's pixel-to-NDC scale `kx/ky` is measured once and never re-measured
- `kx = bmx*2/W` at measurement (L1896) using the render size at that moment. The game recreating the feature (resolution / quality change -> `hNgxCreate`, L1979-1983) or dynamic resolution does not call `jit::reset()` (never called outside self-tests). Afterward the projection offset is `kx*hx` in the old pixel size while the table row (told jitter) is `hx` in the new pixel size -> told != rendered by the ratio of sizes. F2 cycles `render_size` live (README L163).
- Fix: in `hNgxCreate` (feature 1) call `jit::reset()` and clear `onAt`; or recompute `kx` from `RVA_RSIZE` each call instead of caching `bmx`.

### B4. (?) Right-eye object motion in alternate-eye is asserted, not measured
- mvfix.h L12-13: "its right tick is a frozen copy, so the object motion spans the same two ticks as the camera's". RENDER_PLAN L13-18 says the palette is rebuilt once per tick, stamped by the frame counter, which the frozen tick advances. If the frozen tick rebuilds the palette with the unchanged pose, the right eye's object MVs are zero and only the camera part is present -> right-eye-only ghost on moving objects in alternate-eye. If the palette is reused, both claims hold. The Insert capture (L1711-1716) can settle this in one run (head still, swing; compare right-eye MV magnitude on the blade).

### B5. (M) Mode-switch "camera cut for both eyes" reaches one eye
- `onModeSwitch()` sets `g_flatCut = 2` (L2405). `hSlot43` decrements it on every CAM-A call (L11412), and `Cam_TemporalUpdate` makes two slot-43 calls per tick (unjittered + jittered, L781-787; `t_camTSlot43++` L11427). Both decrements happen in the first tick, so only that eye's frame carries `+0x7D8`. DLSS itself is covered because `evalEye` forwards the reset to the other eye (L2001, L2016) and the mod's own banks clear both eyes on any cut (L1574, L1702). The engine's other cross-eye temporal passes get a one-eye cut. Low visible impact, but the log line at L2459 overstates what happens.

### B6. (M) Live toggles that change the MV basis do not reset DLSS
- `md` (L1998) covers `mode`, `g_dlssJitPairs`, `g_dlssShadowsPerEye` only. Not covered: `g_dlssEyeChain` (Ctrl+Alt+E, L15837), `g_afw` (Ctrl+Alt+W: history span changes from frozen-copy to simulated), `mvfix` gate flips (mvfix.h L146-149) and `mvfix.txt`, `g_jitUnjit` (Ctrl+Alt+V). After Ctrl+Alt+E the next evaluate reprojects a history built under one camera basis with vectors from another -> one frame of smear per eye, and a confusing A/B for the owner.

### B7. (M) `mvfix` gate flaps near its threshold and the "far mismatch" is unexplained
- Gate ON needs 50% of far samples within 0.25 px; SUSPEND at < 30% (mvfix.h L54, L58). u1030b measured 40-50% (research doc L24). Once ON it stays unless < 30%, so in practice it is mostly ON with half the far pixels disagreeing with the camera motion the mod computes. Candidates not yet separated: wind-blown foliage writes object MVs (expected), the velocity pass sampling the depth differently from `camAt((id+0.5)*sz.zw)` (`ST[3]` measures the other pixel-centre convention; its value is logged but never used to switch), the `dep` ring entry chosen for the depth copy not being the one `AA_Velocity` read (dep picks "a 32-bit depth of the MV's size", L1803-1804). A head-still, no-wind check (indoors) would give the clean number. Until then the 2x correction on near pixels might also be applied where `(mv - cam)` is really a depth/convention error, which the doubling then doubles.

### B8. (M) Chain + private velocity + swap are redundant together
- With `dlss_eye_chain=1`, `chainRestore` (L797) puts this eye's previous camera into CAM-A before `Cam_TemporalUpdate`, so the engine's own `AA_Velocity` output already equals the private run. Yet `hVelDo` still runs the extra full-screen velocity pass and copy (L1436-1438), and `prePass/postPass` do three full-resolution copies per frame (L2119-2120, L2131). `mvfix` separately copies the engine buffer (`mvC`, mvfix.h L170) and ignores the swapped content entirely (it replaces the `MotionVectors` parameter). Pure waste under the chain; not a correctness bug.

### B9. (L) `prePass/postPass` race surface
- `tl_swapped` is thread_local and the pass is recorded on the game thread, so prePass/postPass pair correctly. The engine state tracker is told COPY_SOURCE then COPY_DEST (L2119-2120) and left in COPY_DEST after postPass (L2129); the engine's next transition from COPY_DEST is handled by `engTrans` since it goes through the engine's own tracker. `velo.t[1]` is implicitly promoted (simultaneous access). OK as long as pass 59 stays on the game thread; `evGame` (L2026) is the only check and is not asserted against `nNgxEval`.

### B10. (L) `g_camEye` staleness
- Not a problem today: `Cam_TemporalUpdate` sets `g_camEye` and pass 59 is recorded inline in the same tick on the same thread (L11764-11766, DLSSEYE/s "on the game thread"). It would become a problem if the game ever defers the Streamline pass to a worker (then `beforeUpscale`'s `row(counter)`/`hx[e]` and `rightEye()` could be the next tick's). `evRepeat`/`evOtherHalf` exist (L2026-2027) but no doc records a headset value; worth reading once.

### B11. (L) H1 creation and release details
- Created from the evaluate params with `cmd` = the evaluate's command list (L2034): fine, the init work precedes the evaluate on the same list.
- `hNgxCreate` with `old && old != *out` releases H1 immediately (L1981) while GPU work may still reference it; the normal path (`hNgxRelease` first) is fine. The game very likely releases before recreating, so low.
- H1's first evaluate is not given `Reset=1`; DLSS treats a new feature's first frame as a reset internally, so cosmetic.
- `ckWrite(params, was, n)` only restores keys that existed on the evaluate params (L1969 `if (in[k].ok)`); creation-only keys the game never sets at evaluate stay on the shared parameter object. Harmless for evaluate, but the logged "the evaluate parameters ... before the right eye's creation" line will look different on later runs.

### B12. (M) Exposure is per feature and never checked
- If the game's create flags include `AutoExposure` (0x40; BUGLOG L3418 implies yes, but the logged int is never decoded), each eye's exposure is estimated from that eye's own history inside DLSS. Under AFW the host shows each eye's render and the other eye's warp alternately, so a per-eye exposure difference blinks at half rate (BUGLOG 0.22.60 L5702-5706 lists exposure as a suspect). Nothing measures the L/R luma difference of the *DLSS output*; `tstat`/the brightness meter measure the back buffer. A per-eye mean-luma readback of the two outputs (one 1/64 grid per second) would answer it. If auto-exposure is on, clearing bit 0x40 and feeding the game's exposure texture would make both eyes share one value (the game evidently has an exposure pass: "exposure" among the pass-59 inputs, BUGLOG L659).

### B13. (L) `dlss::active()` and the DLAA case
- `active()` (L1844) treats `gameUpMethod==1` or an evaluate in the last 2 s as "DLSS running". DLAA is method 0, so after any 2 s gap without evaluates (loading, map, pause menu) the render-side gates (`velWanted`, `perEyeShadows`, `jit::beforeUpscale`) are off for the first frame back; `hNgxEval` itself refreshes `lastEval` before checking (L2024-2026) so routing is fine. One frame of engine-chain inputs into a per-eye history: negligible.

### B14. (L) Dead Streamline path still installs
- `dlss::install()` (L2093-2101) runs for `dlssMode 1/2` (L15705) and hooks four `sl.interposer` exports that this game never calls for DLSS. `hSLC` likewise. `perEye()` depends on `optsSecond || ngxH1` (L1853), i.e. effectively `ngxH1`. Remove or gate behind a `dlss_streamline` debug flag to shrink the hook surface.

### B15. (L) Jitter phase count ignores quality mode
- `g_dlssJitPhases` default 18 is right for Quality (1.5x). Balanced (1.72x) wants 24, Performance (2x) 32, DLAA 8. `ck[4]` (`PerfQualityValue`) and `Width/OutWidth` are already read at creation (L1959) so the phase count could be derived as `8*ceil((OutWidth/Width)^2)` instead of an INI constant.

---

## C. Performance

| Mode | NGX evaluates / tick | Output res per eye | Extra full-res work per eye-frame (DLSS path only) |
| --- | --- | --- | --- |
| Same-frame | 2 | `render_size` square (README L163; owner runs 3072, research doc L26) from a Quality render of ~2048 | private `AA_Velocity` pass + 1 copy (L1436-1438); 2 copies in `prePass` (L2119-2120) + 1 in `postPass` (L2131); pass 25 bank: 1-3 copies + optional velocity swap 3 copies (L1577-1597, L1613); fog (if on) 4 volume copies |
| Alternate-eye | 1 | same | same as above |
| AFW | 1 | same | same, plus `mvfix`: depth `CopyTextureRegion` + MV `CopyResource` at the velocity pass (mvfix.h L169-170), a full-res compute dispatch, 1 stats readback copy per evaluate (L197-205) |

Removable:
1. Under `dlss_eye_chain=1`: the private velocity run and all three swap copies (B8). Keep them only when the chain is off.
2. `mvfix` could consume the engine MV buffer in place (it is already in COPY_SOURCE at that point, L1814) instead of `mvC`; the depth copy is forced by the typed D32_S8X24 format (L21) but could be shared with the `dep` depth layer's `scratch` (same size, R32, already copied two lines earlier at L1810) instead of a second copy into `zT`.
3. The `beforeUpscale` table write duplicates `project()`'s write except for `toldFlip` (L1903 vs L1919); with `g_jitTell==0` one write suffices.
4. The 2 evaluates per same-frame tick are inherent; the 3072 output per eye is the host's `render_size`, not a DLSS cost.

---

## D. Instrumentation

Present (per second): `DLSS(NGX)/s` (mode, evaluates, right on H1, handle), `DLSSIN/s` per eye (told vs projection jitter both conventions, phase classification, MV scale, sharpness; first 12 raw), `DLSSEYE/s` (evaluates per eye, game-thread count, same-eye-twice, other-half, resets asked/forwarded), `DLSSJIT/s` (state, projections paired, rows written/changed, pair/phase, unjit count), `DLSSCHAIN/s`, `DLSSMV/s` (gate state, passes, swaps, skips, far-match %, near fixed %, mean object px), `BANK/s` (previous-camera age and ownership per eye), `SHADOWMASK/s`, `FOG/s`, `AA/s`, creation-key dumps at H0/H1 creation, DLL version.

Missing:
1. Decoded create flags (HDR / MVLowRes / MVJittered / DepthInverted / DoSharpening / AutoExposure) and the exposure input (texture present? `ExposureScale`?). Needed for B12.
2. Per-eye output luma (a cheap readback grid of the DLSS output or of the eye image as published), L vs R per second. Needed for B12 and the AFW blink.
3. Phases actually seen per eye when pairing is off: a per-eye 8-bin histogram of `counter&7` at evaluate would show B2 in one line.
4. A one-line assertion that `evGame == evaluates` and `evRepeat == 0` turns red when violated (today both are just numbers in a long line).
5. `mvfix`: the `ST[3]` alternative pixel-centre match rate is logged but never compared; log the chosen convention and auto-pick the higher. Also the depth ring entry identity vs the one the engine bound (`dep` picks by size and format only).
6. Right-eye MV magnitude on moving objects in alternate-eye (the Insert capture exists; a per-eye mean |mv| over near pixels per second would make B4 continuous).
7. A render-size / `OutWidth` change event logged with the current `kx` (B3).
8. `nStale` of `repFor` (L1331) is in `TAA/s`; under DLSS a nonzero value means the private velocity ran with the engine camera - it should be echoed in `DLSSEYE/s` so the DLSS line stands alone.

---

## E. Ranked improvements

1. **Make object-pixel camera motion per eye without the full chain (B1).** Either (a) restore only the fields the G-buffer velocity shaders read (the `+0x400..+0x42C` constants and `+0x2C0` reprojection are already produced by `sameEyeRun`; find which constant-buffer upload carries them to the geometry passes, as `hFalloc`/`tl_p25Gate` already does for pass 25 at L1555, L1608-1612) and leave `+0x180/+0x380/+0x560` (culling/HiZ) to the engine; or (b) keep the chain but bank the remaining cross-eye consumers (SSR, AO, previous depth) per eye the way pass 25 and fog are. Until then, default `dlss_eye_chain=1` whenever `vr_afw=1` (otherwise `dlss_afw_motion_fix` is a no-op) and say so in the README and in `DLSSMV/s` ("off: dlss_eye_chain 0").
2. **Jitter when pairing is off (B2).** Give each eye all 8 rows by writing `row(counter)` from a per-eye phase counter (`phase[eye]++` per render of that eye) in `beforeUpscale` and in `project`, i.e. reuse the pairing machinery with the game's own table values instead of Halton - a "`dlss_jitter_pairs=2`: the game's offsets, 8 per eye". Then A/B in the headset against pairs=1 and pairs=0 with the unjit fix on. Decide 18 vs 8 phases by `PerfQualityValue` (B15).
3. **Re-measure the jitter scale on feature recreation (B3).** In `hNgxCreate` (feature 1): `jit::reset()`; also compare `W/H` at `project()` against the measured size and drop to measuring when they differ. One line.
4. **Reset on every basis change (B6).** Fold `g_dlssEyeChain`, `g_afw`, `mvfix::gate.state==1`, `mvfix::enabled`, `g_jitUnjit` into `md` at L1998 (`md = ... + chain*1000 + afw*10000 + ...`), and make `onModeSwitch` set the cut for two *ticks* (count `Cam_TemporalUpdate` entries in `hCamT`, not slot-43 calls, B5).
5. **Settle B4 and B7 with two captures.** (a) Alternate-eye, head still, one katana swing, Insert capture: right-eye |mv| on the blade (zero or one step?). If zero, apply the `mvfix` object term (`extra=1`) to the right eye in alternate-eye too, or make the frozen tick's palette "previous" the left tick's previous. (b) AFW, indoors/no wind, head still: `DLSSMV/s` far-match % - if still < 90%, the mismatch is depth/convention, not foliage, and the gate is validating the wrong thing; switch `camAt` to whichever of `ST[2]`/`ST[3]` wins and confirm the ring entry.
6. **Exposure (B12).** Decode the flags at creation; if `AutoExposure` is set, log it loudly and offer `dlss_auto_exposure=0` (clear bit 0x40 on both features) provided the game supplies the `Exposure` texture (check with `Get(ID3D12Resource**)("Exposure")` at the first evaluate, same vtable slot 9 mvfix already uses). Add the L/R output luma line.
7. **Drop redundant copies (B8, C).** `velWanted()` -> `velWanted() && !(g_dlssEyeChain && dlss::active())` for the private run and the swap; `mvfix::atVel` to reuse `dep::scratch` instead of `zT`.
8. **Remove the Streamline path (B14)** or gate it; it is 60 lines of hooks and counters that can never fire on this title and confuse the `DLSS(SL)/s` reader.
9. **Assertions in the log (D4).** Turn `evRepeat`, `evOtherHalf`, `evGame != evaluates`, `repFor` stale under DLSS, and `nJitToldBad` into prefixed `WARN` lines when nonzero, so a headset log can be scanned for them without reading the per-second block.

Nothing in this audit was changed in the repository.