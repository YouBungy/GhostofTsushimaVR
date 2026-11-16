# Movement, comfort and non-sword interactions: lessons for GoTVR (2026-10-23)

Many pages were thin or qualitative. Horse riding, standoff mechanics and bow-haptics numbers could not be sourced (see end).
"Inference" marks the researcher's own reasoning.

## 1. Forced movement (lunges, grapple pulls, camera pushes)

**Batman: Arkham Shadow is the closest precedent for the combat lunge.**
- Punches act as the main movement; swings become lunges toward enemies; a counterattack snap-turns you to face an off-screen enemy.
  https://roadtovr.com/batman-arkham-shadow-vr-review-meta-quest-3s/ rates comfort 7/10, hour-plus sessions comfortable, crediting
  "intentionally smooth" grapples, lunges and glides.
- No teleport or dash: developers say teleport would break combat flow; players stay in one place for the slow-motion fights.
  https://www.androidcentral.com/gaming/virtual-reality/batman-arkham-shadow-gameplay-story-interview
- Boss design kept action in front of the player and avoided attacks from off-screen.
  https://roadtovr.com/batman-arkham-shadow-behind-the-scenes-insights-artwork-from-camouflaj/
- Asgard's Wrath 2 also has no teleport "for combat reasons"; tunneling is optional; a high-sensitivity reviewer was fine without it
  for ~1.5 h. https://uploadvr.com/asgards-wrath-2-hands-on-impressiosn

**Meta guidance for scripted camera movement** https://developers.meta.com/horizon/design/locomotion-comfort-usability/
- Scripted movement and world pulling can trigger vection. For forced movement, show a visible avatar moving ahead along the camera's
  path and decelerating smoothly so the movement is predictable.
- Keep accelerations brief and infrequent; quantized velocity (instant stopped/walk/run switches) shortens perceived acceleration.
- Soft camera collisions that slow the camera before it stops; stable camera elevation relative to ground; crouch/stand transitions
  brief but not instant; blinks come with spatial sound. Reference speeds: 1.4 m/s walking, 2.8 m/s running.

**GoTVR lunge against these numbers (inference):** 25 cm in at most 0.45 s averages ~0.56 m/s, well below walking speed. The risk is the
acceleration/deceleration edges, not the speed: use an ease-in/ease-out curve instead of a stick step.

**Dash studies:** a 2026 Quest 2 study compared teleport, 3 m/s dash with no mid-flight control, and a combined mode; cybersickness
was very low with no significant difference between modes. Only 18 participants, seated, sparse scene: weak evidence that a short,
fixed-speed, uncontrollable dash is tolerable. https://www.frontiersin.org/journals/virtual-reality/articles/10.3389/frvir.2026.1760619/full

**Hit reactions without moving the camera:** no sourced technique. Meta's soft collisions / visible avatar are the nearest. Substituting
a vignette pulse, haptics and audio for a camera shove is the researcher's inference.

## 2. Snap turn
- Meta lists fixed increments of 15, 30, 45, 90, 180 degrees as options; smooth turning should be opt-in (Meta page above).
- Carleton study (Graphics Interface 2018) https://www.csit.carleton.ca/~rteather/pdfs/GI_2018_viewpoint_snapping.pdf : viewpoint
  snapping used 22.5-degree steps; authors found 45 degrees disorienting and cite 30 degrees as Oculus guidance; each fade transition
  ~800 ms; 28 participants (14 per group), mean SSQ 29.8 with snapping vs 48.1 without (~40% lower, p = 0.026); no significant
  difference in presence or error rate; authors call it preliminary. The 800 ms is that study's fade, not a snap-turn standard.
- Pointing vs leaning study: snap turn at 11.25 degrees per step gave low sickness (means below 1.5 on 0-10) but had no baseline
  condition. https://arxiv.org/pdf/2406.14212
- Alyx renamed "Quick turn" to "Snap Turn", added continuous turn in patch 1.1, and an option to disable controller turning; angles not
  stated. https://www.engadget.com/2020-03-24-half-life-alyx-smooth-turn.html

## 3. Crouch, height, seated
- Alyx: in-game height matched real height; hard-to-reproduce bugs came mostly from taller staff; fix was a standard minimum body size
  during teleports, plus guaranteeing a valid destination body position and viable path. Early builds made players duck before
  teleporting past obstacles and players missed obstacles because they watched the destination.
  https://www.pcgamer.com/uk/half-life-alyxs-movement-system-was-changed-because-tall-testers-kept-getting-stuck/
  Seated mode and an artificial (button) crouch: https://roadtovr.com/vr-comfort-settings-checklist-glossary-developers-players/
