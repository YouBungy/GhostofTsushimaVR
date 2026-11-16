I have now read all the AFW code paths (xrafw.h, afwmath.h, mvfix.h, host.cpp frame(), the shared block, and the gotvr.cpp pace/packet/publish/depth/mvfix glue) plus the BUGLOG 0.22.54–0.22.61 sections and the three review/diagnosis docs (found under /mnt/attach/outputs, not in the repo). Here is the audit.

---

# AFW audit — GoTVR 0.22.64 / host 0.18.6 (origin/main 0ec67eb)

Files: `/home/claude/ghostoftsushimavr/mod/src/{xrafw.h, afwmath.h, mvfix.h, host.cpp, gotvr_shared.h, gotvr.cpp}`. Line numbers are from this checkout. Severity tags: **bug** / **perf** / **quality** / **ghosting** / **robustness**.

## 0. Architecture as read (so the findings have a frame)

- Game: `hGameTick` (gotvr.cpp:2431) — under AFW every tick is simulated (`freeze` false, :2456), the tick first waits for a new host pose packet (`afwPace`, :2381–2392, poll `S->poseSeq` with `Sleep(1)`, give-up 20 ms), renders ONE eye (`g_pairPhase ^= 1`, :2474), and the packet's `poseFrame` becomes the image's `ticket` (:2536). Publish (`pub::copyFrame`, :13072–13194) copies the back buffer into `tex[e*3+b]`, the depth scratch into `dtex[ti]` (top-left `dep::sw x dep::sh`, :13097–13102), signals one shared fence, then writes the `GvSlot` seqlock.
- Host: `frame()` (host.cpp:498) publishes a pose per `xrWaitFrame` (:510–517), reads all 6 slots (:532–536, CPU fence check only), picks newest-per-eye, A = the newer of the two eyes (:546), computes `afwDst = otherEye(A.pose, IPD from this frame's views)` (:549), warps A into the other eye with B = that eye's own newest image as hole filler (:635–644), copies the native eye (:646–649), sends depth for both eyes (:658–663), declares `shown[e].pose = afwDst` for the warped eye (:651).
- Warp (xrafw.h): clear map + CNT (`clr`), splat A's render-size depth into an R32_UINT map with `InterlockedMax` (1×1 footprint, :51–57), a full-screen resolve PS (:83–141) with an 8-neighbour crack/speck rule, hole handling (row search R=128, `ownIter`, `own`, `beyondNear`), history blend, `lin()`, two RTs (colour + reversed-Z depth). Result kept per eye (`lastKey`, :241–242) and only copied while unchanged.

## 1. Correctness

### 1.1 `S->afwOn` is written twice per tick — host can observe the 0 in between
**bug (visible as a one-frame pop)** — gotvr.cpp:2448 `if (S) S->afwOn = 0;` then :2457 `S->afwOn = g_afw.load() && g_zPhase.load() < 0 && S->depthOn ? 1 : 0;`. Between the two statements run `uiDecide()`, the same-frame bookkeeping and `g_flatRender` checks. The host reads `S->afwOn` once per frame (host.cpp:542). If it lands in that window, `afwWant` is false, the frame takes the `S->mode == 4` pair path (:553–561): AFW slots carry pair-style tags (left tick F → tag F, right tick F+1 → tag F, :13185), so a "complete pair" is found and both eyes are shown **unwarped with their own one-tick-apart poses** — the previously warped eye jumps from `afwDst`/A content to its own stale native image for one frame, then back. At 90 ticks/s × 90 host frames/s the window (a few µs) is hit occasionally; it reads as a random single-frame judder.
Fix: compute the value once into a local and write `S->afwOn` once; or keep the write at :2457 only and let the flat path write 0 explicitly.

