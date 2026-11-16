# Same-frame stereo and LOD swaps: what other games and mods say (2026-10-26)

**The problem.**
- In same-frame mode, LOD model swaps don't blend. They jump, while moving, in each eye on its own.
- There is extra pop-in after turning around (seen in flat Z0, two renders with the same camera).
- Alternate-eye blends normally.
- The left eye is the game's own render, so the extra right-eye render changes state that the next frame's render reads.

**Tried and not fixed:** history stamps, variant I, tail3, bank, prep. Static RE ruled out the movie player, the GPU-time throttle and the light-quality governor (BUGLOG 0.22.9).

Evidence tags: `[PLAYBOOK]` = the VR modding playbook (project docs). `[MOD-SRC]` = another mod's source, from our earlier notes in SAME_FRAME_OTHER_MODS.md. `[WEB]` = public page, linked. `[INFERENCE]` = my reasoning, not proven.

## 1. The bug class has a name: per-frame state advanced by a pass now run twice

- **Playbook ch14, "A history buffer is not the only thing that carries state across a frame boundary"** `[PLAYBOOK]`
  - Passes keep a small mutable "this frame" packet and advance it once per invocation.
  - Render twice and it advances twice.
  - SOMAVR hit it twice: SSAO's phase float, and tone-mapping's exposure / fade / grading packet.
  - Their fix both times: *capture the pre-update packet and the committed result before eye one, replay that same baseline for eye two, then restore eye one's committed result*. That way exactly one logical update persists per frame.
  - The rule: any per-frame mutable state touched by a pass that now runs N times needs **one shared advance** or **one isolated copy per eye**.
