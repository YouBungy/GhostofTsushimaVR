# Third-person-to-VR mods: survey for GoTVR (2026-10-23)

Sources are mostly press articles, Nexus descriptions and READMEs, thin on internals. "Not verified" means nothing was found either way.
Every implementation hint is secondhand (no source code was read).

## 1. ERVR (Elden Ring native OpenXR mod): closest match to GoTVR
Source: https://www.nexusmods.com/eldenring/mods/10711
- **Architecture:** ReShade add-on that opens its own OpenXR session and injects into `eldenring.exe`, writing game memory. Runs on Oculus
  Link, VDXR (Virtual Desktop) or SteamVR. `StereoMode=cinema` gives a single head-locked screen as the cheap fallback. The in-game UI
  is pulled out and drawn as a floating world-space quad with adjustable distance and size.
- **Melee without animations:** in first person it never presses R1/R2; it fires the game's attack event while the controller moves, so
  the hitbox follows the hand.
  - Damage scales with blade-tip speed per frame, from zero at rest to about one normal hit on a fast pass.
  - Heavy weapons use a force-limited spring so a wrist flick cannot produce heavy-weapon damage.
  - Shields block by posture and angle; fast deflects refund stamina.
  - Two-handing is a grab on the weapon's hilt that triggers the game's own two-hand chord.
  - Ash of War skills run without animations: the first use records the skill's effects, later uses replay them.
- **Third-person motion attacks:** right hand = light/heavy attacks; left hand = parry, shield bash or offhand.
- **Controllers:** every Touch input maps to XInput. Menu tap = START, hold = map. Left-stick click = crouch; holding that click while
  tilting the stick works as a D-pad for quick slots. Locomotion can be relative to the left controller, with snap turn.
- **Config/logging:** `ERVR\ERVR.ini` hot-reloads in about a second; `[VR]` holds `RenderScale`, `[Combat]` the thresholds. Rumble is
  forwarded to the controllers.
- **Safety/packaging:** run offline with Easy Anti-Cheat disabled (permanent-ban warning otherwise). Only game version 1.16.2 verified
  because the mod uses version-specific addresses. Antivirus may flag `dxgi.dll`.
- **Stated gaps:** no attack animation plays, so enemy AI and hitstop cues tied to the player's attack state are missing; the player
  can still roll mid-swing. Nothing about lock-on or cutscenes.

## 2. Luke Ross (R.E.A.L. VR): Elden Ring, Dark Souls, Horizon, Cyberpunk, RDR2
- **Elden Ring camera:** during rolls and scripted combat animations the camera follows the character's head *position* but keeps its
  *orientation* tied to the real head, so "the horizon will stay level". https://roadtovr.com/?p=171025
  Comfort options: slowing time and disabling enemy aggro. Ross says he cannot fix forced staircase climbing, continuous combat
  strafing or falling platforming (same source).
- UploadVR: VR quick menu pauses the whole game; a "tourist mode" makes NPCs and bosses ignore the player; camera modes "Closer" and
  "R.E.A.L. Close" sit between third and first person; first-person problems with armor clipping and aim/hit mismatch.
  https://uploadvr.com/elden-ring-vr-mod-gameplay-hand-on/
