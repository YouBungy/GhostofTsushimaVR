# Mandatory owner requirements — read before implementation

These instructions supersede earlier prototype defaults, examples, and simulation guidance.

## DO NOT CHANGE THE OWNER'S DEFAULT INI SETTINGS

### Alpha baseline authorization, November 23

The owner now explicitly authorizes using the current personal settings as public
tester defaults, excluding DLSS choices, frame generation, CheekyDLSS and
expensive scenario-specific diagnostic/debug/cheat/consumable settings. Useful
startup, error, compact performance and combat logs remain enabled. Do not blanket
disable settings merely because their names contain debug or diagnostic. This supersedes the older exact-copy
and private-profile requirements below for the shipped baseline only.
`tools/alpha_defaults.py` makes this explicit capture; all gameplay/calibration
values remain the approved values. Optional DLSS/OFXR/Cheeky features start off.
Renderer correctness switches are retained. Scenario diagnostics and cheats are
off, but lightweight error/timing logs and calibration hotkeys remain available.
The current checksum and complete values are in `defaults/owner-defaults.json`;
historical hashes below do not identify the current alpha baseline.

The live INI still wins. Opening, updating or installing the launcher must never
apply the baseline over an existing file. F1-F3 adjust wrist position; F4-F6
adjust rotation, with Shift reversing the step. No key press means no calibration
write. `release/` is a local output directory and must never be tracked.

The owner explicitly requires their settings to be the launcher defaults. Do not optimize, sanitize, normalize, reset, migrate, or replace any owner value because another default seems better. This includes debug/experimental values, calibration, grips, hidden settings, and renderer settings. Do not copy repository defaults over the installed INI.

Authoritative capture: `defaults/owner-defaults.ini` is an exact byte copy of the installed `<GAME_DIR>/GoTVR/gotvr.ini` at the owner's request. `owner-defaults.json` records its source, timestamp, SHA-256, and all 567 parsed keys. `owner-defaults.js` drives the design's initial values. The snapshot hash is `aa32a0c950e0d7f7d408aae7e9a11a6f61605d5f96c7076341bf7e9cd21013fb` (2026-11-15, at the owner's request: `xr_display_hz=0`, the headset runtime's own refresh rate instead of a requested 72 Hz; 2026-11-08, at the owner's request: `stance_special=0`, stance specials on the Y button off by default; the original capture was `fd5c219a515b37151b3003f7a0a122a3aef5803090b76c48d21a71fdd22d99ce`).

For this personal launcher, use the owner snapshot as the default profile. On any existing installation, read the live INI and display its current values; live edits take precedence over the snapshot. A newly exposed setting must use its existing live value, or the captured owner value if no live file exists. If neither supplies a value, show unset/inherited until source semantics and owner intent are established; never silently write a generic default.

Opening, inspecting, switching pages, selecting a control guide, checking updates, installing the launcher, or updating binaries must perform **zero INI writes**. Only a deliberate player setting change followed by Save/Save & play may patch that specific changed value. Show any dependent changes for explicit review. Capability validation may block an incompatible action or show a reason, but must not silently rewrite stored owner values. If a configured feature's package is missing, retain its value and show unavailable—not disabled-by-rewrite.

“Restore defaults” means this captured owner profile, never C++ defaults, sample settings, upstream defaults, or the old mock values. It must be an explicit reviewed action with backup. Do not add an automatic restore. Updating the baseline itself needs a new explicit owner request. The snapshot includes personal settings; do not publish it as a universal release profile without permission.

Acceptance: byte-identical live INI before/after startup, read-only detection, ordinary navigation, unchanged Save & play, updates, and controls-guide selection; every exposed field initially equals its live value; missing-file defaults match this snapshot; changing one field changes only that field and explicitly accepted dependencies; unknown keys/comments/calibrations remain byte-preserved. Test against copies, never the owner's live file.

## NO CONCEPT / DEMO CONTENT IN THE LAUNCHER

Ship the design, not the design presentation. Remove “interactive concept,” “design preview,” demo badges, simulation buttons, example release notes, fabricated installation states, and placeholder successes. Do not include developer/test prose in player flows. Do not ship `verify.cjs`, capture scripts, QA docs, handoff docs, or screenshot galleries as launcher UI.

Real services must own Launch, Save, Download, Install, Update, and Restore. Until wired, show a concise unavailable state; never simulate a successful operation. Package presence, runtime availability, and GPU/headset identities must come from actual detection. No fake connected status. The local design reference may explain an unconnected action when clicked; production must replace that boundary with a real adapter.

## EXTEND THIS THEME

Use `EXTENDING_THE_THEME.md` for additional settings and expanded, illustrated controls instruction. The existing field count and short control guide are a starting point, not a restriction on completeness. Preserve the calm six-field Play page and expand depth on the dedicated pages.
