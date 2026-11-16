# Winds of Tsushima — launcher design kit

Crash reporting: use **Report a problem** in the footer, or open `index.html#crash`. The themed screen includes an optional description and ZIP action. Native crash detection, automatic reopening, log collection, and compression are specified for Claude in `CRASH_REPORT_HANDOFF.md`; they are not implemented in this browser reference.

**Current owner requirements:** read `OWNER_REQUIREMENTS.md` first. The launcher defaults are the exact owner's installed INI snapshot in `defaults/`; existing live settings take precedence. Do not modify the owner's INI defaults. The visible interface contains no concept/demo labels or simulated operations. Unconnected services report unavailable. Read `EXTENDING_THE_THEME.md` to add more settings and a complete illustrated control guide.

A new launcher art direction for GoTVR: cinematic ink landscape, wind-bent pampas, warm paper, muted jade, vermilion actions, and Shippori Mincho typography. This is an original interactive concept, not a skin applied to the Bloodborne launcher.

## Open and explore

Open `index.html` in a browser. No install, build, server, CDN, or internet connection is required. Use Play, Settings, Controls, and Updates in the sidebar. Expand Performance companions to explore OFXR and CheekyDLSS. Ink cinema desaturates the artwork and changes the accent palette; it does not change the game’s Kurosawa mode.

The prototype never launches a game, reads or writes your INI, detects devices, edits the registry, or downloads packages. Settings live in memory for this preview session. Reloading returns to the captured owner defaults. No simulated install/update success flows are exposed. Unconnected actions report unavailable.

## Give this to Claude

Start with `CLAUDE_HANDOFF.md`. It contains a copy-ready implementation request, architecture, source mappings, install/update contracts, and acceptance checks. `DESIGN_SPEC.md` is the visual authority. `settings.js` supplies the initial field catalog and provenance; `tokens.json` supplies portable visual values.

Keep the entire `ui-kit` directory when moving the kit: the preview references the existing `../fonts` and `../icon` directories. Screenshots in `previews` are review artifacts, not UI assets.

## Files

| File | Purpose |
|---|---|
| `index.html`, `theme.css`, `app.js` | Runnable interactive design reference |
| `settings.js` | Initial player settings, labels, options, and source anchors |
| `tokens.json` | Framework-independent theme values |
| `assets/tsushima-dusk.png` | Original generated landscape |
| `DESIGN_SPEC.md` | Composition, component behavior, accessibility, responsive rules |
| `CLAUDE_HANDOFF.md` | Implementation request and production requirements |
| `RESEARCH.md` | Reference review, local evidence, unresolved assumptions |
| `ASSETS.md` | Asset provenance and exact generation prompt |
| `verify.cjs`, `QA.md` | Offline preview checks and results |

The older `../got_theme.h`, `../GOT_THEME_PATCH.md`, and `../HANDOFF_PROMPT.md` are preserved. The last of these is an item-wheel task, not the launcher handoff. This kit supersedes the old skin as the launcher design direction, without changing the wheel or existing runtime code.