- **Input model:** Souls and Horizon mods use gamepad + head-tracked aim, not motion controllers
  (https://uploadvr.com/elden-ring-vr-mod-in-development/); Cyberpunk the same (https://uploadvr.com/cyberpunk-2077-vr-mod-gameplay/).
- **Horizon:** launched third-person first, first person added late and buggy; cutscenes reported third-person; mounts ridden by
  gamepad. https://roadtovr.com/horizon-zero-dawn-vr-mod-luke-ross/
- **RDR2:** head-bob can be turned off; camera control sometimes taken from the player; mountain climbing felt "genuinely scary".
  https://uploadvr.com/red-dead-redemption-2-vr-mod/
- **Cyberpunk:** reported setup low settings, no DLSS, because ray tracing "makes for a hazier view".
- Packaging: Patreon $10/month with install videos. No open implementation detail verified.

## 3. praydog's UEVR and REFramework (generic injectors)
- **UEVR third-to-first person:** attach the camera to the acknowledged pawn ("Attach Camera to"); components such as the weapon mesh
  can be attached to a controller then aligned with "Adjust"; mesh visibility toggled per component; saved with "Save State" and
  "Enabled at Startup". "Permanent Change" is off by default because applied to player-positioning objects it can launch the player out
  of the map. http://docs.uevr.io/usage/adding_6dof.html
- **UEVR config:** per-game settings in `%APPDATA%/UnrealVRMod/<exe>` with `config.txt` and an optional `user_script.txt` of startup
  console commands; plugins load from a per-game or global `plugins` folder. Decoupled Pitch removes camera roll/pitch to help with
  sickness. http://docs.uevr.io/usage/overview.html
- **Caveats:** Native Stereo can crash games that don't handle it; Synchronized Sequential ghosts with TAA; AFR "causes eye desyncs and
  usually nausea"; frame generation breaks things. https://github.com/praydog/UEVR
- **REFramework VR (RE2/3/7/8):** motion controls are per-game Lua scripts; removing a script from `autorun` disables that feature
  (physical knifing, grenades...). Menu: aim head and right hand at the left palm. Several settings forced off for VR, with a toggle to
  undo. Decoupled pitch "can obscure" cutscene camera moves. Logs: `re2_framework_log.txt` + crash dump. OpenXR selected by deleting
  `openvr_api.dll` (can help DX12 performance). Softlocks documented per scene.
  https://cursey.github.io/reframework-book/troubleshooting/VR-Troubleshooting.html
- **RE4 remake VR mod:** launched with over-the-shoulder third-person camera + 6DoF; first person "in progress".
  https://mixed-news.com/en/resident-evil-4-remake-vr-mod-is-already-live/
- **Hogwarts Legacy UEVR profile:** "properly rendered cinematics", motion-linked wand with target highlighting; how cinematics work is
  not documented. https://mixed-news.com/en/hogwarts-legacy-vr-mod/

## 4. Flat first-person mods that solved camera/animation-gate problems (not VR)
- **RE4 first-person mod (Nexus 5458)** https://www.nexusmods.com/residentevil42023/mods/5458
  - Head-follow applies the camera to the head bone during grabs, ladders, boats, rides, vaults, drops, window climbs and melee, with
    per-state blends. Body-follows-camera added in 0.95. First-person cutscenes optional ("expect bugs"). A crash in a scripted scene
    is worked around with a "Disable Busy Camera Params" option. Mounted machine guns revert to vanilla perspective. Head bob and
    stabilisation have sliders.
- **Oblivion Remastered 3rd-to-1st person mod (UE4SS)** https://www.nexusmods.com/oblivionremastered/mods/3468
  - Camera between the eyes with head hidden; camera update bound to the character's native per-frame update; SpringArm collision
    disabled to stop camera snapping; horse has its own camera offset; sitting/docking have separate rotation handling; hooks go
    through a safe-hook system that avoids duplicates and cleans up before level loads; visor overlay materials were being
    garbage-collected on level transitions; only activatable in third person; conflicts with other camera mods.
- **Stellar Blade first-person mod v2.0** https://www.nexusmods.com/stellarblade/mods/243
  - Lock-on works in first person; optional lock orients the character toward the camera; fixed a "headless character during skills and
    cutscenes" bug (exactly GoTVR's head-hidden-in-render-pose risk). Implementation details not given.

## 5. Native-port VR with physical swords: TPVR (Twilight Princess)
https://github.com/JoeyAW/TPVR and https://newreleases.io/project/github/JoeyAW/TPVR/release/v1.1.0
- Source files named `vr_swing_detector`, `vr_link_visibility`, `vr_xr_bootstrap`, `vr_stereo_render`, `vr_xr_submit` (clean separation).
- Cutscenes third person by default, experimental first-person option. "Hide Link's body" off by default, hides everything except hands
  and items, and shows the model during cutscenes. When Z-targeting the camera faces Link. Area transitions force third person to avoid
  visual bugs. A fast camera swing in a cutscene snaps the headset view, smooth moves are fine. Aiming tracks the head in gamepad
  fallback mode. A gamma fix reads the game's colour format directly instead of correcting each frame. Overlay opens with RS + right
  trigger; a flatscreen switch exists for skippable parts. Author states the code was written with Claude Code.

## 6. Outward VR (BepInEx) https://github.com/cybensis/OutwardVR , https://www.nexusmods.com/outward/mods/277
- Third-to-first person with full 6DOF; arm IK based on dabeschte's VRArmIK; folders split `camera`, `combat`, `body`, `input`, `UI`;
  milder third-person VR mode and gamepad support; gesture-based blocking depending on weapon type (right grip alternative); hold X to
  recalibrate height. Combat "still requires some fine tuning". Cutscene handling not verified.

## 7. Tomb Raider (Beef Raider XR) https://mixed-news.com/en/tomb-raider-vr-early-access/
- Started first-person, third person promised later. Climbing/jumping still to be improved. Cutscene handling and climbing technique
  not verified.

## Could not verify
- Whether any of these mods use an input-owner/state detector for cutscenes; none documents one.
- Lock-on/strafe animation tricks in VR; only the Stellar Blade flat mod and TPVR mention target-facing camera.
- Mount/vehicle handling in VR beyond the RE4, Oblivion and Horizon notes.
- Sekiro, Witcher 3, Dragon's Dogma 2, Kena, Lies of P, Wukong, Assassin's Creed VR internals: no usable sources.

## Ranked ideas for GoTVR
1. **Per-state camera blends (S-M).** A table of head-follow blend weights per animation state (climb, ladder, ride, vault, drop, melee)
   instead of hard cuts (RE4 first-person mod).
2. **Hit reactions and rolls: head position, real-head orientation (S).** Position from the animated head joint, rotation from the
   headset only (Ross, Elden Ring); add a comfort slider limiting positional jolts. Ties to the owner's TODO of keeping the eye anchor
   steady on hit reactions.
3. **Gesture-driven attack events (M-L).** ERVR scales damage with blade-tip speed and spring-limits heavy weapons; it records a
   skill's effects on first use and replays them later. Lesson: missing animation state causes enemy-AI and hitstop gaps; GoTVR needs an
   equivalent for stance and parry windows.
4. **Cutscene theatre with a model-visibility override (S-M).** Show the full model during cutscenes (TPVR); fix headless states
   (Stellar Blade); offer a flat/cinema option (ERVR `cinema`); smooth fast cutscene camera rotation rather than snapping (TPVR).
5. **Lock-on camera facing (S).** Face the camera toward the target on lock-on (TPVR). The owner's idea of faking a locked-on point
   ahead along the VR heading is not verified in any source: prototype separately (M).
6. **Hot-reload ini + logging budget (S).** ERVR hot-reloads its ini in ~1 s with `[VR]`/`[Combat]` sections; REFramework asks for one
   log + crash dump. Keep per-frame logging off by default.
7. **Safety and release hygiene (S).** Single-player/offline statement, pinned game version (addresses), antivirus note, a safe-hook
   layer that deduplicates and cleans up on level load (Oblivion mod).
8. **World-space UI quad + height-recalibration gesture (S).** Floating HUD quad with distance/size controls (ERVR); hold-to-recalibrate
   (Outward); palm-aimed menu gesture (REFramework).

## Fit with GoTVR's existing work (added by the compiler)
- GoTVR already has: theatre screen, `fp_max_camera_distance_m`, a letterbox/fade cutscene detector, ini defaults, a flat-play
  observer, and a `[controls]` ini section. Ideas 4, 6 and 8 are mostly polish of those.
- ERVR is the nearest public relative (hit-event-by-controller-motion, damage by tip speed, stamina refund on deflect). It is worth
  reading in full if its source or detailed notes are available.
