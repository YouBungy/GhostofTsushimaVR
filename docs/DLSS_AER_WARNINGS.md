# DLSS_STEREO_PLAN.md applied to AER (alternate-eye: left eye on even ticks, right eye a frozen copy on odd ticks) - what holds, what changes

Written 2026-10-30 by the second Claude thread. Companion to `docs/DLSS_STEREO_PLAN.md`; same sources. AER facts used `[CODE]`: the right tick is a
frozen copy of the simulation (`hClock` dt -> 1e-4), both eyes of a pair are one moment, each eye's DLSS history is 2 ticks = 1 sim step old, the
engine's "previous camera" at the right tick is this pair's left camera, `mvWanted()` (the AFW object-motion fix) requires `g_afw` so it never runs in AER.

## Verdict per item

| Plan item | In AER | Note |
|---|---|---|
| 3.1 per-eye camera motion for object pixels | **WORKS - and AER is the worst case it fixes** | At the right tick the engine's previous camera is the left camera of the same pair: object pixels' camera term = the IPD shift at zero time, while the right eye's history is one sim step back. Route A (this eye's previous camera into the G-buffer velocity constants) or route B (`dlss_eye_chain 1`) both apply unchanged. |
| 3.2 jitter `pairs 2` (per-eye phase counter, game's table), phases from quality, re-measure on recreate | **WORKS** | In AER both eyes of a pair are one moment, so `pairs 1` (one Halton phase per pair, 0.19.50) is also valid; `pairs 2` is fine because each eye's sequence is complete on its own. The 4-of-8-rows defect of `pairs 0` is an AER defect exactly as in AFW. |
| 3.3 summed object motion (x2 / intermediate-frame sum), 10 m range, median gate | **DO NOT APPLY THE x2 / SUM IN AER** - see W1 | In AER the left eye's object motion already spans one sim step = its history span (correct). The right eye's depends on the frozen tick (W1). `mvWanted()` already excludes AER; keep it that way. The gate / convention / ring-entry fixes are harmless and useful if the mvfix *measurement* is ever run in AER. |
| 3.4 exposure (decode flags, one exposure for both eyes, per-eye luma line) | **WORKS** | No half-rate blink in AER (the pair is shown together), but a per-eye exposure difference is a stereo luminance mismatch - still worth equalising. The frozen tick's exposure pass repeats the left tick's value, so with the game's texture both eyes already agree. |
| 3.5 resets on basis toggles, 30/90-frame warm-ups, history-interval WARN | **WORKS** | The WARN's expected interval in AER = exactly 2 ticks, same eye; a pair that the game drops or doubles (a hitch) shows up at once. `g_afw` in `md` matters here: toggling AFW <-> AER changes the right eye's history from frozen-copy to simulated - reset both. |
| 3.6 drop the private velocity run + swap under the chain, one depth copy, delete Streamline hooks | **WORKS with one condition** - see W2 | Only once 3.1 (A or B) is on; with the chain off the private run is what gives static pixels the right 2-tick camera motion in AER. |
| 3.7 same-frame notes | n/a | - |
| 3.8 publish `mv - cam` to the host | **Not needed in AER** | The host shows AER pairs natively (no warp); harmless if published. |
| 3.9 render_size vs recommended, presets, no DLSS sharpening | **WORKS** | AER evaluates once per tick (two per pair) - the same DLSS cost per tick as AFW. |
| `InFrameTimeDeltaInMsec` = 2 ticks per eye | **WORKS** | Wall time between an eye's evaluates is 2 ticks in AER as in AFW. |

## Warnings

- **W1 - the right eye's object motion in AER is unmeasured, and the fix is mode-specific.** If the frozen tick rebuilds the skin palette with the
  unchanged pose, the right eye's object MVs are **zero**: a swung katana / walking hands have a correct camera term (after 3.1) but no object term,
  while the right eye's history is one sim step back -> a trail on moving objects **in the right eye only** (the classic "objects in one eye only").
  If the palette is reused from the left tick, the right eye's object term equals the left's and is correct. **Measure first** (plan §4.1: head still,
  one swing, the `Insert` velocity capture on an odd tick). If zero: the right eye needs the **left tick's** object term, not x2 - either keep the
  frozen tick's "previous palette" as the left tick's previous (so the engine writes the same one-step object motion again), or have `mvfix`
  add `(mv - cam)` from the previous (left) tick reprojected - a one-step term, never doubled. Applying the AFW x2 in AER would double the left eye's
  already-correct span.
- **W2 - do not remove the private velocity run / swap before 3.1 is on.** In AER with `dlss_eye_chain 0` the engine's velocity pass gives static
  pixels the left camera's motion for the right eye; the private run is the only thing making them right. Gate the removal on `chainOn || routeA`.
- **W3 - the chain (route B) in AER also feeds culling and the cross-eye temporal passes** - the v80 "objects in one eye only, more jitter" was in
  alternate-eye with the chain on. Route B needs the SSR / AO / previous-depth banks per eye (as pass 25 and fog) or those passes see a camera two
  ticks back and cull / reproject wrongly in one eye. Route A avoids this (it changes only the velocity constants).
- **W4 - SSR history is shared in AER too.** The frozen right tick runs the screen-space reflection pass with the single SSR history built from the
  left tick -> reflections ghost / shimmer between the eyes (the owner's "reflections glitch" is not AFW-only). Per-eye SSR history (the pass-25
  pattern) or `fp_ssr_off` in combat. Same for bloom if it is temporal.
- **W5 - pairing modes and the frozen tick:** `jit::project()` writes the table row at the game thread's projection and `beforeUpscale()` at the pass;
  in the frozen tick the camera's projection is rebuilt from the frozen state - confirm `t_camTSlot43` still runs twice there (unjittered + jittered)
  so `dlss_jitter_unjit` keeps the MV source unjittered on odd ticks too (`DLSSJIT/s unjit count` should be ticks/s, not ticks/2).
- **W6 - resets:** the game's own `Reset` (`cam+0x7D8`) set on a left tick is forwarded to the right feature by `resetPend`; a cut that lands on the
  frozen tick only is forwarded the other way - fine. But a mode switch cut (`g_flatCut = 2`) is consumed by the two slot-43 calls of ONE tick, so in
  AER only one eye's engine passes see the cut (plan §3.5 fix: count `Cam_TemporalUpdate` entries).
- **W7 - the pair's rate:** AER renders a pair in two ticks; at the owner's ~58 ticks/s that is ~29 pairs/s to a 90 Hz headset with the runtime's
  rotation-only timewarp between pairs. None of the DLSS work changes that; `xr_display_hz 72` + a smaller `render_size` (AFW_REVIEW_0_22_72 §1) apply
  to AER as well.

## For the owner - paste to the main thread
> Read `docs/DLSS_AER_WARNINGS.md` with `DLSS_STEREO_PLAN.md`: §3.1, 3.2, 3.4, 3.5, 3.9 apply to AER unchanged (3.1 fixes AER's worst case).
> Do NOT apply 3.3's x2 / summed object motion in AER (the left eye's span is already right); first measure the frozen right tick's object MVs
> (plan §4.1) - if zero, give the right eye the left tick's one-step object term, never doubled. Keep the private velocity run until 3.1 is on.
> Route B (chain) in AER needs per-eye SSR/AO banks or v80 returns; route A does not. SSR history is shared in AER too.
