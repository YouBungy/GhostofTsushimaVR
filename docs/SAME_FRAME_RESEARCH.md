# Same-frame stereo - research (2026-10-26)

**Revert point:** git tag `pre-same-frame` (commit 8fa0648, GoTVR 0.20.1, alternate-eye). If same-frame stereo is given up,
`git checkout pre-same-frame` (or reset main to it) restores the last alternate-eye version.

## Findings (static RE + earlier xr=3 history; [C] code, [L] live logs, [I] inference)
- **The world render is a function [C]:** RV_Post 0x9B5180 (two direct call sites, 0x59FC8F menu / 0x5A010E gameplay) walks a 69-entry pass
  table (0x141210930) and submits a job graph (0x4D7EB0). It was called twice per frame under xr=3 for minutes once BUG-11/13/14 were fixed [L].
- **No usable second view exists [L+C]:** besides the main view only shadow-cascade views (0x653D50) and one clipmap-like list2 view; photo mode
  renders one tile per frame; reflections are SSR only.
- **Globally slotted state [C]:** CAM-A 0x141EDBCC0 (216 references), the AA object 0x143376280, the RT registry 0x141CC13B0 (ping-pong by
  parity), view constants / light lists 0x1434A26F0, the scheduler pass-context pool 0x141A0AB50, frame / upload allocators, HiZ slots,
  upscaler slots, the NGX feature, cascade managers; parity 0x14148A3F8 (~107 refs); the frame id 0x1419F1A50 (120 refs).
- **Same-frame does not by itself give each eye its own temporal state [C/I-high]:** every history is globally slotted - per-eye banking stays
  in every route (the GoW mod banks too).

## Routes (ranked)
1. **Render half twice per GameTick, the engine's own frame tail between the eyes (GoW "BetweenEyes")** - ~55 %, 4-6 weeks estimated.
2. Stay alternate-eye and bank more - lowest risk; every bank carries over to 1.
3. Second RV_Post in one frame (the old xr=3) - BUG-18 tint / F1 double image open; ~35 %.
4. Registering a second engine view - only gather / shadow views exist; reduces to 3.
5. Replaying the draw stream - rejected.

## Performance
CPU-bound: a pair ~1.4x today's pair rate (render half ~2.9 ms of an 8.2 ms tick). GPU-bound: about the same as today. DLSS per eye per frame
fits (two features, one jitter phase per tick).

## First experiment - Gate Z0 (zero-delta double render half)
Hook Parity_577820 (one caller, 0x4C527C); after it returns run the render half + frame tail again with the SAME camera, then Parity again;
variants with / without the frame counter incremented. Pass = no stall in 10 min, no tint (brightness meter A/B), cost about one render half.
