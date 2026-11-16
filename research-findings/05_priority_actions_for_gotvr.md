# Priority actions for GoTVR: synthesis across the four research topics (2026-10-23)

Compiled from files 01-04. Mapping to GoTVR's state comes from its README (v0.18.82), ROADMAP, COMBAT_FINDINGS and EXTRANEOUS_ROADMAP.
None of this has been tested in GoTVR. Sources and caveats are in the topic files.

## Do first (small effort, direct fit with open items)
| # | Action | Why now | Detail |
|---|---|---|---|
| 1 | Submit an OpenXR depth layer; enumerate `XR_FB_space_warp` on VDXR and SteamVR | ROADMAP lists "depth submission for Spacewarp" as open | 03 §2 |
| 2 | Frame-pacing audit (`xrWaitFrame` thread, late view location, `predictedDisplayTime` at submit) | logs show 57-58 pairs/s on a 72 Hz headset | 03 §3 |
| 3 | Ease-in/ease-out the swing lunge and the "step"; vignette + haptics for hit reactions, no camera push | lunge is a stick step today; owner TODO is a steady eye anchor on hits | 04 §1 |
| 4 | Snap turn default 22.5-30 degrees (never 45) | comfort default | 04 §2 |
| 5 | Surface red/blue glint as a haptic/audio cue in VR | the red/blue classifier already exists (0.18.80) | 01 idea 5 |
| 6 | Post-parry/stagger damage-bonus window | makes parry pay off mechanically | 01 idea 4 |
| 7 | Async logging, logging off by default, ini hot-reload | EXTRANEOUS_ROADMAP: "turn off all the logging" | 02 idea 6, 03 §7 |
| 8 | Bow auto-nock with a 500 ms grace period; cancel if released before min draw | archery is next gear | 04 §5 |

## Medium effort, high payoff
| # | Action | Targets | Detail |
|---|---|---|---|
| 9 | Per-eye DLSS via two Streamline viewport IDs, with a jitter sign/units/index audit and non-overlapping rects | "DLSS in VR" is a design-doc goal; earlier per-eye DLSS was "jittery" | 03 §1 |
| 10 | Stencil-mask arms/held items; mask SSAO/SSR/shadows by stencil | brings AO back near hands; grass-over-arm; allows a smaller near clip | 03 §6 (inference) |
| 11 | Feed the same edited previous-frame bone matrices to the motion-vector pass | see-through arm copy per eye (BUG-80 area) | 03 §6 (inference) |
| 12 | Per-state camera blend table (climb, ladder, ride, vault, drop) | traversal handoff to the game's animations | 02 idea 1 |
| 13 | Per-player swing-speed calibration + repeat-motion decay | anti-waggle; refines tip-speed damage scaling | 01 idea 1 |
| 14 | Direction-aware parry with latency lookahead | the fan katana project's main pain point was parry latency | 01 idea 2 |
| 15 | Kunai flick-release threshold scaled to arm length | kunai planned | 04 §7 |

## Larger / speculative
- Combined-frustum cull for both eyes and shared shadow generation (03 §4, engine-dependent).
- VRS Tier 2 foveation (reported incompatible with DLSS in Unreal, check first).
- Arm-fatigue model on the 2-charge swing budget (01 §5).
- Faking a lock-on point ahead along the VR heading (no source confirms it works; prototype separately) (02 idea 5).
- Additive upper-body flinch on non-damaging contact (01 idea 8; needs animation hooks).

## Nearest public relative worth reading in full
ERVR (Elden Ring native OpenXR mod, nexusmods.com/eldenring/mods/10711): fires the game's attack event from controller motion, scales
damage by blade-tip speed, spring-limits heavy weapons, hot-reloads its ini. Only its Nexus page was read, not source.

## Gaps nobody sourced (open questions for a follow-up chat)
- Horse riding in VR, standoff/duel design, bow-draw haptic numbers, kunai auto-lock numbers.
- Room-scale vs stick-drive reconciliation (GoTVR's "move the real character" goal).
- Whether VDXR exposes `XR_FB_space_warp` (test on the real setup).
- Hit-stop in VR; official Blade & Sorcery edge-alignment rules.
- Any fix, in another mod, for AO/SSR/shadow ghosting on held objects (items 10-11 are inference, not sourced).
