# Lessons from other VR melee / fighting games for GoTVR (2026-10-23)

No other motion-controller Ghost of Tsushima VR mod was found. Several sources were thin and gave no numbers; those are flagged.
`Inference` marks the researcher's own reasoning, not a sourced fact.

## 1. Existing Ghost of Tsushima VR attempts

- **Luke Ross's mod:** stereo 3D + 6DoF head tracking, but "relies solely on gamepad controls", no motion-control support. Ross says
  studios fear redesigning around hand controls. Native vs injected and other limits unverified.
  https://mixed-news.com/en/new-vr-mod-ghost-of-tsushima-now-also-playable-in-vr/
- **Same author's Elden Ring mod:** melee does not track the controllers; scripted camera moves such as rolls keep the view tied to the
  real head so the horizon stays level. A comfort reference for GoT's scripted dodges and finishers. https://roadtovr.com/?p=171025
- **2020 fan physical katana controller:** a swing triggered a light attack; trigger held during an upward swing gave a parry; holding
  heavy-attack while drawing worked for standoffs. Author noted **parry latency was a problem**. The only source on mapping physical
  swings to GoT parry timing. https://www.playstationlifestyle.net/2020/08/21/ghost-of-tsushima-katana-controller-mod/

## 2. Hit detection and anti-waggle

**Thrill of the Fight (boxing)**
- Auto-adjusts to "how hard it sees you hitting for"; light/hard judged relative to the player's own range.
  https://steamcommunity.com/app/494150/discussions/0/1694920442954472503
- The auto-calibrator **weakens repeated backhands** so they cannot be spammed; the developer admits fist-hammering needed stronger
  detection and asked for video to find a motion "tell" (same thread).
- TotF2 dev: "spammers" who flail without defending are the biggest pain point; plans to study behaviour that departs from real boxing.
  https://www.uploadvr.com/the-thrill-of-the-fight-2-ian-fitz-interview-early-access-impressions/
- Each punch is judged on hit location, force and swing direction. https://uploadvr.com/thrill-fight-boxing-quest/
- Inference: calibrate the 3-12 m/s tip-speed range per player; decay damage on repeated same-axis oscillation.

**Beat Saber scoring (2019 numbers, since tweaked)**
- Ideal swing arc 100 degrees before the cut and 60 after, up to 100 points; centre-hit adds up to 15 (115 max per note).
  https://roadtovr.com/beat-saber-studio-shows-get-highest-score-new-video/
- Scoring rewards broad arcs and even cuts, not timing. https://roadtovr.com/beat-saber-instructed-motion-until-you-fall-inside-xr-design/
- Inference: requiring angular travel before contact and rewarding follow-through is a natural waggle filter.

**The Walking Dead: Saints & Sinners (Unreal)**
- Stabs use a "greatly enlarged" collision volume at the weapon tip; a stab starts only with "sufficient velocity normal to that
  surface" (no number given). Weapons use special collider geometry defining which parts deal damage and from which angles. Full stab
  damage applies only when the blade is fully inserted; a separate curve governs withdrawal.
  https://www.unrealengine.com/tech-blog/skydance-interactive-shows-how-it-injected-vr-physicality-and-melee-combat-in-the-walking-dead-saints-sinners

**Blade & Sorcery**
- A light tap does nothing, hard thrusts pierce; damage is "context specific" (dagger to head lethal, to shin only slows).
  https://uploadvr.com/hands-on-with-blade-sorcerys-brutally-realistic-vr-combat-system/
- A player-found JSON value `penetrationToughness: 0.3` appears to set the penetration threshold globally; players report cuts often
  register as chops unless the blade is drawn across the skin (anecdotal).
  https://steamcommunity.com/app/629730/discussions/1/1814296273133353033
- Official slice/pierce/blunt velocity and edge-alignment rules could not be verified (docs page returned nothing).

**Mount & Blade Bannerlord:** three damage types (blunt, pierce, cut); one weapon can switch type by attack; cut best on light armour,
pierce on heavy, blunt consistent. No numbers. https://www.gamebanshee.com/k46kc

## 3. Parry / deflect when the AI does not know about your sword

- **Skydance's Behemoth:** parry = holding your sword in the direction of the incoming strike; enemy staggers open; **no artificial
  timing windows**; some enemies have unblockable moves the player must watch for.
  https://roadtovr.com/skydances-behemoth-review-quest-3-psvr-2-steam/
