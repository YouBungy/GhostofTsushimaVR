# Review of main `b398f1a` (0.22.91 - 0.22.95): bugs and risks found, system-by-system notes, and how to make the safety checks fast

Written 2026-11-01 by the second Claude thread. Read: the full diff `d47d518..b398f1a` (gotvr.cpp +549 incl. `bmod`, `thrr` tools, the profiler;
throw.h the hip quick list; vrinput.h the hip selection / kind plumbing; host.cpp + gotvr_shared.h `gvWuiPick`), BUGLOG 0.22.91-0.22.95,
TEST_LIST_0_22_95, `readable()` (gotvr.cpp L140-170) and its callers, `inImage` (L14301), `cbt::rdF3 / alive / clsOf` (L5629-5660), the profiler
(`prof`, L11360+). Nothing here was run in the game; every item names the line and the test that confirms it.

## 0. Verdict
The five builds are good work: the bombs' real models through the game's own instantiate (the kunai's method generalised), the hip quick list
with a mutation-proven test, the layer budget that keeps the game's UI ahead of the mod's indicators, and - the most valuable find of the week -
the **`readable()` cost measured with a real profiler** (14-30 % of the game thread). Two things need fixing before the next headset session
(§1.1, §1.2), four should be fixed soon (§1.3-1.6), the rest are notes. §3 is the safety-check speed-up the main thread raised: it is worth more
frames than any render-side work left on the table.

## 1. Bugs and risks, ranked

### 1.1 (fix first) `bmod`: the copied prop keeps our extra reference across a load - a dangling entity on fast travel / reload
`bmod::make` does `InterlockedIncrement(e + 8)` after the start and never releases it; `prefetch` on `hero != heroWas` sets `ent[k] = nullptr` and
nothing else. So at every load the game tears Jin's tree down with two of his children holding a refcount we own: either the game asserts /
leaks them (the free-list incident of 0.22.84 was exactly a dead entity touched later), or it frees them anyway and `ent[]` is already null (fine) -
but `heroWas` is a raw pointer compare: if the new hero lands at the same address (allocator reuse after a quick reload) `entOk` reads a
**freed** entity through `meshOk` (`readable` says yes: heap pages stay committed) and `hideAll` / `show` call Ent_Hide / Tpl_SetXform on it.
Fix: (a) keep the entities by the game's **weak handles** (`0x842330 / 0x842420`, as the kunai work does), test liveness through them, never
through `readable + vtable`; (b) on hero change, if the old entity is still live and its parent is the old hero, Ent_Hide it and **drop our
reference** (InterlockedDecrement, or the game's release the kunai path uses) before forgetting it; (c) do not take the extra reference at all if
the start already parents it to Jin (the kunai's SetEntityAsset gadget lives without one). Test: fast travel 5 x with a bomb model made (hidden
and shown), then a reload from the menu; TEST_LIST 2 "after a fast travel / reload" covers the symptom but not the leak - add `BOMB MODEL: hero
changed, N copies released` to the log.

### 1.2 (fix first) `bmod::scanThread` reads model templates through a pointer taken from a page copy, then `make` trusts it seconds later
The scan stores `t = *(u8 **)(buf + o + 0x28)` (the template pointer of a model it found in a *copy* of a page) and `make` runs on the game thread
when the scan is done - up to seconds later, or after a hero change if `CreateThread` failed (`scanState = 2` with **stale** `scanTpl[]` from the
previous load: L12395 `else scanState = 2`). `make` checks `readable(t + 0x198)` and the template id at `t + 0x18`: a freed-and-reused page with the
same id is unlikely but the stale-on-failure path is real. Fix: on `CreateThread` failure set `scanState = 0` and clear `scanTpl[]`; in `make`, also
require the template's vtable / a second invariant (the id at +0x18 and the model data pointer at +0x190 or +0x198 non-null **and** the found model
entity itself still alive with `+0x28 == t`). Also: the scan skips regions >= 1 GB (`n < 1024 << 20`) and only `MEM_PRIVATE PAGE_READWRITE` - on a PC
where the game's arena is one big region the props are never found (fails closed, but silently: log the skipped-region count once).

### 1.3 Two gadgets at once (one from the hip, one from the pouch): only one model is driven
vrinput.h L286: `gwHeldKind = kindOf(gh)` for the **first** hand holding `GADGET`; `gwr::heldTick` drives one model per `gwHeldKind`. Right hand a
hip sticky bomb + left hand a pouch black powder bomb: one of the two hands shows nothing (and the arc / throw kind is `kindOf(to.arcHand)` - correct
there). Either refuse the second take while a gadget is held (simplest; the katana rule already exists for the hands) or make `gwHeldKind` per hand.
Test: take from the hip, then from the pouch with the other hand; the log says which model is shown.

### 1.4 The bomb model stays at its last transform when the holding hand loses tracking
gotvr.cpp L12437: `if (be && thrk::xfOk && swd::gripOk[hd]) { ... show ...; return; }` - with `gripOk` false the code falls through to the slot path
(slot < 0 -> `nModelNone++`), and `hideAll(kind)` has excluded this kind: the model is left drawn where it was. Hide it when `!gripOk[hd]` (the
kunai's `kmodelStep` hides on a lost controller because `in.valid` cancels the hold; the bombs should match).

### 1.5 `readable()`-then-dereference across threads in `cbt::rdF3 / alive / clsOf` from `wui::publish`
`wui::publish` runs at the UI publish (the render path) and reads `cbt::reg[i]` (written on the game thread) through `cbt::alive` / `rdF3`, which
`readable()` then dereference directly. An enemy freed between the check and the read faults (0.21.4 was this pattern in `wui::tick`, fixed with
ReadProcessMemory copies there - not in `cbt::`). Low rate, but a crash. Fix with §3's `safe_copy`, or copy the 48 roots once per tick on the game
thread into a `wui`-side array the publish reads.

### 1.6 `inImage()` is an uncached VirtualQuery per call
L14301: `inImage` queries Windows every call; `wscan::clsName` calls it per class-name lookup (the census, the icon anchor logs, `objClass` paths).
The image never unmaps: replace with `p >= g_base && p < g_base + imageSize()` (the size is already read for the profiler). Free speed.

### 1.7 Notes (no action needed now)
- `logf` (L118): the `fmt[0..3] == "THRR"` test reads past the terminator for a literal shorter than 4 bytes ("T", "TH", "THR"); harmless in practice.
- `gvWuiPick`: with `avail == 0` every element is cut; with `k <= avail` nothing is - correct; farthest-first uses squared distance - fine.
- `thr::step`: a hip **kunai** held counts as `hq` (src 0), so X / Y while holding a kunai switches the held kind to a bomb - as designed (test
  quickhip). The kunai model hides through `kmodelStep` (heldR false) - correct.
- `prefetch`'s 3 s settle uses `thrAllowed` (VR play only); the `now_` path from `ensure` scans at once in flat research too - fine.
- The scale write at entity `+0x100` (4 floats to 1.0) is validated by range only (0.05-20); it is right for these two props, keep it per-id (the
  INI already lists the ids) rather than for any template.
- `prof` (research): suspends every thread in turn and walks stacks with `RtlLookupFunctionEntry` from the profiler thread. A suspended thread holding
  the loader lock or the dynamic-function-table lock deadlocks the profiler (and with it anything waiting on it). It is behind `debug_throw_research`;
  keep it there, and give `prof` a watchdog (a second thread that resumes everything if a sample takes > 50 ms).
- `thrr::tick` in VR (0.22.93) is gated on `g_thrRes` - good; the research hooks still need flat. The 2.5 s heavy-logging window per RB in research
  mode is documented in the BUGLOG; it is not in the test list - add the warning there so an owner session never runs research mode by accident.

## 2. System notes (what is right, what to watch in the headset)
- **Hip quick list (0.22.92):** the design matches the owner's words; `qkSel` follows the game's quick-fire when nothing from the hip is held and the
  cycle writes the quick-fire at the throw - so the game's R1 outside VR hands agrees with the hip. Watch: the hip's `ti.kunai != 0` puts the kunai in
  the list when the stock is **unknown** (-1); if the kunai is not unlocked the hip offers an empty hand with a tick. Read `thrKStock` before offering.
- **Bomb models (0.22.94-95):** right method (the game's instantiate + start, a child of Jin, hidden until held), right scale fix, right prefetch.
  The 1.4 s background scan reads ~1.3 M resident pages with ReadProcessMemory - ~5 GB of copying per load on the lowest-priority thread; fine on a
  desktop, but it competes for memory bandwidth with the game during the settle. Cheaper: the props are *Jin's* - walk Jin's child tree and the
  gear preview tree's root (the 0.22.94 note says the root has no parent, so keep a heap scan only as the fallback), or remember the **offset of the
  template inside its allocation page pattern**... no: the clean route is to find the gear page's prop *list* once (a static pointer in the module's
  .data that reaches the preview set - `tfind` on the template address gives its referrers) and read the two templates from it in microseconds.
- **Layer budget (0.18.19):** correct and cheap. Watch the host log's `left out for want of layers` in a fight with the bow up: if it is often > 0 on
  the Quest 3's 16, the next step is drawing the far bars into one shared "world sheet" quad... not yet; first see the number.
- **Icons (0.22.91-91b):** edge clamp + HUD cut right; the objective fallback stays off until `WORLD UI ICON WP` names the field - the map pin was
  not reachable from the virtual pad; in the headset, stand with an objective on screen for 20 s and send the log.
- **Research tooling:** `rsweep` is rightly refused until a real gadget removal exists (0.22.91b); `gasset` refuses slot 29 and a second extra - good.
- **TEST_LIST_0_22_95:** complete for the new work; add: the two-gadget case (§1.3), a lost-tracking hold (§1.4), five fast travels with a bomb
  model made (§1.1), and "send `prof` off" (research must be off for the owner's session).

## 3. The safety checks: where the time goes, and three ways to get it back
**What is measured (0.22.95 profiler, simulator):** `readable()` 14-17 % of the game thread with nothing wrong, 30 % after the first scan made
VirtualQuery slower. The `PERF/5s` line in today's flat log: ~2 000 kernel queries + 230-290 k cache hits per 5 s (flat, standing); 0.22.28 measured
**~4.4 M checks a second** in same-frame VR play across the worker threads. The kernel part is small (400 VirtualQuery/s x ~1.5 us = 0.6 ms/s);
the cost is the **cache path at 4 M+ calls/s** (GetTickCount64 + the last-region test + up to a 32-entry scan on a first miss: ~25-40 ns each =
100-160 ms/s = the 14-17 % measured). Every `rd<T>`, `clsOf`, `alive`, `rdF3`, `fp::` joint read and `wui::note` field read is one of these, and
most of them check the same object many times a tick. There are 734 `readable(` sites in gotvr.cpp.

### 3.1 Tier 1 (an hour): make the hot path cheaper without changing its answers
- A per-tick epoch instead of `GetTickCount64()` per call: `g_memEpoch` written once per game tick (and once per host frame on the render thread);
  the 50 ms / 1 s TTLs become tick counts. Saves the call and a 64-bit compare per check.
- `inImage` as a range test (§1.6); module-image addresses skip the cache entirely (`p` within `[g_base, g_base + imageSize)` -> true).
- The 32-entry per-thread cache: keep the "last hit first" path, then a 4-entry MRU before the full scan; most threads touch 2-3 regions per tick.
Expected: 2 x on the cache path (14 % -> 7 %). Same answers, so no new test beyond the existing `perf_fast_memcheck` A/B.

### 3.2 Tier 2 (ongoing, by the profiler's top call sites): check once per object per tick, not per field
Introduce `struct Span { const u8 *b; size_t n; bool ok; }` with `Span guard(const void *p, size_t n)` (one `readable`) and `template <class T> T
Span::at(size_t off)` (a bounds compare, no query). Convert the hot loops: `cbt::` (per enemy: one guard of 0x2000 bytes per tick -> `alive`, `rdF3`,
`hostile`, `clsOf` read from it), `fp::` palette and joint reads (one guard of `(cnt + 1) * 64`), `wui::note` (one guard of 0x190), `thrk` / `gwr`
(one guard per held entity per tick). The profiler already names the top exclusive callers of `readable` - take them in order; each conversion is
local and the per-tick count in `PERF/5s` shows the drop. Expected: the 4 M/s becomes ~200 k/s (a check per object per tick, ~50 objects x 60 ticks
x a few systems).

### 3.3 Tier 3 (a day, the real fix): fault-tolerant reads with no check at all - a vectored exception handler under MinGW
The build is `x86_64-w64-mingw32-g++` (no `__try`). The MinGW way is the classic one: `AddVectoredExceptionHandler(1, h)` plus one small
assembly stub `safe_copy(dst, src, n) -> bool` whose body is a `rep movsb` between two labels; the handler, on `EXCEPTION_ACCESS_VIOLATION` with
`Rip` inside `[safe_copy_begin, safe_copy_end)`, sets `Rip = safe_copy_fail` (which returns false) and `EXCEPTION_CONTINUE_EXECUTION`; every other
exception returns `EXCEPTION_CONTINUE_SEARCH` untouched (the game's own handler sees it as before). Then `rd<T>` is `safe_copy(&v, p, sizeof T)`:
a 2-10 ns memcpy on the normal path, **no VirtualQuery ever**, and - unlike today - no TOCTOU: a page that goes away *during* the copy is caught too
(0.21.4's crash is impossible by construction). Rules that keep it safe: (1) reads only, never writes (a write through a stale-but-committed page is
not a fault and is not helped by this); (2) the handler must be registered **first** (`CALL_FIRST = 1`) so a debugger-style handler in the game or
Steam overlay does not swallow the fault; (3) the stub must be in our module, position-fixed, with no stack frame (so `Rip` rewrite needs no unwind);
(4) guard pages (`PAGE_GUARD`) fault once and are then normal - the handler must treat `STATUS_GUARD_PAGE_VIOLATION` as a fail too, or a stack
guard page of another thread could be consumed - only inside our stub's RIP range, so that cannot happen for other code; (5) keep `readable()`
for the few places that need a *size* answer (the region end) - the scan, `edump`, the censuses. Switch: `perf_fast_memcheck 2`; self-test at
start: 10 000 reads of a known-bad address (an unmapped page from `VirtualAlloc` reserve) return false and the process lives, 10 000 good ones agree
with VirtualQuery. Expected: the remaining `readable` share ~0; the game thread gets its 7-15 % back (that is 4-8 ms of the 58 ms same-frame pair).
References: this is how Cheat Engine's `ReadProcessMemory`-free reads, many MinGW-built game mods and the Wine `__try` emulation do it; VEH is
documented in Microsoft's "Vectored Exception Handling" and the stub-RIP-rewrite pattern in the "structured exception handling without SEH" notes
for GCC/MinGW. Not for the host (MSVC-free too, but it never reads foreign memory).

### 3.4 What NOT to do
Do not drop the checks (the mod's own history says why), do not widen TTLs (0.18.63's 50 ms is the heap's safety), and do not cache by page in a
global table (the game's heap gives pages back; a global stale "ok" is the crash the per-thread TTL prevents). Tier 3 removes the checks' *cost*,
not their *function*.

## 4. Order
1. §1.1 + §1.2 + §1.4 (half a day, before the headset session), with the TEST_LIST additions in §2.
2. §3.1 + §1.6 (an hour; measurable in `PERF/5s` and the profiler at once).
3. §3.2 on the profiler's top five sites (a session), then §3.3 behind `perf_fast_memcheck 2` (a day) - run the simulator A/B (`prof` base vs new)
   and read `PERF/5s`; the target is the game thread's busy time per pair, not the share.
4. §1.3, §1.5 (with §3.3, §1.5 falls out), the bomb-template static route.

## 5. For the owner - paste to the main thread
> Read `docs/REVIEW_0_22_95.md`. Before the headset session: (1) `bmod` keeps an extra refcount on the two copied props and forgets them on a
> hero change by raw pointer compare - a dangling / leaked entity on fast travel or reload: hold them by the game's weak handles (0x842330 /
> 0x842420), release our reference (or do not take one) and Ent_Hide on hero change; (2) `scanThread`'s template pointer is trusted seconds later
> and `CreateThread` failure leaves stale `scanTpl[]` with `scanState = 2` - clear it, and require the found model entity still alive with
> `+0x28 == t` in `make`; (3) hide the bomb model when the holding hand loses tracking (it stays at its last transform today). Soon: one model per
> `gwHeldKind` drives one hand - refuse a second gadget take while one is held, or make the kind per hand; `inImage` is an uncached VirtualQuery per
> call - a range test; `cbt::rdF3 / alive` from `wui::publish` deref after `readable` across threads (0.21.4's pattern). Safety checks: the cost is
> the cache path at ~4 M calls/s, not the kernel - Tier 1 a per-tick epoch instead of GetTickCount64 and a module-range fast path (2 x); Tier 2 a
> `Span` guard per object per tick in cbt / fp / wui / thrk (20 x fewer calls); Tier 3 a vectored exception handler with a `safe_copy` stub (MinGW's
> `__try`): `rd<T>` becomes a plain memcpy, no VirtualQuery, and no check-then-deref race - behind `perf_fast_memcheck 2` with a start-up
> self-test. Add to TEST_LIST: two gadgets at once, a lost-tracking hold, five fast travels with a bomb model made, research off.
