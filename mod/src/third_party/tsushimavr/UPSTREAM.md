# Tsushima VR contact smoothing

`TouchBuzz.h` and `LICENSE` are unchanged copies from
[endynamoo/tsushimavr, revision 9ddd89e7c23edc17d029be7d778239dab74da671](https://github.com/endynamoo/tsushimavr/tree/9ddd89e7c23edc17d029be7d778239dab74da671).
Original path: `src/game/TouchBuzz.h`. Copyright (c) 2026 endynamoo, MIT.

`contact_feedback::BatchGate::stepAt` invokes `tsv::touchbuzz::Hand::Update`
for sustained accepted material sliding, retaining its 30 ms exponential
smoothing, valid-time check, bounded level and .005 deadband.
The input/output is normalized to the existing .16 scrape-channel ceiling;
the .005 deadband is therefore .0008 in that channel. The separate motor
deadband stays at .005. This preserves gentle sliding across blade seams.
Contact release
and rest explicitly reset the filter: no trailing buzz at rest. Impact onsets,
normal-speed thresholds, per-surface episodes and cooldown remain separate.
The upstream proximity/penetration function `Strength` is unused: controller
pressure alone must not generate continuous vibration in this mod.

Other source comparisons (no code copied):

- [Cyberpunk VR 6347b27564da13a8d14002426c177dc8d2e07a54, Haptics.cpp](https://github.com/dariulone/cyberpunk-vr-port/blob/6347b27564da13a8d14002426c177dc8d2e07a54/src/Runtimes/Haptics.cpp):
  one per-hand envelope with priority arbitration; preserve stronger feedback
  instead of adding amplitudes. Its hand collision script uses an event click,
  not a transferable measured drag curve. No Cyberpunk source is vendored here.
- [HIGGS 93bf67b1bc4c4a11a20ccaef0d5012781d0d7eee, physics.cpp](https://github.com/adamhynek/higgs/blob/93bf67b1bc4c4a11a20ccaef0d5012781d0d7eee/src/physics.cpp):
  native accepted contacts, speed gating, persistent collider identity and
  first-contact feedback. GPL-3.0; no HIGGS source is copied or translated here.
  Its `HapticsManager::Loop` selects the last queued event, not the strongest;
  this port deliberately keeps its existing maximum-strength arbitration so
  a later gentle palm contact cannot mask a blade impact. HIGGS's intensity
  also includes measured rigid-body mass, which our accepted contact does not
  provide; do not invent that input or copy its Havok-specific equation.

Palm impact remains half katana amplitude; its sustained sliding input is
35% of the katana input. Multiple accepted contacts select their strongest
feedback and do not sum pulses. Headset feel still requires owner acceptance.