- Arkham Shadow offers adjustable player height and both real and artificial crouch (Road to VR review above).
- Meta: default camera height to the system-reported player height; let players choose seated/standing early.
- **Lesson for GoTVR physical crouch:** do not let the real player's height decide the collider size; use a fixed minimum body size and
  offer a button crouch for people who cannot crouch physically.
- RE4 VR: smooth/snap movement, room-scale/teleport, standing/sitting, a click wheel as an alternative to grabbing gear from the body;
  cutscenes on a theatre-style screen (matches GoTVR's theatre). https://www.nme.com/features/armature-studio-on-bringing-resident-evil-4-to-vr-3074898

## 4. Room-scale vs stick reconciliation
No source describes how any game reconciles physical offset with stick drive. Related ideas from Cloudhead's The Gallery history:
persistent play-bounds visuals as a stable peripheral reference reduce vection; blink duration scales with distance, with foot foley so
players hear themselves move. https://roadtovr.com/cloudhead-games-lessons-learned-five-years-vr-locomotion-experiments/3/

## 5. Archery
- Skyrim VR "Seamless Arrow Nocking" defaults https://www.nexusmods.com/skyrimspecialedition/mods/117254 :
  `fArrowDistanceToNock` 18 (max distance between arrow snap node and wand to allow nocking); `fArrowDistanceToFire` 18 (min draw
  distance before an arrow can fire); units not stated (centimetres unverified). The mod removes the second button press: hold the
  arrow-equip button near the bow to start drawing, release to fire. `iGracePeriod` 500 ms filters brief accidental button releases
  while holding an arrow (not while drawn). Releasing before the minimum draw cancels the shot. Optional stamina inhibitor blocks bow
  use at low stamina with vibration/sound/visual feedback; a draw in progress is not cancelled.
- Delayed Arrows VR: arrow re-equip delay 2 s at skill 0, 1 s at skill 100, 0.7 s with the Quick Shot perk.
  https://www.nexusmods.com/skyrimspecialedition/mods/20576
- GoTVR's 0.35 m engage / 0.30 m pull (from BotW BetterVR) are in the same range as Skyrim's 18 if that unit is centimetres (unverified).

## 6. Slow-motion focus
- Arkham Shadow took time dilation from Superhot VR for deliberate slow-motion combat (Android Central link above).
- Nouhi et al. 2024 conference paper on time dilation in VR (pp. 150-155): presence similar to normal play, lower sickness, similar
  performance; sample size and statistics unavailable (full text restricted). https://knowledge.lancashire.ac.uk/id/eprint/51053/
- Keeping head tracking at real time while only the world slows is the researcher's inference; no source found.

## 7. Throwing
- Sairento https://steamcommunity.com/app/555880/discussions/0/1742231705668359013 : dev says projectiles are released with the
  controller's velocity; players find release timing the main problem; a forward "punch" release works better than an arcing
  "frisbee" throw; suggestions: release on hand acceleration (a flick) or an adjustable trigger threshold; one player suggests
  increasing aim-assist *strength*, not *distance*, and throwing several projectiles so one lands where expected.
- Release-point study https://www.eecs.ucf.edu/~jjl/pubs/gi24-16final.pdf : 30 participants, three object types. Automatic release from
  a wrist-mounted tracker had the lowest error (1.053 m) vs 1.179 m controller-hold release and 1.219 m controller threshold. No aim
  assist described. Controller Hold was favourite of 53.33%. Thresholds were scaled to arm length (directly usable for a flick-release
  threshold).

## 8. Climbing and traversal
- Alyx ladder hand-pose settings (units not stated): min distance 4, max distance 6, distance bias 0.3, disengage distance 16. Manual
  climbing needs the grabbing hand to leave the trigger volume each time; trigger should be ~3 units larger than the ladder.
  https://developer.valvesoftware.com/wiki/Half-Life:_Alyx_Workshop_Tools/Level_Design/Ladders
- Arkham Shadow: mantling/climbing through grates default to the thumbstick, optional immersive reach-up version.
- Crytek's The Climb https://gamedeveloper.com/design/how-i-the-climb-i-helped-crytek-get-a-firm-handhold-on-vr : disembodied hands with
  wrists and gauntlets worked better than full-body IK arms (which blocked the view); hands can stretch slightly beyond 1:1;
  context-driven hand repositioning when the player turned made hands pop up oddly.
- Lone Echo: GDC talk on procedural hand animation for arbitrary surfaces; no details on the page.
  https://www.gdcvault.com/play/1024240/It-s-All-in-the

## 9. Grapple
Arkham Shadow's grapnel: look at a target and press A; holding A auto-faces you forward; the pull was comfortable and can also pull
enemies to you; reviewer wanted a more immersive trigger. Gliding starts with a physical cape-pull gesture. (Road to VR review above.)

## 10. UI
- Meta hand-UI guidance https://developers.meta.com/horizon/design/hands-ui-best-practices/ (written for hand tracking; may not transfer
  exactly to controllers): do not anchor interactive menus to the wrist (they shift while the other hand pokes); a menu that spawns when
  you look at your palm is fine if it stays static in world space afterward; primary/complex actions in front of the user; poke distance
  42-46 cm; ray distance ~0.8-3 m, nothing closer than 0.8 m, avoid 0.5-0.8 m; minimum spacing between interactables 12 mm; hit targets
  at least 2.5-3 degrees.
