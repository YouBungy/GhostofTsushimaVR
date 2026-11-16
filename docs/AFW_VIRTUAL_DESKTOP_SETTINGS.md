# AFW with Virtual Desktop (Quest 3, VDXR, 72 Hz): what to set on the headset / Streamer side

Companion to `AFW_PERF_AND_WOBBLE_HANDOFF.md`. Written 2026-10-28 by the second Claude thread. `[REF]` = outside source
(§4), `[CODE]` = gotvr.cpp / host.cpp, `[INFERENCE]` = reasoning.

## 1. The one setting that matters: Synchronous Spacewarp OFF

- Virtual Desktop's **SSW (Synchronous Spacewarp)** is Virtual Desktop's own frame synthesiser: when the PC app runs
  below the headset refresh it halves the app's rate and fills the gaps with motion-estimated frames on the Quest's
  Adreno GPU (Qualcomm / VD developer blog) `[REF]`. The community guide lists it as "on / auto / off" in the headset
  app's **Streaming** tab `[REF]`.
- AFW is itself a frame synthesiser that needs the game at the full refresh, one eye per frame. PureDark's release
  advice for his AFW is explicit: **disable ASW / SSW / Motion Smoothing** - a runtime-side spacewarp halves the engine
  fps and defeats AFW `[REF notes §2.10]`. With SSW on "auto", every dip under 72 makes VD drop the game to 36 and
  synthesise - which looks like AFW stopped working and doubles the latency the pose lead has to predict.
- **Set SSW = Off** (Streaming tab -> Synchronous Spacewarp). Not "Auto". `[REF + INFERENCE]`

## 2. Refresh rate: stay at 72 Hz for now, try 90 after the pacing fix

- PureDark: "aim for 90 fps with AFW, not 72" and "you can get there if you already reach 45-50 fps before enabling it"
  `[REF beta.1 notes]`. Same-frame GoTVR runs 50-58 pairs/s `[LOG u0255 / BUGLOG 0.22.42]`, so 90 one-eye renders/s is
  within reach **once the game renders exactly one eye per display frame** (handoff §3.1). Until then, 90 Hz just gives
  the unpaced game a higher target it will overshoot (116 renders/s) with the same waste.
- The mod can ask the runtime for a rate: `xr_display_hz` in gotvr.ini (0 = the runtime's own) `[CODE README options]`.
  Leave it 0 and set the rate in Virtual Desktop's Streaming tab (**VR frame rate** 72 / 90) so VD's encoder and the
  runtime agree `[INFERENCE]`.
- With the no-build check from the handoff (`xr_game_fps_cap=36`, `xr_game_fps_adaptive=0`): 36 "pairs" = 72 ticks =
  one render per 72 Hz frame. If you move VD to 90 Hz, use `xr_game_fps_cap=45` for the same test. `[CODE L2311, L437-448]`

## 3. Latency settings (they feed the pose lead)

The host measures how late each image reaches the display and predicts the pose that far ahead (`leadNote`,
`pose_lead_ms=auto`) `[CODE host L474-489]`. Anything that adds streaming latency makes the prediction longer and the
wobble worse, so trim what you can:
- **Video buffering: Off** in the Streaming tab - commenters in the VD guide report a large latency drop `[REF]`.
- **Sliced encoding: On** (advanced options) - the one advanced option the guide recommends; it cuts encode latency `[REF]`.
- **Codec:** AV1 or H.264 on Quest 3 (the guide: H.264 for lowest latency, AV1 for quality) `[REF]`. Bitrate as high as
  your Wi-Fi 6 link holds without stutter.
- **Streamer app: OpenXR runtime = VDXR** (not Automatic, which may route through SteamVR) `[REF]`. The mod already runs
  through VDXR in your logs.
- **Boost game priority:** the guide's author keeps it off `[REF]`; with the GoTVRHost compositor sharing the GPU with
  the game, a boosted game process starves the host (BUGLOG 0.18.62) `[LOG]` - keep it **off**.

## 4. Nothing else on the VD side

AFW is composed inside GoTVRHost before the frame reaches VD; VD only encodes the two eye images it is given. Sharpening,
colour vibrance, VR graphics quality and the desktop mirroring options change nothing about AFW itself `[INFERENCE]`.
What VD cannot do is fix the pacing: that is the game/host change in `AFW_PERF_AND_WOBBLE_HANDOFF.md` §3.1.

## 5. Checklist

| Where | Setting | Value |
|---|---|---|
| Quest VD app -> Streaming | Synchronous Spacewarp | **Off** |
| Quest VD app -> Streaming | VR frame rate | 72 now; 90 after the pacing fix |
| Quest VD app -> Streaming | Video buffering | Off |
| Quest VD app -> Streaming -> Advanced | Sliced encoding | On |
| Streamer (PC) | OpenXR runtime | VDXR |
| Streamer (PC) | Boost game priority | Off |
| gotvr.ini | xr_display_hz | 0 (let VD set it) |
| gotvr.ini (test only) | xr_game_fps_cap / xr_game_fps_adaptive | 36 / 0 at 72 Hz (45 / 0 at 90 Hz) |
| gotvr.ini (test only) | pose_lead_ms | 35 until leadNote runs in AFW |

## 6. Sources
- Virtual Desktop setup guide (option names, SSW on/auto/off, VDXR, sliced encoding, buffering comment): https://nyc1.lr.ggtyler.dev/r/QuestPiracy/comments/1bd9uwh/2024_updated_guide_virtual_desktop_setup_settings
- Qualcomm / Virtual Desktop, "A Virtual Boost in VR Rendering Performance with Synchronous Space Warp": https://www.qualcomm.com/developer/blog/2022/09/virtual-boost-vr-rendering-performance-synchronous-space-warp
- PureDark RE9 AFW beta.1 notes (90 Hz target, 45-50 fps prerequisite): https://newreleases.io/project/github/PureDark/REFramework/release/RE9_AFW_v1.0-beta.1
- MSFS forum, Quest 3 + VD judder thread (SSW / buffering experience): https://forums.flightsimulator.com/t/update-quest-3-msfs2020-struggling-with-stutter-judder-despite-high-end-pc-read-this/704653
- r/virtualreality, reducing Virtual Desktop latency: https://lr.eu.psf.lt/r/virtualreality/comments/1bsl5iq/how_do_i_reduce_virtual_desktop_latency_using
