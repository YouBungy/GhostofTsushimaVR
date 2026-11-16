# GoTVR research findings (written 2026-10-23)

For any Claude chat picking this up: read this file first, then the numbered topic files.

## What the mod is (snapshot taken from the mod folder, README at v0.18.82)
- GoTVR: reverse-engineered, first-person, native-stereo VR mod for **Ghost of Tsushima DIRECTOR'S CUT** (Steam, PC).
  Closed retail binary (Sucker Punch engine + Nixxes D3D12 layer, Streamline/DLSS/FSR3/XeSS, Wwise). Single-player only.
- Delivery: `xinput1_4.dll` proxy injected into the game + `GoTVRHost.exe` (separate process that owns OpenXR). Quest 3 via
  Virtual Desktop (VDXR), SteamVR secondary.
- Done: synchronized stereo (both eyes same frame, `xr=4`), per-eye occlusion/TAA history, square per-eye render + 16:9 UI layer,
  theatre screen for cutscenes, first-person head anchor with head hidden, FBIK arms/clavicle reach/fingers, controllers + rumble,
  snap turn, item wheel, 3D audio phase 1, forearm HUD work, physical katana (blade sweep -> game's HandleHit with a copied hit
  template), draw/sheathe at the hip, two-hand grip, weight as spring-damper, swing step/lunge, block/parry via the game's own
  outcome table (`parry_engine=signal|outcome`), red/blue glint classification of enemy attacks.
- Open / planned: bow, kunai, blowgun, grapple, horse, traversal handoff, standoff, finishers on crawlers only, heavenly strike /
  dance of wrath, room-scale moving the real character, hand colliders, see-through arm ghosting per eye, DLSS in VR, depth layer
  for Spacewarp, logging cost, shader cache, launcher, defaults, third-person toggle, sounds (sheathe/swish).
- Key files in the mod folder: `README.md` (state), `DESIGN_DOC.txt` (owner's design + parameter lists), `CONTROL_SCHEME.txt`,
  `EXTRANEOUS_ROADMAP.txt`, `docs/ROADMAP.md`, `docs/COMBAT_FINDINGS.md` (hit message layout, HandleHit), `docs/MELEE_REFERENCES.md`
  (earlier research: Bloodborne VR, God of War VR, BotW BetterVR, Skyrim mods, B&S weight, etc.), `docs/FBIK.md`, `mod/src/*.h`.
- Working rules from the owner's docs: one input/state channel owned at a time; prove flat before headset; deliver damage through the
  game's own functions; every feature behind its own ini switch; never ship a cost without a measured fix; no game files in the repo.

## Already researched before this folder (do not redo)
Bloodborne VR (shadPS4), God of War VR mod, BotW BetterVR, FRIK, HIGGS, Skyrim VR PPWC/Valhalla/VRInput defaults, Until You Fall,
Asgard's Wrath, Blade & Sorcery spring/damper + Improved Collisions, Meta haptics, GTFO VR, FEAR VR, the VR modding playbook.

## Files in this folder
See `INDEX.md`.

## Caveat
Findings come from web research by sub-agents; numbers are as reported by the cited sources and were not tested in GoTVR.
Anything marked "unverified" should be treated as a lead, not a fact.
