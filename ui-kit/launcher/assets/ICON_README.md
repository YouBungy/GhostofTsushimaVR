# GoTVR launcher icon — Wind Gate

Original vector artwork for the Winds of Tsushima launcher: ivory torii, vermilion sun, gold wind strokes, and a charcoal/jade tile. Transparent outside the tile. No game artwork, font, or official crest is embedded.

- **Windows executable, title bar, taskbar, and shortcuts:** `launcher-icon.ico` includes 16, 24, 32, 48, 64, 128, and 256 px RGBA frames.
- **Editable master / browser:** `launcher-icon.svg`.
- **PNG exports:** `launcher-icon-16.png` through `launcher-icon-1024.png` (nine sizes).
- **Rebuild:** `node ui-kit/launcher/assets/build-icon.cjs` from the repository root; requires Sharp (or the bundled Node runtime dependency).

Claude: embed the ICO in the native executable resources and use it for the launcher window and installer/shortcut icon. For a Windows native shell set both large and small window icons. Keep a stable application identity for taskbar grouping. The web reference already uses these files as its favicon. Do not alter game executable resources or game settings. This is the launcher-specific icon; the older `ui-kit/icon/` assets are preserved.

Export verification decodes all seven ICO payloads, confirms correct dimensions and alpha, and checks the ICO frame count. Native taskbar/installer display remains to be checked when Claude builds the Windows shell.
