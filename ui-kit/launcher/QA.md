# Offline preview validation

## Crash report extension

The isolated headless-browser suite passes with the new report page: footer navigation, optional description and checkbox retained across page navigation, honest unavailable export dialog, screenshot rendering, and no horizontal overflow at 1100/683/390 px. All existing owner-default and live-INI hash checks still pass. No actual crash, log collection, archive creation, process monitoring, or automatic reopening was exercised; these are Claude implementation tasks in `CRASH_REPORT_HANDOFF.md`. The initial test needed to wait for hash-route rendering before asserting the heading; the corrected run passes.

## Current revision — owner defaults and clean launcher UI

The following result supersedes the original simulation checks below. `node ui-kit/launcher/verify.cjs` passed after the owner follow-up:

- Initial catalog fields and visible quick settings match the captured installed INI; OFXR remains 2, Cheeky remains 1, render size remains 2816, DLSS remains Quality, refresh remains 72.
- Exact baseline SHA-256 matches its metadata. Live installed INI hash is unchanged before/after checks.
- Flat-mode / DLSS changes that affect a companion require explicit related-change review; cancel preserves settings.
- Four pages contain no visible demo, preview, concept, or simulation labels at 1366, 1100, 683, and 390 px.
- Download/update/restore/launch cannot fabricate success; unconnected services report unavailable. No simulated install/update lifecycle remains in UI code.
- Search, DLSS synchronization, runtime validation, and responsive layouts pass. No JavaScript errors or HTTP/HTTPS requests.
- Screenshots regenerated for the current UI. Actual file saving, hardware discovery, and game launch remain Claude implementation work.

## Historical first-revision checks (superseded)

Date: 2026-11-07. Environment: local HTML in an isolated headless Chrome session through Playwright. No existing browser session, desktop automation, game, simulator, VR host, or headset was used.

## Passed

- JavaScript syntax checks for `app.js` and `settings.js`.
- All four navigation pages render; no uncaught page JavaScript errors.
- No HTTP/HTTPS requests from the preview. Fonts, artwork, CSS, and scripts load locally.
- Flat mode disables VR essentials; returning to VR restores availability.
- Simulated OFXR installation enables its choice; selecting AFW resets frame generation to Off and disables that choice.
- DLSS Off on Play maps to TAA in Settings; quality is disabled until DLSS is restored.
- Settings search finds keys across categories and displays an empty result state.
- Custom runtime with an empty manifest path refuses save with a clear dialog.
- Saving an actual changed value returns to a clean state. A clean state correctly disables Save.
- Unverified PS VR2 mapping is labeled pending instead of displaying invented controls.
- Update states advance from check to download to staged review to demo completion; offline state offers retry.
- Launch action explicitly reports the design boundary and does not launch a process.
- Dialog closes with Escape; appearance toggle changes only the preview.
- Controls keep keyboard focus and companion disclosure stays open when changing settings.
- No horizontal document overflow on any page at widths 1100, 683, and 390 px.
- Screenshots generated for Play, Settings, Controls, Updates, and narrow Play; visually reviewed for composition, readability, and overlap. Settings screenshot uses a taller viewport to show the entire list and save bar.

Command from repository root: `node ui-kit/launcher/verify.cjs`. Uses installed Playwright or the bundled Node runtime dependency. Uses Playwright Chromium when present, otherwise local Chrome/Edge, always headless with an isolated temporary profile.

## Limitations and observations

The first Edge headless attempt failed during isolated profile startup; Chrome completed the checks. One test initially tried to click the correctly disabled Save button after returning all fields to their original values; the test was corrected to make an actual change before saving. Final run passed.

Narrow viewport checks are not equivalent to a full native Windows DPI or browser 200% zoom audit. Screen-reader testing, measured whole-interface contrast audit, native shell accessibility, signed packaging, actual downloads, INI writes, rollback, GPU/runtime detection, and game/headset behavior remain production acceptance work. No screenshot or check here proves native VR compatibility.

The prototype intentionally has in-memory settings and simulated packages. Its screenshot values are not a report of the user’s installed system. Existing mod and game files were not edited.