- **Swords of Gargantua:** every swing blockable; a successful block knocks the enemy back slightly, opening a counter. One reviewer
  found blocking inconsistent and impact feedback unclear. https://uploadvr.com/swords-of-gargantua-is-the-closest-vr-has-gotten-to-dark-souls-yet/
- **Vader Immortal:** bots telegraph with lights or distinctive movements; one saber blocks and deflects beams; an enemy dies to a
  single swipe after it has swung. https://uploadvr.com/vader-immortal-lightsaber-hands-on/
- **Until You Fall:** defined attack phases with clear block windows; a shield break opens a damage window so the payoff feels earned.
  https://roadtovr.com/beat-saber-instructed-motion-until-you-fall-inside-xr-design/
- **Touché (research):** a data-driven character blocks a VR user's sword attacks using mocap + an ML model; designers request
  "blocking" without spatial parameters. Research system, not directly implementable on a closed binary. https://paper.nweon.com/?p=1919

## 4. Making canned animations feel reactive

- Saints & Sinners layers an **upper-body active ragdoll** for small contacts that do not merit a full hit reaction; larger hits
  trigger hit reactions or knockdowns; wound shading and reactions vary by weapon (Epic link above).
- Thrill of the Fight's stun is a full-screen flash, but playtesters ignored it and kept attacking. A cue alone is not enough: the
  state must mechanically cost the player who ignores it (reduced damage dealt, increased damage taken). (UploadVR TotF2 link above.)

## 5. Fatigue and stamina

- **Boneworks:** physics play strains the body; "what looks cool in VR often doesn't feel cool"; compared to Sprint Vector; aimed for
  one-to-two-hour sessions. https://gamesbeat.com/how-boneworks-turns-your-body-into-its-key-mechanic/
- **Behemoth:** auto-regenerating stamina bar limits continuous smashing/dashing; sword is two-handed.
- **Thrill of the Fight:** stamina punishes volume; full-out fights drain it in about two matches; kneeling is a visible fatigue tell.
- **Arm-fatigue model (Consumed Endurance / NICER):** exertion below 15% of maximum strength is sustainable indefinitely; the model
  under-predicts fatigue above shoulder height (roughly constant 90-135 degrees); NICER adds recovery at R = 0.04 per second, tested
  with 15 s breaks. https://arxiv.org/html/2406.08875v1
  Inference: the 2-charge budget could track arm elevation and recover during guard/rest postures.

## 6. Could not verify
Hit-stop in VR; official B&S edge-alignment/velocity thresholds; Sekiro/Nioh/Dark Souls VR attempts; sheath/draw design from other
games (only the katana-controller standoff mapping above); Gladius, Swordsman VR, Superhot, Pistol Whip; GORN design numbers.

## 7. Ranked ideas for GoTVR

1. **Per-player speed calibration + repeat-motion decay (S-M).** Normalize the 0.75x-1.1x tip-speed scaling to each player's observed
   range; decay damage on same-axis oscillation; require angular travel before contact (Beat Saber style).
2. **Direction-based parry with no precise timing window, plus a latency lookahead (M).** Predict blade-to-weapon contact a few frames
   early; the fan katana project's pain point was parry latency.
3. **Edge-aligned damage type (M).** Flat-of-blade check so flat hits are blunt: low damage, no stagger.
4. **Stagger/stun that bites mechanically (S).** After a parry or stagger give a guaranteed damage bonus window.
5. **Surface unblockable/heavy-attack tells in VR (S).** Haptic or audio cue for unblockable attacks (GoT red glint / blue glint).
6. **Fatigue model on the swing budget (S-M).** Charge cost by arm elevation, sub-15% effort floor free, ~0.04/s recovery at rest.
7. **Enlarged tip volume with a normal-velocity gate for thrusts (M).**
8. **Additive upper-body flinch on non-damaging contact (L).** Needs animation-system hooks in a closed binary.

## Fit with GoTVR's existing work (cross-reference, added by the compiler)
- Idea 5 ties to the already-built red/blue glint classification (README 0.18.80): the data exists, a cue to the player is the gap.
- Ideas 1 and 6 refine the existing tip-speed damage scaling and 2-charge swing budget (docs/MELEE_REFERENCES.md).
- Idea 2 fits the open `parry_engine=outcome` path; the "hold sword up to block" zone already exists, so direction matching would be an
  extension of that zone logic.