- Alyx ammo displays are diegetic (segmented on pistol, numeric on shotgun, radial on SMG).
  https://roadtovr.com/these-details-make-half-life-alyx-unlike-any-other-vr-game-inside-xr-design/2/
- GoTVR's forearm health gauge is read-only, so it avoids the poke problem.

## 11. Haptics and audio
- Meta haptics https://developers.meta.com/horizon/design/haptics-system/ : Success = two events over 175 ms, ramping up; Warning = two
  events over 150 ms, ramping down; Release = grab pattern at lower amplitude/frequency; Hover = a single short transient. No bow-draw
  numbers.
- Alyx audio https://www.asoundeffect.com/half-life-alyx-vr-sound/ : scripted sounds for arm/body movement, footsteps and landings sell
  presence (testers asked for louder landings); simple sources sound non-positional so grit was added so HRTF could place them;
  gunshots used four layers (head, body, LFE, tail), LFE and tail skipping HRTF; ambience four fixed-rotation channels.
- Alyx footsteps/landings: volume and timing change with distance moved; louder sound for high-to-low teleports.
  https://uploadvr.com/valve-deep-dive-locomotion/

## Could not verify
Horse/mount riding in VR (Red Dead VR, Skyrim VR, Zelda VR, Asgard's Wrath 2 mounts); standoff/duel mechanics; bow-draw haptic
parameters; kunai auto-lock numbers; Blade & Sorcery throw behaviour; rest frames and horizon locks beyond Meta's persistent-bounds
mention; RE4 VR vignette values.

## Ranked top 8 for GoTVR
1. **Ease-in/ease-out lunge with a visible direction cue (S).** Smoothed velocity curve for the 25 cm step; snap-turn toward an
   off-screen counter target (Arkham Shadow); vignette pulse + haptics for hit reactions instead of a camera push.
2. **Snap turn default 22.5-30 degrees, optional ~800 ms fade (S).** Never default to 45 degrees.
3. **Bow auto-nock with a grace period (S).** Hold a grip near the right shoulder, 500 ms grace for accidental releases, cancel the
   shot if released before the minimum draw.
4. **Kunai release (M).** Flick/acceleration release or an adjustable threshold scaled to arm length; increase assist strength rather
   than assist distance.
5. **Focus slow-motion (M).** Dilate the world while head tracking stays real-time (inference).
6. **Grapple (M).** Look-target + button, auto-face forward during the pull, smooth decelerating arrival.
7. **HUD placement (S).** Forearm gauge read-only; hand-to-head full HUD at 0.8 m or more, locked in world space once shown.
8. **Traversal hand snapping and fixed-size crouch body (M).** Min/max distance pair plus a larger disengage distance for handholds;
   fixed minimum body size for the crouching collider.
Audio add-on (S): body sounds for steps and landings; grit on simple sounds so they spatialise.

## Fit with GoTVR's existing work (added by the compiler)
- ROADMAP already has bow numbers from BetterVR, HIGGS release velocity for the kunai, snap turn default, and a forearm HUD plan; this
  file mainly adds comfort tuning (lunge easing, snap angle), a nock grace period, and crouch/collider policy.
