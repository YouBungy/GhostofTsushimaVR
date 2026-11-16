# Headset test list (GoTVR 0.22.161 / GoTVRHost 0.18.35)

Installed: `xinput1_4.dll` 0.22.161 (md5 9ee6ff92...), `GoTVR\GoTVRHost.exe` 0.18.35_e (md5 20bd980c...); your `gotvr.ini` is as you left it
(md5 da402e30...). Send `gotvr.log` and `host.log` after the session. Details: BUGLOG "Stereo master plan, second pass" and "AER fog / smoke".

## 1. AER: fog and smoke the same in both eyes - new, on by default
Before: in alternate-eye each eye blended the OTHER eye's volumetric fog history, so fog banks and smoke sat where the other eye saw them
(left of the fire in the left eye, right of it in the right eye, moving with your head). Now each eye keeps its own (`fog_per_eye_aer=1`,
with your existing `fog_per_eye=1`). Measured in the simulator: the eyes' fog mismatch 6.1-6.6 with it, 10.8-17.5 without.
- [ ] **The campfire at the enemy camp at night:** the smoke over the fire in one place for both eyes, not doubled left / right.
- [ ] **Fog banks / mist in the forest:** steady in depth, no "swimming" between the eyes when you turn your head.
- [ ] **Cost:** no new stutter (the fix copies the fog volumes per eye, as same-frame already does).
- [ ] If something looks worse: `fog_per_eye_aer=0` in `gotvr.ini` puts the old behaviour back.
- [ ] If smoke PARTICLES (the puffs, embers) still differ per eye while the fog is right, say so - that is S2 (next), not the fog.

## 2. Optional: the cheap pair late warp (S6) on your PC - off by default
Its real GPU price is now ~0.12-0.2 ms (budget 0.5). Set `pair_late_warp=1`, play 2 minutes, set it back to 0.
- [ ] Judder on head translation (leaning, sidestepping) lower than without it?
- [ ] Nothing that looks wrong round your hands or near objects.
