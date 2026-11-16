# Does main `458dfe5` (0.22.96 - 0.22.99 / host 0.18.20) fix the video's three symptoms and the review's items? Checked against the code

Written 2026-11-02 by the second Claude thread. Read: BUGLOG 0.22.96-0.22.99 (both builds), xrafw.h L284 / L345 / L405 and afwmath.h L27-31 (the
constant blocks), gotvr.cpp L140-240 (the Tier 1 / Tier 3 memory checks, the VEH stub and its self-test), the 0.22.96 bmod / wui changes.

## 1. The video (VIDEO_20261101_2235_DIAGNOSIS.md)
| Symptom | Status | What fixed it / what is left |
|---|---|---|
| (2) the view jumping between viewpoints, the teal strip | **Fixed in host 0.18.20, and the cause is better than my diagnosis.** With the late warp on, one host frame records two warps and both copied their 80 constants into the same 512-byte block of the ring slot; the GPU ran the other eye's warp with the late warp's constants (the native eye's pose + the union frustum). So one of the three views was a wrong-constant warp - not a mis-registered late warp (my 2.2 read the 53 % identity as the late warp's own error; the identity proof checks the late warp alone and could not see this). Now three 256-aligned blocks per slot (`cbWarpOff(slot, self)` 0 / 1024, `cbDupOff` 512; `kCbSlot` 2048, the buffer 3 x 2048; test afwcb). The offsets check out: w + 512 <= d, d + 512 <= l, l + 512 <= the next slot. | The late-warp identity line should now read ~100 % in the headset with a still head - that is the acceptance test in the next host.log. |
| (1) the NPC at the right edge popping | **Very likely the same bug.** On the wrong-constant frames the right eye showed the LEFT viewpoint squeezed into its own frustum; an object at the right eye's far edge is beyond the left viewpoint's edge - gone on exactly those frames. The BUGLOG's phase correlation ("three views, an NPC in two of them only") matches. | My edge-hole reading (2.1: the union view and the moving-object fill rule) is not ruled out, only demoted: the one 20 s look after 0.18.20 decides - if an edge character still blinks at the image rate with the late warp on AND off, it is the union / fill rule and the 2.1 steps stand. |
| (3) the quick-fire popup | **Covered differently:** `throw_hide_hud 1` (0.22.99) hides the HUD panel, the game's pieces and the forearm HUD while a throwable is held and for 1.5 s after it leaves. The hip's selection write happens while held or at the throw, so the popup falls inside that window. | Not the fix I proposed (write at the throw only / cut the popup's rect): fine, the window is simpler. Watch for the popup at the window's end (the game's popup lasts ~2 s: if it outlives 1.5 s it reappears on the panel - raise the window to 2.5 s if seen). |

Also from 0.22.97-0.22.99, right and needed: the kunai's per-tick walk removed (4-12 ms a tick - it was the frame-rate half of the "flying" complaint),
the memory cache's 32-entry cliff (128 regions behind a 64 KB index), X / Y gated while anything is held, the stance Y hold, the pouch box with the
hip winning near the hip, `throw_aim_hold 0` (no aim pose / aim camera while a ghost weapon is held - this was ALSO moving the anchor between ticks,
the 0.22.99 first build's finding; with the real cause found, the anchor rebase is rightly off by default - keep it off, it adds a pose re-expression
per image for a problem that was the constant block).

## 2. The review (REVIEW_0_22_95.md)
| Item | Status |
|---|---|
| 1.1 bomb copies' refcount / dangling on hero change | **Done** (0.22.96): no extra reference; `ent[k]` registered in the copy's weak-handle list (H_Register 0x842330, cleared by the game when the copy goes); hidden + unregistered on hero change; signatures checked, fails closed. The right design. |
| 1.2 stale scan results | **Done**: results cleared per scan, a failed thread leaves the state idle (retried 5 s later), `make` requires the found prop still live with `+0x28 == t`. |
| 1.3 two gadgets at once | **Done** (one gadget at a time; a hip cycle does not turn a kunai into a gadget while the other hand holds one). |
| 1.4 hidden on lost tracking | **Done** (counted in BOMB MODEL/10s). |
| 1.5 `cbt::alive / rdF3` deref from the publish thread | **Done** (`wui::aliveC / rdF3C` copies; vtable and class function checked inside the image). |
| 1.6 `inImage` VirtualQuery per call | **Done** (module ranges remembered). |
| 3.1 Tier 1 | **Done, and one better:** the `__thread` cost (three `__emutls_get_address` calls per check - the real hot spot in the 0.22.95 profile, which I missed) replaced by one TLS-slot read; a 16 ms epoch instead of GetTickCount64; the image answers at once; 128-region cache. |
| 3.2 Tier 2 (per-object spans) | **Started** (`cbt::alive` one check instead of three); the rest (fp / wui / thrk spans) still open - take them by the new `VQ CENSUS/10s` call-site line. |
| 3.3 Tier 3 (VEH safe copy) | **Done, opt-in (`perf_fast_memcheck=2`)**, and the stub is right: reads 8 bytes only while n >= 8 (never past the requested span), the handler acts only for faults with RIP inside the stub, restores a touched guard page, counts the faults; the start-up self-test covers null / reserved / no-access / a copy running into one / a guard page read twice; falls back to mode 1 with the reason. One note: `rd<T>` in mode 2 copies then zeroes on a fault - callers that test `readable()` first and then `rd` still pay one byte-per-page probe plus the copy; once mode 2 is the default, drop the `readable()` in those pairs (the copy is the check). |

## 3. What the next headset log must show (the owner's INI as is)
- host.log: `late-warp identity` > 95 % with a still head; the `AFW/10s` "holes filled with its own last image" count much lower than 956-1268 per
  10 s; no `world-space UI ... left out` growth. gotvr.log: `AFWTIME4` with a kunai held near 0 ms; `PERF/5s` kernel queries back to ~2 000 per 5 s
  with the bombs made; `VQ CENSUS/10s` if `debug_vq_census` was on.
- The owner's 20 s looks: an edge character with the late warp on, then Ctrl+Alt+B off (now reachable without debug_hotkeys) - no popping either
  way closes symptom (1) for good; the popup at a hip cycle and 2 s after a throw.

## 4. For the owner - paste to the main thread
> Read `docs/VERIFY_0_22_99.md`. Host 0.18.20's constant-block fix is the real cause of the video's jumping AND, very likely, of the edge NPC
> popping (the wrong-constant frames showed the left viewpoint squeezed into the right frustum - the right-edge object is beyond it); the HUD-off
> window covers the quick-fire popup. All six review bugs and Tier 1 / Tier 3 of the safety checks are done and the code checks out (the VEH
> stub never reads past n, acts only inside its own RIP range, restores guard pages). Left: Tier 2 spans in fp / wui / thrk by the VQ CENSUS
> line; once mode 2 is default, drop `readable()` before `rd<T>` pairs; raise `throw_hide_hud`'s 1.5 s if the popup outlives it. Acceptance in
> the next headset log: late-warp identity > 95 % still-headed, the own-image hole fills far below ~1000 / 10 s, AFWTIME4 ~0 with a kunai held; the
> owner's 20 s look at an edge character with Ctrl+Alt+B on and off - if it still blinks both ways, the union view / moving-fill rule (diagnosis
> 2.1) is next.
