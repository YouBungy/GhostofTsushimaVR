<p align="center">
  <img src="ui-kit/launcher/assets/launcher-icon-128.png" width="96" alt="GoTVR">
</p>

# Ghost of Tsushima VR

Step into Jin's world. Draw your katana, parry with your hands, pull back a bowstring, and explore Tsushima in first person.

**GoTVR** is an unofficial PC VR mod for **Ghost of Tsushima DIRECTOR'S CUT**.

[Build & install](docs/BUILDING.md) · [Settings](mod/gotvr.ini) · [Report an issue](../../issues) · [Development notes](docs/ARCHITECTURE_AND_RULES.md)

## What you can do

- **Fight with your hands:** physically draw, swing, block, parry, and sheathe the katana.
- **Use your gear:** aim and draw the bow, use the blowgun, and grab and throw ghost weapons.
- **Explore in first person:** head tracking, room-scale movement, and a visible body with controller-driven arms.
- **Choose your rendering mode:** native same-frame stereo, alternate-eye rendering, or experimental AFW.

> **Early alpha.** Expect bugs. AFW quality work is currently paused; native stereo is the default. OFXR can still show intermittent stalls and needs further headset validation.

## What you need

- Ghost of Tsushima DIRECTOR'S CUT on Steam for Windows.
- A PC VR headset, motion controllers, and an OpenXR runtime such as SteamVR or VDXR.
- A PC capable of running the game in VR. Standalone headset play is not supported.

Tested with Quest 3 through Virtual Desktop. **Single-player only; do not use the mod in Legends.** Game updates may require a compatible mod update.

## Getting started

Download **GoTVRLauncher.exe** from [Releases](https://github.com/YouBungy/GhostofTsushimaVR/releases), open it, select the game folder, and install. It includes the mod and keeps existing settings when updating. Optional companions can be downloaded through the launcher.

If Microsoft WebView2 is missing, the launcher downloads and installs it automatically on first start. That first-time setup needs internet access.

For a manual installation, use a complete release package or follow the [build instructions](docs/BUILDING.md):

1. Close the game and back up any existing mod files and settings.
2. Copy the built `xinput1_4.dll` beside `GhostOfTsushima.exe`.
3. Create a `GoTVR` folder there and add `GoTVRHost.exe` and the x64 `openxr_loader.dll`. Copy the bundled fonts from `mod/install/GoTVR/fonts` into `GoTVR/fonts`.
4. For a new installation, copy `mod/gotvr.ini` into `GoTVR`. **Keep your existing INI when updating.**
5. Start your OpenXR runtime, then launch the game through Steam.

The included INI selects **native same-frame stereo**. Gameplay and hand calibration follow the approved alpha profile. DLSS, OFXR frame generation and CheekyDLSS are opt-in through the launcher. Keep your existing INI when updating.

## Graphics settings

Use these settings in the game to avoid known VR rendering problems.

| Setting | Use | Why |
| --- | --- | --- |
| Display mode | **Windowed** | Required for the mod's headset render size. |
| Motion blur | **Off** | Can smear alternating-eye images during movement. |
| Ambient occlusion / SSAO | **Off** | Can make arms and hands appear transparent. |
| Screen-space shadows | **On** | Disabling them can bring back the transparent-arm artifact. |
| Screen-space reflections | **Off recommended** | Can reflect hands incorrectly onto surfaces. |
| Upscaling | **DLSS or TAA** | The alpha starts with TAA. Choose DLSS Quality in the launcher if desired. FSR and XeSS are untested. |
| Graphics preset | **Custom** | Start from High or Medium, then apply the settings above. Low can re-enable unwanted settings. |

Avoid changing graphics settings during VR gameplay. If a change leaves the headset black or frozen, restart the game.


## Basic controls

Quest-style button names; bindings can be changed in `GoTVR/gotvr.ini`.

| Action | Control |
| --- | --- |
| Move / sprint | Left stick / click left stick |
| Turn / crouch | Right stick / click right stick |
| Jump / dodge | A / B |
| Draw katana | Grip the hilt at your left hip and pull |
| Bow | Left grip over left shoulder; take an arrow with right grip over right shoulder, nock, draw, and release |
| Kunai / ghost weapons | Grip at right hip / behind lower back |
| Heal / item wheel | Tap X / hold X |
| Pause | Left controller menu button |
| Recenter | F11 |
| Adjust hand position | F1 / F2 / F3: back / up / toward thumb, 1 cm |
| Adjust hand rotation | F4 / F5 / F6: pitch / yaw / roll, 5 degrees |

Hold Shift to reverse a calibration step. Changes save to your INI; these keys work with research diagnostics off.

Useful startup, error, performance and combat logs remain enabled for alpha reports.
Expensive scenario captures, memory scans and debug cheats are opt-in.

## Development & support

See [building](docs/BUILDING.md), [architecture and known issues](docs/ARCHITECTURE_AND_RULES.md), and the [launcher](launcher/README.md). When reporting a bug, include your mod build, headset/runtime, rendering mode, and steps to reproduce it. Remove personal paths and account information from anything you share.

---

An independent fan project, not affiliated with Sony Interactive Entertainment, Sucker Punch Productions, or Nixxes Software. Requires your own copy of the game. Third-party license notices are in [mod/licenses](mod/licenses) and alongside the included dependencies.
