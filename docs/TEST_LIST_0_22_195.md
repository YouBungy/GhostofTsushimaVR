# TEST LIST 0.22.195 / GoTVRHost 0.18.77 - your headset (branch `night-20261104`, 2026-11-06 09:40 ET)

**Installed on your PC (the game was closed while installing; each file read back):**

| File | Version | md5 |
|---|---|---|
| xinput1_4.dll | GoTVR 0.22.195 (shared v33; `afw_hero_mask` default 1; `vr_level_roll` default 1; the transparents layer runs under resolve 3) | f6d6c78fa73c379e1b2945bd5afbb143 |
| GoTVR\GoTVRHost.exe | GoTVRHost 0.18.77 (resolve 3; `afw_late_warp` 0; the mixed seed mesh `afw_r3_grid` 3; the edge rescue only where needed; every present accounted) | 4f422f6e43b8fa897181ba77a251513d |
| GoTVR\gotvr.ini | **your INI set up for AFW as the default** (below) | 03f957c64ec23f31911e751933137f65 |

**Your INI against yesterday's (owner_ini_20261105_r3, b5f3cacd...) - nothing else changed:**

| Key | Was | Now | Why |
|---|---|---|---|
| `vr_afw` | 0 | **1** | AFW on from the start (Ctrl+Alt+W still switches it live) |
| `afw_late_warp` | 1 | **0** | A: the jumps in both eyes; 0 is smoother and 3.4 ms cheaper a frame (BUGLOG 08:20) |
| `afw_hero_mask` | - | **1** | B: the drawn hand mask from session start |
| `afw_r3_grid` | - | **3** | B: grid 2 where your hands are, 4 elsewhere |
| `afw_other_trans` | 0 | **1** | C: the warped eye's rain / sparks / smoke re-rendered and laid over it |
| `vr_level_roll` / `_v` | 0 / 2 | **1 / 3** | N9: the daylight, dusk and night census showed no cut and no wedge |

`afw_resolve=3`, `vr_same_frame=0`, `xr=4`, `afw_native_hands=0` were already right. No simulator line (the headset's runtime is used).
The DLL appends six combat keys with their defaults when it first runs (dlss_hero_bias, enemy_open_after_parry_ms / _hits,
enemy_stunlock_plan_wait_ms, enemy_dying_hp_fallback, enemy_attack_invulnerable) - that is the DLL filling in defaults, not a change.

## 1. The jump in both eyes (A) - the first thing to look at
- Turn your head slowly left and right for 30 s, then quickly. **Does the picture still jump every few frames in both eyes?**
- If it does: write `afw_pres_dump 1` into `GoTVR\hostlive.txt` right after a jump (needs `afw_live_keys=1` in the INI) - it writes
  `GoTVR\presents_1.txt`, the last 256 presents with their sources and poses. That is R3-5's capture; I find the odd present from it.
- If the late warp was hiding something you liked (less smear on fast turns), Ctrl+Alt+B toggles it live for an A / B.

## 2. Hands (B)
- Move your hands in front of you, slowly and fast, close to your face and at arm's length.
- **Ghost streaks behind the forearm and blade? Blocky (stair-stepped) hand edges?** Both should be gone or much smaller than last night.
- The cost: +1.3 ms of GPU per warp against grid 4 (seeds 2.45 vs 1.12 ms). If you feel it in the frame rate, `afw_r3_grid=4` puts it back
  (blocky edges return).

## 3. Rain and particles (C)
- In rain (or near fire / sparks / smoke), close one eye then the other. **Is there about the same amount of rain in each eye?**
- Your INI is alternating (no `afw_fixed_eye` line). With `afw_fixed_eye=1` (or Ctrl+Alt+A) the RIGHT eye is the warped one - try it too.
- Not proven yet: the simulator's rain stopped before the counted shots. The layer ran in every window (815-883 composites per 10 s).
- If the game ever stops the layer after a fault it writes `afw_other_trans_faulted=1` into your INI; set it back to 0 to try again.

## 4. Head roll (N9)
- Tilt your head sideways (ear to shoulder) under trees in daylight. **Do shadows cut or change in the corners? Black wedges?**
- Smoke / fog / particles should stay upright when you tilt. `vr_level_roll=0` turns it off.

## 5. General
- Frame rate: AFW warns in host.log (RATE WARNING) when the game makes under 90 % of the headset's frames. In the simulator it made
  58-75 % at your render size; the headset will tell. `render_size` lower is the lever.
- Anything strange: send `GoTVR\gotvr.log` and `GoTVR\host.log` (and presents_N.txt if you made one).

## Not done tonight (in BUGLOG)
- C's rain gate (streak count within 15 %) - needs rain in the simulator or your eyes (item 3).
- R3-8's 4 ms per warp: now ~5.5-6.5 ms with the mixed mesh; next steps are a cheaper fine seed pass (a per-cell foreground flag map) and
  the compose (4.3 of 4.6 maps per pixel are the two main refinements).
- A per-pass log of which frustum each pass reads for the head roll (by reading the shadows and culling take the injected projection).
- Audit 0421 findings 4, 11, 12 (evidence files for grid 4's hero numbers; the "same picture" pair; a perf cell for the head roll).
