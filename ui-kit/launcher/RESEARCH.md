# Launcher research and evidence

Reviewed 2026-11-07, local branch `GPTHANDOFF`. No game, simulator, or desktop control. This document separates inspected source from design decisions and integration requirements.

## Reference launcher — inspected public material

- [bldbrne-vr README](https://github.com/bldbrne-vr/bldbrne-vr): setup, grouped options, controls guidance, release flow.
- [Launcher main.cpp](https://raw.githubusercontent.com/bldbrne-vr/bldbrne-vr/main/source/launcher/main.cpp): inspected `Theme`, `SettingsPage`, navigation, save/discard dialogs, preview capture, and update-related state. Browser retrieval was a cached view; line numbers and present-day layout may differ. GitHub API access failed, so no current commit SHA is claimed.

Transferable patterns: a direct launch path, settings grouped and searchable, staged edits with save/discard, restart guidance, release notes, and recoverable errors. This concept adds a dedicated Controls page, a six-field setup grid, expandable performance companions, and a distinct cinematic landscape composition. No reference implementation was copied. The earlier local patch notes’ license description is a warning to inspect license terms if reuse is ever proposed, not a legal conclusion for this independently implemented concept.

## Local source evidence

| Evidence | Finding |
|---|---|
| `ui-kit/got_theme.h`, `GOT_THEME_PATCH.md` | Existing recolor/ImGui skin; does not meet the new, richer art direction. Preserved, not applied. |
| `ui-kit/HANDOFF_PROMPT.md` | Existing three-item wheel task; do not use it as launcher instructions. |
| `ui-kit/fonts/OFL.txt` | Shippori Mincho license supplied with existing font subsets. |
| `mod/gotvr.ini` | Player-facing keys and comments; values are user-specific, not validated product defaults. |
| `mod/src/render_config.h / Settings::read` | `foveated_dlss`, `vr_frame_generation`, `vr_runtime`, custom JSON and margin configuration. |
| `mod/src/render_addons.h` | Cheeky standalone host API path; control command disables independent Cheeky FG. |
| `mod/src/gotvr.cpp / regov::choose`, `regov::early` | DLSS quality spellings, TAA/flat handling, existing ownership of game startup settings. |
| `mod/src/gotvr.cpp / rsz`, `DRES` | Render-size choice and adaptive reduction; do not claim selected size is always effective size. |
| `docs/GPTHANDOFF_RENDERING.md` | Integration locations and FG constraints; older candidate document, interpret alongside newer AGENTS notes. |
| `README.md / Controls`, `research-findings/00_README_START_HERE.md` | Existing controls and launcher as known work area. README summary and detail conflict on wheel count; use detailed current three-item guidance and reverify parser before implementation. |
| `AGENTS.md` | Protect unrelated work, calibration, body/pacing behavior; no push or unauthorized runtime/desktop use. |

## Playbook consultation

Read the playbook `AGENTS.md` and paired `CLAUDE.md`. Routed through `docs/pattern-catalog.md` to **CFG-001** (one owner per setting) and **CFG-002** (short player-facing config). Apply single ownership to resolution/DLSS and runtime selection; apply concise disclosure to the player settings catalog. The example recipes do not authorize a full INI rewrite: this project explicitly requires preservation of the organized user file and calibrations. No external mod recipe was ported into game runtime code.

## Design decisions / inferences

- The initial selections now come from the owner’s captured installed INI. Existing live INI values win on first load in production; no best-mode recommendation replaces them.
- Headset selection is a guide preference because no verified independent headset override key was found. Actual hardware identity belongs to OpenXR discovery.
- WebView2 is an implementation suggestion to preserve the HTML design, not a discovered launcher dependency or a requirement to rewrite the mod.
- Display of 72/90/120 Hz is a demo affordance. Query the actual active runtime before offering rates in production.
- More elaborate visuals do not imply more simultaneous settings. The landscape and material/typographic hierarchy supply visual richness while companion options remain collapsed.

## Still unverified

Exact public OFXR runtime distribution/entitlement, compatible Cheeky downloadable artifact, launcher update manifest endpoint, signing mechanism, supported game build list, packaging stack, actual headset/GPU/runtime state, non-Touch controller label mapping, runtime launch sequencing, and real game/headset behavior. These require implementation research; the concept does not claim they work.

## Validation boundary

Prototype interaction checks and rendered screenshots are offline browser observations only. They are not native-app, game, simulator, VR, or headset observations. See `QA.md` for the measured checks. No installed game files or existing mod source were modified.