### 1.2 Depth metadata is published outside the slot seqlock
**robustness (race, fails safe but costs frames)** — gotvr.cpp:13100–13102 write `S->depthW[ti]`, `depthH[ti]`, `depthNear[ti]`, `depthFrame[ti]` *before* `gvWriteBegin(&sl.seq)` (:13188); the host reads them *after* the slot read, unlocked (host.cpp:547 `S->depthFrame[t] == pick[a].frame`, :637 `S->depthNear[sa.tex]`, :639, :661). Because `ti` is reused every 3rd publish of that eye, the host can read slot (frame F, old) then `depthFrame[ti]` already = F′ (the game is republishing into the same `ti`) → mismatch → `nSkips++` and the frame falls back to the unwarped per-eye-newest path (same symptom as 1.1). It cannot read a *wrong* depth for A (the compare protects), but `depthNear[sa.tex]` at :661/:663 is read a second time later in the frame and can differ from `A.cam.nearM` read at :637 — the depth layer's `farZ` would then disagree with the depth values written by the warp.
Fix: put `depthW/H/Near/Frame` into `GvSlot` (they are per-image facts) so the seqlock covers them; read `nearM` once.

### 1.3 `lin()` is unconditional, but the swapchain format may not be sRGB
**bug (brightness mismatch between eyes → 45 Hz flicker)** — xrafw.h:141 `return po(lin(c), dd);` ("the target is sRGB") and :59. `psoFmt = eyeSc[0].fmt` (host.cpp:542) which `makeChain` picks as `srgbOf(texFmt)` *if offered*, else "any typeless-compatible" (:117–118) — i.e. possibly `R8G8B8A8_UNORM`; and for a 10-bit / FP16 back buffer `srgbOf` returns the same non-sRGB format (:107–111). In those cases the warped eye is written linear into a non-sRGB target while the native eye is a byte copy (:646–649): the two eyes differ in gamma and each eye alternates native/warped every frame → exactly "the brightness kept flickering". Also the bilinear `SampleLevel` filters gamma-encoded values (minor).
Fix: pass a `linearize` flag in `prm2.y` set from `psoFmt` being an `_SRGB` format (or make the SRV an `_SRGB` view and the RTV `_SRGB` so the hardware does both conversions and `lin()` goes away). Log the picked format next to "AFW: per-pixel warp ready".

### 1.4 `content[]` letterbox is not honoured by the warp
**bug (conditional)** — host.cpp:693 declares `imageRect = content` for game images, and the warp output is declared with the same rect. But the resolve maps `uv = pos.xy / sz.xy` over the **whole** W×H (xrafw.h:84) and the splat maps A's `dW x dH` depth to `[0,1]` of the whole image (:53). When `S->content` is active (gotvr.cpp:13166–13171: a 16:9 picture letterboxed in a 16:10 window, measured bars), the fov covers only the content rect, so the warp's rays and the depth↔colour mapping are vertically mis-scaled by `H/content.h` and the warped eye is squashed/misregistered against the native eye. The depth layer (`di.subImage.imageRect = content`, :695) is then also wrong for the warped eye (full-image depth cropped).
Fix: pass `content` to `constants()` and map uv ↔ pixel through the rect (or refuse AFW while `content[2] != 0` and log it).

### 1.5 Resolve reads A's depth in a NON_PIXEL state when `hasB` is false
**quality (API validity)** — xrafw.h:249 transitions `a.depth` to `NON_PIXEL_SHADER_RESOURCE` (for the compute splat); :266 binds `gpuAt(2 * (hasB ? b.tex : a.tex) + 1)` as `DS` for the **pixel** shader. With `hasB == false` the PS reads a resource in a non-PS state — a debug-layer error, undefined on some drivers. Nothing in the shader reads `DS` when `!hasB`, but the binding/state pair is still invalid.
Fix: transition `a.depth` to `NPSR | PSR`, or bind a null/dummy SRV when `!hasB`.

