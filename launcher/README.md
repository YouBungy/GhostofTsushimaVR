# GoTVR Launcher (Winds of Tsushima) 0.3

A Windows launcher for GoTVR: a native Win32 window that shows the Winds of Tsushima UI in Microsoft Edge WebView2. This folder is self-contained: the theme, fonts, art and owner defaults from ChatGPT's `ui-kit` are copied into `ui/` and `fonts/`.

To run it, open `dist\GoTVRLauncher\GoTVRLauncher.exe`. The whole `dist\GoTVRLauncher` folder is the program; copy it as one piece.

**One file to hand out.** `tools/build_launcher.py --single-exe <path>\GoTVRLauncher.exe --payload <mod build> --cheeky-runtime <runtime>` also writes a self-contained `GoTVRLauncher.exe`: the same package (UI, fonts, the WebView2 loader, the mod payload, the Cheeky patch and the licences) embedded as one ZIP resource. On its first start it unpacks that to `%LOCALAPPDATA%\GoTVR\Launcher\package\<build id>\` and runs from there (`src/bundle.h`; `win::resDir()` is the package folder, beside the exe or unpacked). That single file is what every push to `main` publishes as a GitHub release (`.github/workflows/release.yml`, `docs/RELEASES.md`) - players download it, run it, and install the mod from it. A launcher built with `--release-tag` checks GitHub for a newer release on start and can replace itself with it (`src/update.h`: `checkUpdate` / `applyUpdate`); when the game folder then holds other mod files than the launcher's, every page offers **Install this launcher's mod**. `GoTVRLauncher.exe --unpack-check` only unpacks and reports (exit code 0 ready, 3 failed, 4 nothing embedded; `unpack-check.txt` in the launcher's state folder).

## What works now

Before opening its UI, the launcher checks for WebView2. If missing, it downloads
Microsoft's Evergreen bootstrapper over HTTPS, verifies its Authenticode signature
and Microsoft publisher, and runs `/silent /install` in the current user's context.
It checks again before opening the UI. Existing runtimes are left alone. A native
setup message stays responsive; offline or blocked installs offer Retry/Cancel.
This first-time setup requires internet and never changes game settings.
See [Microsoft's deployment guidance](https://learn.microsoft.com/microsoft-edge/webview2/concepts/distribution).

| Area | Behaviour |
|---|---|
| **First start** | Looks for Ghost of Tsushima DIRECTOR'S CUT in four places: the folder the launcher remembered, your Steam libraries (`libraryfolders.vdf` and the game's app manifest, app 2215430), and the Steam uninstall entry in Windows. If GoTVR is already installed in a found folder, it opens on **Play**. Otherwise it opens on **Setup**: *Where does your Tsushima lie?* |
| **Choose game folder** | Opens the Windows folder picker. The folder must contain `GhostOfTsushima.exe`. Picking `steamapps\common` also works. Other installs that were found are listed with **Use this folder**. |
| **Install GoTVR here** | Copies the package's `payload\` folder into the game folder: `xinput1_4.dll` at the root; `GoTVR\GoTVRHost.exe`, `openxr_loader.dll` and `fonts\` under `GoTVR\`.<br>Any file it would replace is first copied to `GoTVR\backups\launcher-<date-time>\`. Identical files are left alone.<br>Each copy goes to a temporary file, is moved into place, then is read back and compared.<br>Refuses while the game or GoTVRHost is running. |
| **Settings file on install** | An existing `GoTVR\gotvr.ini` is **never touched**. If there is none, the owner profile `ui\launcher\defaults\owner-defaults.ini` is written byte for byte, after its SHA-256 is checked (aa32a0c9…; the owner profile with `stance_special=0` (2026-11-08) and `xr_display_hz=0`, the headset runtime's own refresh rate (2026-11-15), both changed at the owner's request). A `gotvr.ini` inside the payload is ignored. |
| **Settings (Play + Settings pages)** | Read from the live `GoTVR\gotvr.ini`. Keys are matched the way the mod's `GetPrivateProfileString` reads them: first occurrence wins, case-insensitive, no inline comments.<br>The rendering mode is recognised from `xr` / `vr_same_frame` / `vr_afw`. A combination that is not native, alternate-eye or AFW shows as *Custom* and is kept. |
| **Save** | Sends only the keys you changed. **Review INI** shows exactly those lines.<br>The launcher:<ul><li>refuses if the file changed since it was loaded (SHA-256 revision);</li><li>refuses if a changed key appears twice in `[gotvr]`;</li><li>refuses if the game is running.</li></ul>When it saves, it:<ul><li>copies the old file to `gotvr.ini.launcher-<date-time>.bak`;</li><li>replaces only the value text of each changed line, keeping every other byte (comments, order, CRLF, unknown keys, `[controls]`, calibration);</li><li>adds a missing key at the end of `[gotvr]`;</li><li>writes a temp file and moves it into place;</li><li>reads it back, and restores the backup if it differs.</li></ul> |
| **Enter Tsushima** | Saves first if there are changes. Then asks Steam to start app 2215430 (`steam://rungameid/2215430`). The mod starts GoTVRHost itself.<br>The launcher says only that the launch was *requested*. |
| **Zero INI writes** | Opening the launcher, detection, moving between pages, the controller-guide choice (kept in the launcher's own storage) and install with an existing INI do not write `gotvr.ini`. |
| **Window** | The launcher icon (`ui/assets/launcher-icon.ico`) is used on the exe, window and taskbar, with app ID `GoTVR.Launcher`. Dark title bar, per-monitor DPI, single instance. |
| **VR runtime** | **Settings → System** shows:<ul><li>Windows' active OpenXR runtime and its name;</li><li>where each `vr_runtime` choice points, using the same manifest paths GoTVRHost uses (SteamVR, Virtual Desktop, Meta, custom), and whether each is installed;</li><li>the OpenXR layers every VR app loads (for example OFXR's tray layer).</li></ul>Registry and file reads only. |
| **Headset** | Without starting anything, the launcher shows what GoTVRHost reported in its last session (`GoTVR\host.log`): the headset, the runtime and the controller profile. The controller profile picks the Controls guide when you haven't chosen one.<br>**Check headset now** asks the runtime selected for GoTVR for the connected headset. It runs in a separate process: `GoTVRLauncher.exe --probe-xr` loads `GoTVR\openxr_loader.dll` and calls `xrCreateInstance` / `xrGetSystem`. It doesn't open a session or draw a picture, and has a 45 s limit. SteamVR may start when asked. |
| **OFXR Bridge** (github.com/tig3rmast3r/OFXR-Bridge) | Detects the private runtime in `GoTVR\OFXR` (version from GoTVR's layer manifest; 7 runtime files).<br>**Check GitHub releases** lists releases with their notes. **Install**:<ul><li>downloads the release ZIP and requires it to match GitHub's published SHA-256;</li><li>checks OFXR's own `SHA256SUMS.txt`;</li><li>copies only the runtime DLLs from the archive's `ofxr\` folder into `GoTVR\OFXR`;</li><li>updates GoTVR's private explicit layer manifest.</li></ul>It keeps `ofxr_bridge.ini` and the profiles, never registers anything system-wide, and never installs the tray. |
| **Cheeky Foveated DLSS** (github.com/ClarkCheekyKent/CheekyFoveatedDLSS) | Detects `CheekyFoveatedDLSS\` and its version (from `GoTVR\cheeky-status.json`), and whether the installed runtime is **the GoTVR build** (the eye's projection for AFW and native stereo; an older AFW-only build is offered the patch again). If it is, **Install** first warns that the GitHub release lacks that extension.<br>**Pinned to v0.6.3**, the version GoTVR's patch is built on: the launcher asks GitHub only for that release (`/releases/tags/v0.6.3`) and refuses any other tag, so a newer Cheeky is never installed before GoTVR is updated for it. It is also pinned to that release's Standalone ZIP by SHA-256 (`ac8b031f…69d5752`): if GitHub's file under v0.6.3 is ever re-uploaded or changed, it is not offered or installed. The pin is `pin` / `pinSha` in `comp::pkgs()` (`src/companions.h`).<br>**Install** uses that release's Standalone ZIP, checked against GitHub's SHA-256. It updates `CheekyFoveatedDLSS\`, keeping `CheekyFoveatedDLSS.ini` and the `Vulkan` folder. An existing *Cheeky* loader (`dxgi.dll`) is updated; no loader is added (GoTVR starts Cheeky itself), and another mod's loader is never touched.<br>**Patch for GoTVR AFW** is the button for patching the installed v0.6.3 with GoTVR's AFW extension; its native action `patchCheeky` (`comp::patchCheeky`) is a placeholder that changes nothing until the patcher is built (contract in the comment above it).<br>**Run Cheeky OpenXR setup** runs the verified `CheekyOpenXRSetup.exe` from that release, only when clicked (Windows asks for permission). |
| **Companion safety** | Downloads come only from `api.github.com`, `github.com` and GitHub's release CDN, over HTTPS, with each redirect hop checked.<br>The ZIP reader rejects absolute paths, `..`, links and oversized archives.<br>Every replaced file goes to `GoTVR\backups\<companion>-<time>\` first. **Restore previous files** puts the latest backup back. Nothing installs while the game runs. |
| **Every INI file** | **Settings → All INI files** opens:<ul><li>`gotvr.ini` (both `[gotvr]` and `[controls]`);</li><li>`CheekyFoveatedDLSS.ini`;</li><li>`GoTVR\OFXR\ofxr_bridge.ini` and the OFXR profiles.</li></ul>Every key is listed with the comment written above it and grouped by the file's own headings. Search covers keys, values and comments.<br>Saving uses the same rules as the player settings: only changed values, a revision check, a `.bak`, an atomic replace, a read-back and a refusal while the game runs. Keys listed twice are shown but locked. Grip and calibration keys are marked. |
| **Headsets** | Meta Quest 3, Meta Quest 2, Valve Index, Steam Frame, PlayStation VR2 and Pimax Dream Air, plus Other.<br>The headset picks two things: the resolution steps (percentages of its own panel per eye: Quest 3 2064×2208, Quest 2 1832×1920, Index 1440×1600, Steam Frame 2160×2160, PS VR2 2000×2040, Dream Air 3840×3552, up to the mod's 4096 maximum) and the refresh rates offered. |
| **Headset auto-detection** | Every 5 s, read-only, no runtime started. It uses, freshest first: the explicit headset check, the VR devices Windows sees now (USB/PnP names, Meta's USB ID), SteamVR's own log while SteamVR runs, then GoTVRHost's last session. Plug in or switch a headset and the guide and steps follow it (the Play page's Headset set to Auto-detect). |
| **Controller layouts** | The Controls page draws the selected headset's controllers with every button's job, lists every button, and gives the full guide in that headset's button names: getting started, items and gestures, katana and defense, mythic moves / standoffs / stances, bow and blowgun, kunai and ghost weapons, calibration.<br>The mapping follows the mod's host bindings (`mod/src/xrinput.h`). PS VR2 Sense controllers reach games as Touch controllers through SteamVR (Square/Triangle = X/Y, Cross/Circle = A/B, Create = menu). Pimax controllers reach games as Index controllers. The 2026-11-08 host change adds a native Steam Frame profile (D-pad down = X, the other D-pad buttons = Y, View = menu, A = A, B/X/Y = B, as SteamVR maps Touch games) and puts the Index menu on a firm press of the left trackpad. The Controls page warns when the installed GoTVRHost predates that change. |
| **Graphics tab** | The game's own graphics settings, read from where the game saves them (`HKCU\Software\Sucker Punch Productions\Ghost of Tsushima DIRECTOR'S CUT\Graphics`, REG_DWORDs). Names, values and option lists come from the game's exe (v1053.9: settings table, menu option lists, presets). Your current values are shown; only values you change are written, on Save, with the game closed, after a revision check, never creating a value that is not there, with every previous value backed up to `%LOCALAPPDATA%\GoTVR\Launcher\backups\game-graphics-*.json`.<br>Locked (shown, never written): ambient occlusion and screen-space reflections (in first person AO makes Jin's arms see-through and SSR reflects and trails your hands), depth of field, motion blur, film grain, vignette, lens flares, screen effects and the game's frame generation (VR needs them off: if one is on, the tab says so and it is turned off in the game's menu), and the game's AA / upscaler / upscaler quality (GoTVR sets those from the Picture tab in VR). Screen-space shadows cannot be set to Off (with them off the arms show through too). Native side: `src/gamegfx.h` (`readIni` / `saveIni` with id `game`). |
| **Settings tabs** | Picture (resolution steps, DLSS, OFXR frame generation and its 2×/3× multiplier, both locked at Off outside native same-frame stereo; Cheeky foveated DLSS: fovea size, edge resolution. Cheeky's own frame generator is not offered: GoTVR keeps it off at every launch), Comfort, VRIK / World (unarmed hand position and rotation, world scale, manual standing view height, and on a horse: whether the view turns with the horse and from what angle), Combat (stance specials, **off by default**), System (runtime, refresh rate, headset and runtime panels), All INI files.<br>Each setting names its file, section and key. One Save writes each changed file once (the OFXR multiplier updates `triple_frame_gen` in all three OFXR files and every route of the GoTVRHost profile). |

### Applying Picture settings on a cold start

Use **Enter Tsushima** after choosing an explicit DLSS preset or TAA for VR.
The launcher backs up the existing game graphics values it needs to change in
`%LOCALAPPDATA%\GoTVR\Launcher\backups\startup-graphics-*.json` and prepares them
before asking Steam to start the game. Game-controlled DLSS and Flat mode keep
their current graphics values. If the game has yet to save the required fields,
open its graphics menu and save its settings before trying again.

Switching from DLAA to TAA or an explicit DLSS upscaling preset clears the saved DLAA anti-aliasing mode.
Other saved anti-aliasing modes are kept.

Starting directly from Steam skips this preparation. The game reads its graphics
settings before loading the GoTVR proxy, so a different preset can take effect on
the next start. Use **Enter Tsushima** when you need the selected preset on the
first start after a change.

### Where the launcher keeps its own data

The launcher-owned state is `%LOCALAPPDATA%\GoTVR\Launcher\`:
- `launcher.json`: the game folder.
- `WebView2\`: browser data.

It is never the game INI.

## Not connected yet

- GoTVR itself has no published GitHub releases, so there is no mod update check. The mod is installed from the package payload.
- Crash-report ZIP.
- The longer controls guide.

## Security boundaries

- The UI can call only these actions: `inspect`, `pickFolder`, `useFolder`, `install`, `readConfig`, `saveConfig`, `launch`, `openFolder`, `scanRuntime`, `probeHeadset`, `companions`, `companionReleases`, `installCompanion`, `restoreCompanion`, `patchCheeky`, `runCheekySetup`, `listIni`, `readIni`, `saveIni`, `detectHeadset`. INI files are chosen by id from a fixed list, and companion downloads by a release tag the native side fetched itself. The UI never sends a path or a URL. Messages from any origin other than `https://gotvr.local/` are ignored, and navigation away from it is cancelled.
- The UI never passes a path for writing. Install and save act only on the folder the native side has validated (it must contain `GhostOfTsushima.exe`).
- INI values must be printable ASCII with no line breaks.

## Build (Linux / WSL, MinGW-w64)

```sh
sh build.sh                                    # launcher + UI (no mod payload)
PAYLOAD=/path/to/matched/build sh build.sh     # also packages the mod files
```

- `PAYLOAD` must contain `xinput1_4.dll` and `GoTVR/GoTVRHost.exe`. It may also contain `GoTVR/openxr_loader.dll` and `GoTVR/fonts/`.
- Always package a **matched** DLL + host pair.
- Without a payload, **Install** is disabled and the page says the package has no mod files.
- WebView2 headers are in `third_party/webview2`; fetch the untracked loader with `python tools/fetch_webview2.py` from the repository root. See its README and license.
- Players need the Evergreen WebView2 Runtime. If missing, the launcher automatically downloads Microsoft's signed bootstrapper and installs it before opening the UI; first-time setup requires internet access.

Sources:

| Path | What it is |
|---|---|
| `src/main.cpp` | Window, WebView2 and the message bridge |
| `src/webview_setup.h` | WebView2 detection, verified Microsoft download and first-time setup |
| `src/services.h` | Detection, install, config, launch |
| `src/ini.h` | INI reader/patcher (no Win32; tested on Linux) |
| `src/runtime.h`, `src/probe.h` | OpenXR runtime scan, last session, headset check |
| `src/companions.h`, `src/net.h`, `src/zip.h` | OFXR / Cheeky detection, GitHub releases, verified download, safe unpack, install / restore |
| `src/inifiles.h` | The list of editable INI files and their read/save |
| `src/json.h`, `src/win.h` | JSON and Win32 helpers |
| `third_party/` | WebView2 SDK (BSD), miniz (MIT), OpenXR headers (Apache-2.0) |
| `ui/`, `fonts/` | The UI: `index.html`, `app.js`, `native.js` and `launcher.css` are the launcher's own; `theme.css`, `settings.js`, `crash-report.js`, `assets/`, `defaults/` and `fonts/` are copied from ChatGPT's ui-kit |
| `res/` | Icon and manifest |

## Tests (offline, against copies; never the live INI)

- `tests/ini_test.cpp` (Linux g++).
  - Checks: a no-op save, a one-key save, a revert back to the original bytes, append inside `[gotvr]`, a mode change, duplicate rejection, invalid values, LF/CRLF, and a last line with no newline.
  - Ran against copies of the owner's live INI and of `owner-defaults.ini`.
- `tests/svc_test.cpp` (MinGW exe, run under Wine), using a fake game folder.
  - Checks: folder validation, a fresh install (the owner INI arrives byte-identical), a reinstall (the live INI is kept, the old DLL is backed up, unchanged files are skipped), config read, one-key save, stale revision, duplicate and invalid rejection, and `inspect`.
- `tests/ui_check.cjs` (Playwright, with a test-only stand-in for the native bridge; fixtures from `tests/ini_dump.cpp` run on copies of real settings files).
  - Checks: the setup pages (nothing found / found / no bridge), the Play page showing the live INI values, no save calls during navigation, a one-key patch, and the mode-change patch.

- `tests/companions_test.cpp` (Wine, with fake release ZIPs from `tests/make_test_zips.py`).
  - Checks: OFXR install, a bad checksum list refused, an unsafe ZIP refused, the Cheeky GoTVR-build confirmation, the Cheeky install keeping its INI and Vulkan folder, restore, INI editing in `[controls]` and in an LF file, the last-session parse of a real `host.log`, and the headset-check process plumbing.
- `tests/ui_check.cjs` also covers: zero writes while browsing, the headset resolution steps, a PS VR2 being plugged in switching the guide, the settings tabs, stance specials off, and one Save writing gotvr.ini, Cheeky's INI and the three OFXR files with only the changed values.

**Not yet done:** the launcher has not been opened on Windows (WebView2 cannot run here). The first real run is the owner's. The GitHub API, real downloads, and the headset check against a real runtime have not run (this build machine cannot reach GitHub's API or a headset).