- **Playbook ch17, "Count the mutation, not just the frame counter"** (Titanfall2VR) and **BN-SFX-001** `[PLAYBOOK]`
  - The first test listed: *one render, then two renders with identical cameras*. The state delta must agree, and hook counts alone prove nothing.
  - Our flat Z0 test (0.21.9) already was that test: identical cameras, and the pop-in appeared.
  - So this is **double mutation**, not a left/right camera difference. That also explains why rfix (the right eye on the left eye's position) didn't help.
- **The God of War same-frame mod met the per-object form** `[MOD-SRC]`
  - Skin palettes: the engine takes "previous = renderObject+0x1a8 if it was stored one frame id ago".
  - Kick 2 saw kick 1's current palette as "previous", so characters had no motion in eye 1.
  - Fix: copy kick 1's previous palette per render object (double-buffered by frame parity) and hand it to kick 2.
  - This is the closest match to our LOD symptom: **per-object state keyed by a frame id that both renders share**.
  - Their first, whole-.data bank was rejected (F-011): it also rewound per-frame GPU allocation counters. What shipped is a 6-entry whitelist. Lesson: bank exact fields, never a blind diff.

## 2. LOD and fade state are temporal state with an owner

- **Playbook ch14 #per-view-decisions** `[PLAYBOOK]`
  - "LOD selection, occlusion query results ... need an owner and a reuse path, not two independent computations."
  - Make the decision once from one reference view and lend it to the other eye.
- **Unreal's own design** `[WEB]`: the temporal LOD state per view (`FTemporalLODState`) stores *"the last two camera origin samples used for stateless temporal LOD transitions"* and the last two times. `GetTemporalLODTransition` returns *"the blend factor between the last two LOD samples"*. So the crossfade is driven by a two-sample history.
- **Unity** `[WEB]`: animated cross-fade *"begins as soon as the model's screen size ratio reaches the next LOD threshold"* and runs for a set duration.
- `[INFERENCE]` Either way, a crossfade is persistent state that starts at a transition and advances over time or frames. If a second render in the same tick re-runs the update, it can do one of three things:
  - overwrite the sample pair;
  - see "already updated this frame / not seen last frame" and snap;
  - restart the fade.
  Any of these gives a hard swap in every following frame, in both eyes.
- **Dithered (stochastic) LOD needs fresh noise per frame plus accumulation** `[WEB]`: NVIDIA's stochastic LOD *"creates a cross-dissolve ... by randomly assigning pixels"*. *"Over multiple frames, the accumulation ... produces a blend."* Under variant N both renders of a tick share the frame index, so the dither noise repeats. That can make fades noisier, but it can't explain the hard swaps, because variant I (z1i) didn't change them.

## 3. Visibility and "seen last frame" state

- **Playbook ch14 #cpu-visibility-history** (SOMAVR in HPL2 source) `[PLAYBOOK]`
  - One visibility tracker with two node sets alternates on every render call.
  - With two renders per frame, *eye zero reads the previous pair's eye-one set*.
  - "Any visible set that is double-buffered so this frame can consult the last one is the same hazard under another name."
  - A LOD fade that keys on "was visible last frame" is exactly this shape.
- **Playbook ch17, "What runs out"** `[PLAYBOOK]`: *cross-frame state keyed by an identity two eye passes now share*. Example: HPL's occlusion query IDs 1..4, reused immediately, so a second render collides with the first render's outstanding result.
  - Our matches: the proxy-set object's per-render counter (+0x88, +2 per render) and its double buffer (+0x90, swapped per render) are this shape.
- **Playbook ch17 R2** (FEAR VR / Far Cry 2) `[PLAYBOOK]`: *LOD managers, streaming, occlusion keep observing while you hold the camera*, and latch the transient value as truth. Fix: freeze camera provenance for the whole two-eye transaction.
  - We already keep the right eye on the left eye's position (rfix). Still to check: whether the LOD / streaming systems read the right eye's view-projection, with its eye offset.

## 4. How other mods avoid it

- **UEVR** `[WEB]`
  - "Native Stereo" uses the engine's own stereo pipeline: *"when it works, it looks the best"*, and temporal effects stay intact. That works because Unreal's LOD and temporal state were designed for two views.
  - "Synchronized Sequential" renders the two eye frames one after another on the same engine tick, with time not advancing. It shows TAA ghosting. That is close to our alternate-eye mode: a whole frame per eye.
  - Ghost of Tsushima has no built-in two-view path, so the lending has to be done by hand.
- **UEVR bug #349** `[WEB]`: lighting and GI differ between eyes and flicker under native stereo in recent UE5 games. The workaround is lowering GI. This is the same per-view-temporal-state family as our light flicker, and still open there.
- **Unreal forum** `[WEB]`: "In VR, eyes sometimes show different LODs when you are exactly at the edge of a LOD transition". That's the rivalry case; ours is the advance-twice case.

## 5. What this means for GoTVR

1. The next step is unchanged: the **0.22.10 page capture**.
   - Compare pages written *between* the renders (B) in alternate-eye vs same-frame, as planned.
   - Also compare **R between modes**: a page that the right render writes in one mode but not the other points at a "once per frame id" guard that behaves differently.
2. From the candidate pages, find the writing code with **hardware data breakpoints** on a few addresses during the right render. Save and restore the debug registers per thread (playbook RE-005 / FAIL-RE-005).
3. Fix in the playbook's pattern:
   - snapshot that state before the right render, and put the left render's committed result back after it (SOMAVR); or
   - hand kick 1's per-object "previous" state to kick 2 (God of War).
   - Bank exact fields only, never a whole-memory diff (God of War F-011).
4. Gate each fix with BN-SFX-001's control. In flat Z0 with identical cameras, the LOD state must change the same way with one render or two.

## 6. GPU-side state: what the page capture cannot see

- **Playbook glossary, "UAV side effect"** `[PLAYBOOK]`: an unordered-access write, append, atomic or counter mutation. *Repeating it may not be idempotent even when render-target transitions are restored.*
- **Playbook ch19, D3D12 go/no-go:** *"UAV/indirect writes are classified for idempotence."* `[PLAYBOOK]`
- Our proxy-set system (0x1434A2BC0, the instanced-object manager behind "Proxyset Fade" / "Proxyset Temp Fade") creates its fade buffer as a UAV (flags 0x20002) `[STATIC]`. If the per-instance fade state lives in that GPU buffer, the right render's culling / fade dispatches update it a second time, and **the 0.22.10 CPU page capture cannot see it**.
- If the capture finds no CPU candidate, the next tool is a readback of that buffer: left start vs right start vs next left, in both modes.

## 7. DLSS and TAA under same-frame: what the playbook says, against what GoTVR does

| Playbook point | Source | GoTVR today |
|---|---|---|
| **Native stereo (both eyes every frame) is DLSS's friendly mode; alternate-eye is what fights temporal accumulators** | ch19 #dlss-in-vr (UEVR) | Our DLSS was built and judged under alternate-eye (0.11-0.19.x). Same-frame is the friendly shape, so DLSS deserves a fresh test in same-frame. |
| Separate history per eye is the requirement; the layout is free | ch19, ch14 STR-015 | Per-eye DLSS features exist (0.19.x), plus each eye's previous camera (dlss_eye_chain). Not yet run in same-frame. |
| Both eyes on the same jitter phase each frame | ch19 (Skyrim Community Shaders) | dlss_jitter_pairs=1. Under variant N both renders share the frame counter, so they share the phase by construction. |
| Jitter phases >= 16 (8 x scale^2), and **report the jitter you render with** ("misreported jitter is worse than none") | ch19 (theHunter VR) | 18 phases. Whether the reported jitter matches the rendered jitter in same-frame is not checked. |
| MVJittered / DepthInverted / exposure flags | ch19 | The game's own Streamline integration sets them, correct flat. We don't change them. |
| Preset J / K / M (MSFS, DCS, Luke Ross) | ch19 | dlss_preset exists. J didn't fix shadow modes 6 / 7 (0.19.8x). M ("Ghost Killer") needs a DLSS 4.5 DLL. |
| Clear motion vectors after each evaluate, so a skipped pass gives zeros, not stale vectors | ch19 (PureDark) | Not done. |
| One-eye artifact: audit that eye's inputs (MSFS right-eye velocity buffer) | ch19, FAIL-PERF-018 | - |
| Per-object "previous" state across two kicks | God of War mod `[MOD-SRC]` | See below. |

**The same-frame TAA hazard** `[INFERENCE from STATIC]`
- GameTick's tail copies each game entity's world matrix into its "previous" slot (0x5922C0: +0x150..+0x180 -> +0x190..+0x1C0). It runs **once per tick, after the right eye**.
- So in same-frame, both renders of tick n measure object motion from tick n-1 to tick n.
- Each eye's **own** history is one tick old, so with per-eye history (per-eye DLSS, or TAA history preset 8) the moving objects are consistent.
- With the engine's cross-eye TAA, the right eye's history is the left eye of the **same** tick, yet its object motion vectors are a whole tick long. Moving things (Jin, the sword, enemies) reproject from the wrong place in the right eye.
- Alternate-eye doesn't have this: its frozen tick runs the tail between the eyes, so the right eye's object motion is zero, which matches its same-tick history. That is the 0.18.88 "translucent second hand" in reverse.
- So in same-frame, **per-eye history is the self-consistent setup**, and the engine TAA (preset 7's default) is not, for anything that moves.
- Free test, no build: in same-frame, **F6 once** moves preset 7 -> 8. That is per-eye TAA history on preset 7's own culling, which is unchanged. TAA/s shows whether the bank runs (restored / saved per second).

## 8. TAA under same-frame: the playbook's TAA material, applied to us

- **ch14, "The temporal trap"** `[PLAYBOOK]`
  - Under paired rendering, *"the previous frame is the other eye"*: TAA blends the left eye's history into the right eye's image, giving a *"permanent half-IPD ghost"*.
  - In same-frame with the engine's TAA, the right eye's history is the left eye of the same tick, and the left eye's is the right eye of the previous tick.
  - For the static world the reprojection is correct (each render's "previous camera" is the other eye's), but **near edges get parallax disocclusion**: the sword, the hands, Jin's arms.
  - That fits the user's "pixelated ghosting" and the earlier "ghosting around the sword, a different side per eye".
  - Moving objects also carry a whole tick of motion in the right eye (section 7).
- **ch14 #velocity-not-temporal** `[PLAYBOOK]`: in one title, PreyVR's wearer chose TAA under alternate-eye. The hazard is **velocity-buffer effects**, and severity depends on the engine and content. So **measure, don't assume**; presets 8 and 9 are that measurement.
- **STR-015 / FAIL-STR-053 / FAIL-STR-054** `[PLAYBOOK]`
  - Bank **both** halves per eye: matrices *and* history textures.
  - If ghosting survives a matrix-only split, the texture still holds the other eye.
  - Honour the engine's own reset (no restore on a cut).
  - Re-check the bank's size and format on every use, or a render-size change (our Ctrl+Alt+F2) blits garbage.
  - GoTVR's taa:: bank does all four (camera cut flag +0x7D8, sameShape). Preset 8 = matrices + texture, preset 9 = + this eye's velocity.
  - In alternate-eye (0.9.9) the private velocity (bit 4) ghosted, because AA_Velocity reprojects the previous frame's depth from a ring that holds the other eye. In same-frame the right eye's "previous depth" is the left eye of the same tick, so expect the same weakness. That's why the test runs 8 before 9.
- **ch14, Witcher 3 VR's TAAU** `[PLAYBOOK]`: *"exact per-eye REDengine temporal-camera history"*, keeping the native camera / object / skinning / foliage / cloth motion field, in both alternate-eye and strict-stereo. It falls back to the slower path whenever eye or pair authority is unknown. The per-eye route is the shipping shape in the closest comparable.
- **ch14, auto-exposure; FAIL-STR-056** `[PLAYBOOK]`
  - Adaptation is temporal *and* global. If it advances per render, or meters per eye, the eyes differ in brightness or pump.
  - Rule: one shared value for both eyes.
  - **A candidate for the same-frame-only light flicker**, not yet checked: does the game's exposure adaptation advance in the right eye's render? Its dt is frozen there, but a per-render fixed step wouldn't be.
  - Test: close one eye, then the other, and compare brightness. The page capture would also show the exposure state changing during R.
- **ch17, Synchronized Sequential** `[PLAYBOOK]`: Cyberpunk's fallback freezes simulation between the two eye frames, so both eyes come from **one sim tick**. *"That is a different thing from AFR."* This is what our same-frame is, and the playbook names it as the cheaper route to the real requirement (no alternate-eye ghosting). Its temporal passes still need per-eye history.

## 9. Results of the first page capture (hdiff, 2026-10-26, 0.22.10)

The user walked the same line in both modes in one session, so the heap addresses match. SF changed 12,085 pages and AER 11,867, with 9,781 in common.

- **Rate of change.** Per page, the counts are almost the same in both modes. The right render changes about 2,700 pages in SF, as the right frame does in AER. On rate alone, nothing stands out as "advanced twice".
- **The HiZ readback.** A double buffer (two ~1.3 MB blocks behind the occlusion view +0x40, 0x1EDBDB0, from RV_OcclusionSetup's func 0x7E2BB0) is written once per render.
  - It alternates between slots: in SF, left writes B and right writes A; in AER, left writes A and right writes B.
  - **Ruled out at preset 7:** occlusion mode 3 hands nobody the occlusion view.
- **Right-render-only writes.** 464 heap pages are changed by the SF right render and never by AER in 3 pairs. The clearest are 44 pages (about 180 KB) behind the static 0x339BD38.
  - That static sits in the block used by 0x625000-0x634000: the grass / foliage culling and List2 light-tile code.
  - In AER, that buffer is written only during the left frame. In SF, only during the right render.
  - Candidate for the light flicker. Not proven.
- **Light tiles.** List2_Build 0x6319C0 is a round-robin light-tile cache: +0x480 = (+0x480 + 1) % +0xF8 per run. Two renders per tick means each eye refreshes different tiles, with its own camera, into one shared cache. It is the same rate as AER, though, so the capture can't tell it apart.
- **What a page hash can't do.** It can't tell "written again with the same meaning" from "advanced". Many statics share a page. VR's two cameras make right-render changes legitimate.
- **Next capture:**
  - flat Z0 with identical cameras (BN-SFX-001's control: our 0.21.9 flat Z0 test already showed the pop-in with identical cameras);
  - word level: which words the second render changes from the first render's end;
  - the playbook's ch17 rule: count the mutation, not the hook.

## 10. The identical-eyes value capture and the proxy-set fade (2026-10-26, 0.22.13 capture)

- **Setup:** both eyes on the left camera (playbook BN-SFX-001's control). The right render still ends with different proxy-set results: 1607 vs 1627 visible sets, and 50,154 vs 53,620 temp-fade instances. The second render kills fades, and it is not a per-eye decision. The user also confirms the swap is the same in each eye.
- **The fade (0x785240):**
  - A set leaving the selection stays drawn (fading) for (X + 125) / X frames after its last-visible frame, with X = clamp(round(dt x 126), 1, 8) set each render by 0x7879F0.
  - If the view camera's cut byte +0x7DC is set, the window is skipped: an instant pop, written into state both eyes share.
- **Candidate source of the cut in the right render:** the prep's frozen-branch camera-director calls can reach Cam_SetCut. 0.22.14 measures it per eye (LODCUT/s) and clears a right-only cut (stereo_sf_lod_cut_fix).
- **Playbook:**
  - ch14 § per-view-decisions: rivalry is ruled out by the user's per-eye check.
  - § per-eye-history-bank: "advances twice" / replay the baseline.
  - ch17: count the mutation.
  - The fix keeps one cut decision per frame, owned by the left render (the § shadow-cascade "authority" rule applied to the cut flag).

## 11. Found: the per-object fade stamp (0.22.17)

- **The ablation:** 0.22.16's experiment 2 (the right render does no proxy-set work) left the pops in the left eye. That ruled the proxy sets out as the popping trees.
- **The function:** the per-view visibility job's per-object fade, 0xAFFD20. Each object has a state word: frame stamp (24 bits) plus fade (8 bits). The fade only continues when stamp + 1 == the frame id; otherwise it snaps to its end.
- **Why same-frame breaks it:** the second render of the same frame always fails that test and snaps every fade, and the snapped value is shared state. No crossfade ever plays, in both eyes.
- **The fix:** the right render evaluates as a continuation (the stamp set to the frame before) and restores the left render's committed word. Playbook ch14 #per-eye-history-bank: "replay the baseline for eye two, restore eye one's committed result".
- **Lesson for the playbook:** a "seen last frame?" test keyed on frame-id adjacency is an implicit history check. Run twice per frame, it does not merely advance state twice, it resets it every frame. Look for `(stamp + 1) != frame` patterns, not only for frame-parity buffers.

## Sources
- [FTemporalLODState (Unreal API)](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FTemporalLODState)
- [Unity: Make LOD transitions smooth](https://docs.unity.com/en-us/engine/7000.0/manual/analysis/graphics-performance-profiling/lod/lod-group/lod-transitions-lod-group)
- [NVIDIA: Implementing Stochastic LOD with DXR](https://developer.nvidia.com/blog/implementing-stochastic-lod-with-microsoft-dxr)
- [UEVR README (rendering methods)](https://github.com/praydog/UEVR)
- [UEVR issue #349: GI flicker / one-eye lighting](https://github.com/praydog/UEVR/issues/349)
- [Unreal forum: Eyes sometimes show different LODs in VR](https://forums.unrealengine.com/t/389839)
- Playbook: docs/19-d3d12-and-performance.md (#dlss-in-vr, D3D12 go/no-go), docs/glossary.md (UAV side effect)
- [GDC 2021: Zen of Streaming: Building and Loading Ghost of Tsushima](https://gdcvault.com/play/1027205/Zen-of-Streaming-Building-and) (PDF mirror blocked from here, not read)
- Playbook: docs/14-render-pass-hazard-atlas.md, docs/17-teardown-fc2vr-native-stereo.md, bottlenecks.yml (BN-SFX-001), docs/pattern-catalog.md (CAM-002, STR-013), docs/source-owned-route.md (SRC-03)
- Our notes: docs/SAME_FRAME_OTHER_MODS.md (God of War mod: skin palettes, F-011 bank)


## 12. Left-eye light flicker under same-frame: static research (0.22.24)

User, same-frame with the TAA only: *"lighting flickering in the left eye, especially with distant lights from fires"*, plus black flicker. Not with DLSS, not in alternate-eye. Static research, no game-side change yet. STATIC = seen in the code; INFERENCE = reasoning on top of it.

1. **Buffers picked by `frame & 1` and rewritten in place by the right render** (the only class found that can hit the LEFT eye alone, and it fits black flashes):
   - Spot / tile shadow records `0x1433B3310` / `0x1433B3330`, 2 slots x 256 x 64 bytes, CPU-mapped (`0x653850`; `Buf_Create 0x7E25B0(.., 0x40, 0x100, 0x40, 4, 0x27)`). `FrameEnd 0x643D80` (secondHalf step 45) memcpys them into `slot (frame & 1)`; the lighting constants `0x64D150` (from the lighting pass `0x63C130`) read them (STATIC). Harmless if both eyes write identical bytes (world-anchored).
   - The AA object's instance streams (`0x143376280 + 0x1D4B0`, 12 x 2 slots): reset by `0x6177E0` from `Sched_FrameBegin 0x4D80B0` (the right render's step 0) and refilled by `0xAACED0` (shadow-manager callers) (STATIC). Content not identified.
   - Under variant N both renders share the frame id, so the right render's CPU writes go into the slot the left eye's GPU work may still be reading (0.22.2's sync waited 7-8 ms a pair) (INFERENCE).
   - **Cheap test:** stereo_sf_gpu_sync = 1 (0.22.24). If the flicker goes, build the fix: the right render gets its own third slot - a mod-owned buffer / stream set swapped into the slot pointers before step 0 and back after step 55.
   - Caveat: 0.22.2's z1c found the sync made "no visible change" to the lighting bug it was tested for.
2. **Lighting / volumetric temporal pass `0x63C130`** (blend 0.95): its history swaps every render, and the noise phase `(frame % 233) * 0.618` is the same for both renders. Expected effect: crawling local-light / fog shimmer in both eyes, not left-only (INFERENCE). Fix if needed: a per-eye bank as pass 25, or an offset noise phase for the right render.
3. **World sim `0x141805EC0` (`0xAB9B50`)**, current = `frame & 1` / previous = `(frame - 1) & 1`: may affect fire / smoke effects (INFERENCE).
4. **Light instance budget** (`0x1434873D0 + 0x2128..0x2134`): low.

Ruled out:
- exposure (dt-scaled, dt ~ 0 in the right render);
- `List2_Build` (terrain clipmap);
- the light gather half selector (per render);
- per-light distance fade (stateless);
- lifetime fades (time-based);
- tiled light lists (fresh allocations);
- ocean;
- the lens-flare occlusion;
- profiler markers.

Side note (INFERENCE): `0xB004D0` also writes `(frame | fade 0x7E)` inline (~`0xB01209`) without `0xAFFD20`, which hFade does not cover.