### 1.6 The warped eye's declared `fov` comes from B, not from the frame that was warped
**quality** — host.cpp:651 `shown[e] = best; if (warped) shown[e].pose = afwDst;` — `fov`, `frame`, `flags`, `ticket` stay B's (this eye's *last native* image). `dfov = best.fov` is also what the resolve rays use (:643). This is only correct because `afw_render_union` makes both eyes' fov identical; with `afw_render_union=0` or when the fov margin/union setting changes live, the warped eye is rendered and declared with a fov the content wasn't generated for (A's). Also `shown[e].frame`/`ticket` then mislabel the displayed content (it is A's moment).
Fix: for the warped eye use A's fov (`sa.fov`) for `dfov` and for the declaration, and set `shown[e].frame/ticket` from A (document that `shown[e].fence` stays B's for the reuse key).

### 1.7 The "speck" rule fattens every concave silhouette and thin far structure
**ghosting / shimmer** — xrafw.h:95–96: a *covered* texel whose depth is ≥25 % behind 5+ of its 8 neighbours takes the nearest neighbour. This is true for the 0.18.6 hand specks, but also for: (a) sky texels (value `1u` → `asfloat` ≈ 1e-45, so *every* real neighbour is "25 % nearer") at concave corners of branches/leaves against sky; (b) 1-texel background gaps between fingers, fence slats, foliage. The warped frame thus has fattened edges that the native frame does not → edges pulse at the half rate (the owner's "wobble/shimmer" on vegetation, hands). The `nc >= 5` rule for *empty* texels (:97) has the same concave-corner bias (an empty background texel at a concave hand corner becomes hand).
Fix: require the speck to be *isolated* (e.g. `nn >= 7`, or both horizontal **and** both vertical neighbours nearer), skip the rule when `a == 1u` (sky) unless `nn == 8`, and gate on a disparity-sized minimum depth (a 25 % relative step at 30 m is sub-pixel disparity, it cannot be a crack).

### 1.8 Hole fallback "B unwarped at the same uv" (src 3) is unregistered content
**ghosting** — xrafw.h:117–118: a hole with no far side (or only a near side) shows B at the *same uv*, one tick old, with no reprojection at all. With head rotation at ~1°/frame that is ~20 px of misregistration beside every hand silhouette, changing every frame (wobbling slivers). PureDark never shows the previous frame unwarped (research note); at minimum rotation-only reprojection of B (B's rotation vs dst's) costs nothing extra.
Fix: compute `ub` via `own()`-style rotation-only mapping (`q = rotT(bR, rotR(dR, ray(dT, uv)))`, `ub = proj(bT, q)`), i.e. treat B at infinity; keep the `bd > bP.w*0.5` far-only gate.

### 1.9 History blend (default 0.4) blends moving content
**ghosting (high confidence this is part of the "double image")** — xrafw.h:138–139: for every `src == 0` pixel (≈90 % of the picture) where B's depth agrees within `2*agree` (6 % relative, = 6 cm at 1 m, 18 cm at 3 m) the colour is pulled 40 % toward B, gated only by luminance (`1 - 8*|Δlum|`). A hand/arm/katana moving 1–3 cm per tick passes the depth gate, and skin-on-skin or cloth-on-cloth passes the luminance gate → a 40 % copy of the object at its previous-tick position in every warped frame, i.e. a double image at half rate. Jin's running body, enemies at 2–5 m, swaying grass all qualify. ET's `ApplyAfwHistoryBlend` shifts the fetch by object motion (`v - camV`); this host has no motion vectors, so the blend is uncompensated.
Fix (cheapest first): default `afw_history_blend` to 0 until a moving mask exists; or require `|c - cb|` small per channel *and* a tiny depth gate (`0.5*agree`); or ship the game's velocity image (mvfix already copies it per eye) to the host and skip blending where object motion > 0.5 px.

### 1.10 `pick[e]` carries the synthetic `afwDst` pose into the next frame
**robustness (latent)** — host.cpp:539 `pick = {shown[0], shown[1]}` and :651 stores `afwDst` as the warped eye's pose. Next frame, if no new image for that eye arrived, `pick[e].pose == afwDst` and it becomes **B** with a pose that is not the pose B was rendered with (it is "A's pose shifted by the IPD" from the previous frame). Today this is masked because `same` (:242) is true and the warp is skipped — but any key change (`mode` via Ctrl+Alt+D, `agree`, a float-noise difference in `afwDst`) re-warps with B misregistered by one tick of head motion → wrong hole fills and history blend for that frame. Also `leadNote` compares `pick[0].pose` to the lead ring and can never match the synthetic pose (harmless, early return at :483).
Fix: keep a separate `declared[e]` for the layer and leave `shown[e].pose` as the image's real pose.

### 1.11 Minor conventions checked and found consistent
- Reversed-Z, infinite far, `1u` = covered-at-infinity, `asuint` monotonic for positive floats (:57, :96); runtime depth `nearZ=INF, farZ=nearM` (:696). OK.
- Pixel centres: splat `(id+0.5)/sz2`, dst `floor(u*sz)`, resolve `m = int2(uv*sz.zw)` with `uv` at pixel centre, `ud` at texel centre — all floor-consistent. OK.
- `own()` tolerance is relative on reversed-Z (`|db-eb| <= tol*max`), i.e. relative in distance. OK.
- Ticket vs seqlock: `afwPace` compares `poseSeq` (even counter) while `GvSlot::ticket` carries `poseFrame` — two counters, used consistently (gotvr.cpp:2382/2539 vs host.cpp:551). OK.
- CNT sampling: `(uint)pos.x & 15` on pixel centres = every 16th pixel in x and y (1/256). OK, but the counts exist only for frames that actually warped; reused frames are not sampled (fine) — note the `S->hostAfwPx*` export drops the src-3 count (`pu`, :709).
- Doc rot: gotvr_shared.h:185–187 still describes `afwDebug` 2/3 as "other eye only / own only"; xrafw.h:23–24 and the INI parse (gotvr.cpp:555) use bit 0 tint / bit 1 own-first.

## 2. Performance

### 2.1 GPU work per host frame (when a new native image arrived — i.e. every frame when the game keeps up)
- `clr` dispatch over the map (render size, e.g. 1707² ≈ 2.9 M threads) + 4 CNT writes (xrafw.h:257).
- `splat` dispatch, one atomic per depth texel (≈2.9 M `InterlockedMax`, :259).
- Resolve PS over W×H (2560² ≈ 6.5 M px): 9 map loads each, plus for hole pixels up to 2R=256 loads (:107–108), `ownIter` 4 iterations × (1 depth load) (:72–81), `beyondNear` up to 4R=512 loads (:123), `own()` for src-0 pixels in the history blend (one more depth load each, :138).
- `dup` PS over W×H for the native eye's depth (:302) every new image.
- Copies: outT→swapchain (W×H×4 B), outD→depth swapchain, outN→depth swapchain, native colour copy (host.cpp:648) — ~4 × 26 MB ≈ 105 MB/frame ≈ 9.4 GB/s at 90 Hz. Not a bottleneck on a desktop GPU but it is the largest fixed cost after the resolve, and the colour result could be rendered straight into the swapchain image when the key changes (keep the copy only on `same`).
- Measured: 0.17–0.23 ms/warp in the simulator (BUGLOG 0.22.56/0.22.59) — but that was with R=48 and few holes; 0.18.5 restored R=128 **and** added the 4R=512 `beyondNear` loop. Worst case (a hand across the face → 10–15 % holes, many "near one side" cases) was 2.4 ms with R=128 before `ownIter` existed. `ownIter` now runs *first* (:110) so most holes exit before the row search only if it converges; where it does not (hand moved), the full 2R + 4R walk runs. **perf:** expect multi-ms spikes in combat; the AFW/10s average hides them — log the max per 10 s too (timestamps are already there).

### 2.2 Reuse and churn
- `lastKey` (:241–242) reuse works only if `afwDst` is bit-identical frame to frame. `afwDst` is recomputed every frame from this frame's `xrLocateViews` relative transform (host.cpp:547–549); any runtime float noise in `inv(va)*vb` defeats the memcmp and forces a full re-warp although nothing changed. Check `nReused` ("shown again unchanged") in a run where the game is slower than the headset: it should equal (host frames − new images). If it is ~0, quantise the IPD transform or key on the *source* pose and a rounded offset.
- Descriptors: `views()` only per generation (:221), `targets()` only per size — fine. `cbuf` written per slot after `beginCl` waited on that ring's fence (:90) — safe.
- No per-frame allocations in the host AFW path. mvfix creates 4 descriptors per evaluate into a 16-set ring (mvfix.h:184–188) — fine.

### 2.3 CPU waits and contention
- `afwPace` (gotvr.cpp:2387) polls with `Sleep(1)`: adds 0.5–2 ms of start latency per tick *if* the process timer resolution is 1 ms; if nothing in the game process called `timeBeginPeriod(1)` (Win10 2004+ makes resolution per-process), `Sleep(1)` is ~15.6 ms and every paced tick overshoots a whole frame. AFWPACE/s shows the average wait; it should be well under a frame. Consider a named event set by the host after `gvWriteEnd(&S->poseSeq)` (the review's 2.2 suggestion) or `NtQueryTimerResolution` logged once.
- The host's queue is HIGH priority and the process HIGH scheduling class (host.cpp:359, :900–904); the game is BELOW NORMAL. The warp is small, but the timestamp pair measures wall time on the GPU and includes any time-slicing with the game, so "GPU ms" is an upper bound on the warp's own cost.
- `beginCl` waits ≤500 ms on the 3-deep ring (:90); `targets()` does a full `gpuIdle()` on size change (:204) — fine, rare.

### 2.4 Game-side extra per-eye work added by AFW
- `dep::onVel` copy of the depth plane (gotvr.cpp:1801–1803) and, with mvfix, a second depth copy + an MV copy at the velocity pass (mvfix.h:166–167) and a compute pass + stats readback at the evaluate (:193–201). Two depth copies of the same plane per tick — `dep::scratch` and `mvfix::zT` — could be one.

## 3. Ghosting / double image / wobble risks (ranked)

1. **History blend on moving content (1.9).** 40 % of a one-tick-old copy on anything whose depth agrees within 6 % — the most direct code path to "objects have a double image", and it applies on every warped frame only, so it also *alternates* (visible as wobble).
2. **DLSS object-motion fix is gated on `dlss_eye_chain`** — gotvr.cpp:1982 `mvWanted()` and :1805 both require `g_dlssEyeChain.load()`, whose INI default is written as `0` (:539) and whose comment at :293 says "eye chain OFF by default (v80)". With the chain off, the DLSS history is still this eye's two-tick-old image (per-eye viewport) while skinned motion spans one tick → the same half-length vectors, and mvfix never runs. There is **no log line** for this case (DLSSMV/s prints only when passes or skips occurred, :15761). **ghosting / robustness:** log "motion fix idle: dlss_eye_chain=0" and consider running the fix whenever `dlss::ownMotion()` under AFW, independent of the chain.
3. **mvfix range 3 m** (mvfix.h:38, `d > dNear` with `dNear = near/3 m`, gotvr.cpp:542). Enemies at 3–10 m keep half-length object vectors → the double image persists for anything farther than 3 m that moves (owner: "ghosting might not be limited to the hands"). UEVR's 3 m is a hand heuristic in UE games. Suggest raising to ≥10 m or depth-adaptive (the far-pixel gate already measures where camera motion matches).
4. **mvfix gate flapping.** `gateStep` (mvfix.h:49–58) turns on at ≥50 % within 0.25 px and *suspends* when <30 % over 90 passes; wind/foliage-heavy scenes sit near those thresholds (simulator: 45–55 % at 0.05 px). Each suspension re-introduces the double image for ≥30 passes then removes it again — visible toggling. Prefer a robust statistic (median residual), restrict the far sample to low-|mv| pixels, or never suspend once on unless the format changes.
5. **Speck/crack fattening (1.7) and unregistered src-3 fill (1.8)** — edge pulsing and slivers beside the hands, both half-rate.
6. **Depth jitter (W4, acknowledged not done):** the splat uses the DLSS *input* depth (jittered by that eye's phase) against DLSS *output* colour; silhouettes in the warped frame are offset by up to ±0.5 render px that changes sign with the phase. Carry the jitter offset per slot and shift the depth lookup.
7. **Per-eye DLSS state alternation (W3):** each display frame shows one eye's DLSS reconstruction (exposure, sharpness, 2-tick-old history) in both eyes, then the other's — inherent; mitigated only by a correctly gated history blend (1.9). Jitter phase per eye is fine under AFW (`pair++` on eye 0, gotvr.cpp:1891–1892: each eye walks the full Halton sequence).
8. **"A at infinity" fallback (xrafw.h:124, `g == 0`)** shows the near object itself (rotated) in its own disocclusion — a second hand. Counted under src 2 only; worth its own counter.
9. **Fence-less texture reuse:** the game overwrites `tex[ti]` every 3rd publish of that eye without any host fence (by design, gotvr_shared.h:12). A host GPU stall > ~60 ms would tear A or B. Low probability; just know it exists.

## 4. Robustness

- **Generation change frees textures the host GPU may still read** — host.cpp:163–169 `dropShared()` releases `tex[]`/`dtex[]` immediately; `targets()` does call `gpuIdle()` (xrafw.h:204) but `dropShared` does not, and the previous frame's command list (in flight on the 3-deep ring) references the old shared textures via SRVs and copies. Resolution change / texture rebuild (gotvr.cpp:13083–13086) is the trigger. Add `afw::gpuIdle()` (or wait `ownVal[ring]` for all rings) at the top of `dropShared`.
- **Flat/menu contexts under AFW** — `afwA < 0` leaves `pick[]` at per-eye-newest with no pair check (host.cpp:544, 553 `if (afwWant) {}`); transitions where one eye's newest is flat and the other's is 3D show mixed content for a frame or two. The theatre check uses `shown[0]` only (:717).
- **hasB false** — after a flat interlude `age > 4` (:639) or a missing depth → holes get stretch/infinity fills; fine, but `age` is computed from pair-style tags and the comment ":638 pairs carry the left eye's tag" is only true because the right tick is tagged `frame-1` (gotvr.cpp:13185) — if that tagging ever changes for AFW, `age` breaks silently.
- **Game slower than headset** — handled: `same` reuse + positional timewarp with the depth layer. Verify with `nReused` (2.2).
- **Pace give-up** — `g_afwStalled` (gotvr.cpp:2391) stops waiting until a packet arrives; `t & ~1` handles a half-written seq. OK. `poseValid==0` never waits. OK.
- **VD 72 Hz vs runtime 90 Hz** — the host paces to the runtime (90); VD drops ~1 in 5 frames, so each eye's native cadence becomes irregular (W2). `xr_display_hz` exists; recommend 72 or confirm 90 end-to-end.
- **Dynamic resolution** — mvfix skips on `cam+0x6B7` (mvfix.h:159); the AFW depth region is published per image (`depthW/H`) so the warp follows; `dup` scales. OK.
- **Shared-fence/generation**: `(LONG)sl.gen == texGen` and `sl.fence <= done` (host.cpp:535) — correct; the host never GPU-waits on the game.
- **`S->depthNear` default** — `dep::nearM` is the *last* velocity pass's near (gotvr.cpp:1804) read on the present thread; a cutscene near-plane change lands one tick late on `depthNear[ti]`. The warp handles different `aP.w/bP.w/dP.w` correctly (afwmath.h:39), so only that one frame is off.

## 5. Instrumentation — present vs missing

Present: `AFW/10s` (builds, GPU avg ms, reused, own-source, skips, depth sent, new native images, same-eye repeats, ticket next/same/missed/age, src shares, view, agree) host.cpp:702–710; `AFWPACE/s` (gotvr.cpp:15803–15806); `AFWTIME/s` (:15796–15802); `TICKWAIT/s` (:2423–2429); `DLSSMV/s` (:15758–15762); `BODYJIT/s`; `afw_debug` tint (bit 0) and own-first (bit 1); `mvfix.txt` live A/B.

Missing for the issues above:
- GPU **max** per warp per 10 s and the time of the whole host AFW path (dup + 4 copies), not just the warp.
- Per-10 s counts of: speck replacements (1.7), crack fills by rule, `ownIter` converged vs rejected by `holeOwnOk`, src-2 "stretched" vs "A at infinity" (split), history-blend pixels and mean weight (1.9).
- `nReused` vs (hostFrames − nNative) to prove the reuse key works (2.2); `same` misses due to `afwDst` noise.
- A one-line "AFW config" log: swapchain format sRGB?, `content[]`, union on/off, `dlss_eye_chain`, `afw_history_blend`, mvfix state — many findings here are silent misconfigurations.
- A **moving-content debug view**: tint pixels where the history blend applied (and its weight) and where B was used in a hole; currently green covers both src 1 and src 3 (xrafw.h:140 tints src 3 yellow, but src 1 holes vs own-first are indistinguishable).
- mvfix: count gate transitions per minute; a histogram (or p50/p95) of object-motion px for near pixels; a per-eye split (left/right features can differ).
- Host-side: a counter for frames that took the pair path while `afwOn` flickered (1.1) — i.e. log when `afwWant` toggles between consecutive frames without a flat flag change.
- Timer resolution in the game process (for the `Sleep(1)` pacer).

## 6. Checklist for the next (ahead-of-GitHub) version

1. **Is `afw_history_blend` still 0.4 and still ungated by motion?** If yes, test with 0 first — it is the most likely source of the remaining double image on hands/body (1.9). If a velocity image now reaches the host, check that the gate uses `|mv − camMv|`, not `|mv|`.
2. **Is mvfix actually running in the owner's config?** Check `dlss_eye_chain` in the INI and that DLSSMV/s shows "ON" with passes ≈ ticks; check the 3 m range and whether suspensions occur during play (item 3.2–3.4).
3. **Format/gamma path**: confirm the eye swapchain format is `_SRGB` in host.log ("swapchain … format"); if not, the warped eye is darker than the native one (1.3).
4. **`S->afwOn` single write** (1.1) and `depthW/H/Near/Frame` inside the slot (1.2) — or evidence that the race was handled another way.
5. **Speck/crack rule changes** since 0.18.6 (xrafw.h:93–98): any further loosening will fatten more edges; look for a sky exclusion and an isolation requirement (1.7).
6. **src-3 fallback**: is B still sampled unwarped at the same uv (1.8)?
7. **Union fov still on by default**, and `dfov`/declared fov for the warped eye taken from A (1.6).
8. **Reuse**: read `nReused` in a headset log where the game < headset rate; expect ≈ frames − new images (2.2).
9. **Worst-case resolve cost**: a hand-in-face test with the GPU max logged (2.1); if > 1 ms, early-out the row search when `ownIter` converged and cap `beyondNear` by disparity (`f_px·IPD/z_near`) instead of 4R.
10. **Generation change safety**: `gpuIdle()` before releasing shared textures (4).
11. **Depth jitter (W4)** and the `content[]` rect (1.4): both are "works only because of the current config" items; make sure the config they depend on is logged.
12. **Doc rot**: `gotvr_shared.h` afwDebug comment vs the bit semantics; `AFW_*` docs referenced from BUGLOG are not in the repo (`docs/AFW_REVIEW_0_22_56.md`, `AFW_U0257_DIAGNOSIS.md`, `AFW_PERF_AND_WOBBLE_HANDOFF.md` live only in `/mnt/attach/outputs`).

No files were modified.