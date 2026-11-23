/* GoTVR launcher catalog: headsets, controller layouts, player settings and the controls guide.
   Settings name the file, section and key they edit. Values always come from those live files (the owner profile only when
   gotvr.ini does not exist); nothing here is ever written as a default. Sources for every control: the mod's vrinput.h / xrinput.h /
   stance.h / ghost.h / throw.h, the [controls] section of gotvr.ini and docs/CONTROL_SCHEME.txt. */
(() => {
'use strict';

// ---------------------------------------------------------------- headsets
// panel: native pixels per eye (manufacturer / spec pages); hz: refresh rates the headset offers; scheme: its controllers.
window.GOTVR_HEADSETS = {
  quest3:  {name: 'Meta Quest 3', panel: [2064, 2208], hz: [72, 80, 90, 120], scheme: 'touch'},
  quest3s: {name: 'Meta Quest 3S', panel: [1832, 1920], hz: [72, 80, 90, 120], scheme: 'touch'},
  index:   {name: 'Valve Index', panel: [1440, 1600], hz: [80, 90, 120, 144], scheme: 'index'},
  frame:   {name: 'Steam Frame', panel: [2160, 2160], hz: [72, 80, 90, 120, 144], scheme: 'frame'},
  psvr2:   {name: 'PlayStation VR2', panel: [2000, 2040], hz: [90, 120], scheme: 'sense'},
  crystal: {name: 'Pimax Crystal / Crystal Light', panel: [2880, 2880], hz: [72, 90, 120], scheme: 'pimax'},
  crystalsuper: {name: 'Pimax Crystal Super', panel: [3840, 3840], hz: [72, 90], scheme: 'pimax'},
  dreamair:{name: 'Pimax Dream Air', panel: [3840, 3552], hz: [72, 90], scheme: 'pimax'},
  other:   {name: 'Other OpenXR headset', panel: null, hz: null, scheme: 'touch'},
};
// The supported headsets (owner, 16 Nov): Quest 3 / 3S, Valve Index, Steam Frame, PlayStation VR2, the Pimax Crystal and Dream Air series. Anything else is "Other".
window.GOTVR_HEADSET_ORDER = ['quest3', 'quest3s', 'index', 'frame', 'psvr2', 'crystal', 'crystalsuper', 'dreamair', 'other'];
// A name reported by Windows, the runtime or SteamVR -> headset id.
window.GOTVR_HEADSET_FROM_NAME = name => {
  const n = String(name || '').toLowerCase();
  if (/quest\s*3\s*s/.test(n)) return 'quest3s';
  if (/quest\s*3/.test(n)) return 'quest3';
  if (/dream\s*air/.test(n)) return 'dreamair';
  if (/crystal\s*super/.test(n)) return 'crystalsuper';
  if (/pimax.*crystal|crystal\s*light/.test(n)) return 'crystal';
  if (/steam\s*frame/.test(n)) return 'frame';
  if (/(playstation|ps)\s*vr\s*2|psvr\s*2/.test(n)) return 'psvr2';   // a full product name only: a bare "vr2" matched other peripherals (a Quest 3 read as a PS VR2)
  if (/valve\s*index|index\s*hmd/.test(n)) return 'index';
  if (/quest|oculus|meta/.test(n)) return 'quest3';
  return '';
};

// ---------------------------------------------------------------- controller layouts
// Canonical controls (the mod's Quest-style names): LX lower-left, LY upper-left, LM left menu, RA lower-right, RB upper-right,
// LT/RT triggers, LG/RG grips, LS/RS sticks, LSC/RSC stick clicks. Each layout says which physical control does that job.
window.GOTVR_SCHEMES = {
  touch: {name: 'Meta Touch controllers', labels: {LX: 'X', LY: 'Y', LM: 'Menu (≡)', RA: 'A', RB: 'B', LT: 'Left trigger', RT: 'Right trigger', LG: 'Left grip', RG: 'Right grip', LS: 'Left stick', RS: 'Right stick', LSC: 'Left stick click', RSC: 'Right stick click', RECENTER: 'Hold the Meta button'},
    note: 'The reference layout: the mod is designed on Quest 3 Touch Plus controllers. Quest 2 Touch controllers are the same.'},
  sense: {name: 'PlayStation VR2 Sense controllers', labels: {LX: '□ Square', LY: '△ Triangle', LM: 'Create', RA: '✕ Cross', RB: '○ Circle', LT: 'L2', RT: 'R2', LG: 'L1', RG: 'R1', LS: 'Left stick', RS: 'Right stick', LSC: 'L3 (left stick click)', RSC: 'R3 (right stick click)', RECENTER: 'Recenter in SteamVR, or F11'},
    note: 'Sense controllers have no OpenXR profile of their own: SteamVR presents them to games as Touch controllers, so Square and Triangle work as X and Y, Cross and Circle as A and B. If a button acts differently, change it in SteamVR → Settings → Controllers → Manage controller bindings → Ghost of Tsushima VR.'},
  index: {name: 'Valve Index controllers', labels: {LX: 'Left A (lower)', LY: 'Left B (upper)', LM: 'Left trackpad (press firmly)', RA: 'A (lower)', RB: 'B (upper)', LT: 'Left trigger', RT: 'Right trigger', LG: 'Left grip (squeeze the handle)', RG: 'Right grip (squeeze the handle)', LS: 'Left stick', RS: 'Right stick', LSC: 'Left stick click', RSC: 'Right stick click', RECENTER: 'Recenter in SteamVR, or F11'},
    note: 'The lower button works as Quest X / A and the upper as Y / B on each hand. Index has no menu button (its system button belongs to SteamVR), so the pause menu is a firm press of the left trackpad. The grips answer to a squeeze (their force sensor), not to a hand merely resting on them; Settings › Controls sets how hard.', needsNewHost: true},
  frame: {name: 'Steam Frame controllers', labels: {LX: 'D-pad down', LY: 'D-pad up (or left / right)', LM: 'View', RA: 'A', RB: 'B (or X / Y)', LT: 'Left trigger', RT: 'Right trigger', LG: 'Left grip', RG: 'Right grip', LS: 'Left stick', RS: 'Right stick', LSC: 'Left stick click', RSC: 'Right stick click', RECENTER: 'Recenter in SteamVR, or F11'},
    note: 'Laid out the way SteamVR itself maps Touch games onto the Frame controller: the D-pad\'s bottom button is X and its other three are Y; View is the menu; A is A and the other three right buttons are B. The bumpers are free.', needsNewHost: true},
  pimax: {name: 'Pimax controllers', labels: {LX: 'X (lower left button)', LY: 'Y (upper left button)', LM: 'Menu: hold the left trigger + Y', RA: 'A (lower right button)', RB: 'B (upper right button)', LT: 'Left trigger', RT: 'Right trigger', LG: 'Left grip', RG: 'Right grip', LS: 'Left stick', RS: 'Right stick', LSC: 'Left stick click', RSC: 'Right stick click', RECENTER: 'Recenter in Pimax Play / SteamVR, or F11'},
    note: 'SteamVR presents Pimax\'s controllers to games as Index controllers, so the lower and upper buttons work as on Index. They have no trackpad, so the pause menu is a button hold: with nothing in your hands, hold the left trigger and Y (the upper left button) for two seconds (on by itself with SteamVR; otherwise turn on Pause menu by button hold under Settings › Controls). You can also give "Menu button" a button in SteamVR → Manage controller bindings → Ghost of Tsushima VR. If the grips do not answer, set Index / Steam Frame grip force to 0 there.'},
};
// What each canonical control does (summary for the diagram).
window.GOTVR_BUTTON_JOBS = {
  LX: 'Heal (tap) · item wheel (hold) · assassinate while the game offers it · with a ranged weapon: bow ↔ blowgun',
  LY: 'Chain assassination while the game offers one (no quick attack) · in menus: the game\'s Y · with the bow: half bow ↔ long bow',
  LM: 'Pause menu',
  RA: 'Jump',
  RB: 'Dodge · holding a throwable: next item',
  LT: 'Focus · standoff when offered · with the bow: Concentration',
  RT: 'Interact / pick up · with the katana: charge a heavy attack',
  LG: 'Grab: bow (left shoulder), sheath, throwables',
  RG: 'Grab: katana hilt, arrows (right shoulder), throwables',
  LS: 'Move · click: sprint',
  RS: 'Snap turn · click: crouch · with the bow: arrow / dart type',
};

// ---------------------------------------------------------------- rendering modes
// OFXR frame generation runs only in native same-frame stereo (xr=4, vr_same_frame=1, vr_afw=0); the host turns it off in
// alternate-eye and AFW, so the launcher locks it at Off there. A custom mode is judged by its own INI keys.
const sameFrame = s => s.mode === 'custom' ? s.vr_same_frame === '1' && s.vr_afw !== '1' : s.mode === 'native';
const SAME_FRAME_ONLY = 'Off outside native same-frame stereo: OFXR frame generation does not run in alternate-eye or AFW. Choose Native stereo on the Play page to use it.';
window.GOTVR_MODES = {
  native: {label: 'Native stereo', keys: {xr: '4', vr_same_frame: '1', vr_afw: '0'}},
  aer: {label: 'Alternate-eye stereo', keys: {xr: '4', vr_same_frame: '0', vr_afw: '0'}},
  afw: {label: 'AFW · experimental', keys: {xr: '4', vr_same_frame: '0', vr_afw: '1'}},
};

// ---------------------------------------------------------------- player settings
// file: an id from the launcher's INI list (gotvr, cheeky, ofxr, ofxr-profile, ofxr-host); section; key.
// type: select | toggle | text | number. pending: saved for a coming mod build (not read yet). locked(state) -> reason or ''.
const G = (key, o) => Object.assign({file: 'gotvr', section: 'gotvr', key}, o);
window.GOTVR_SETTINGS = [
  // Picture
  G('render_size', {id: 'render_size', label: 'Resolution per eye', category: 'Picture', type: 'select', dynamicOptions: 'resolution',
    help: 'Steps follow your headset\'s own panel. The mod renders a square image per eye, sized from the panel\'s larger side. Higher is sharper and costs more GPU time. Windowed mode required.'}),
  G('vr_aa', {id: 'vr_aa', label: 'Anti-aliasing', category: 'Picture', type: 'select', options: [['DLSS', 'NVIDIA DLSS'], ['FSR', 'AMD FSR 3 · any graphics card'], ['TAA', 'TAA · no upscaling']], help: 'DLSS needs an NVIDIA RTX card. FSR is the game\'s own FSR 3.1 upscaler and runs on every card; GoTVR gives each eye its own FSR history, as it does for DLSS. Applies at next launch.'}),
  G('fsr_quality', {id: 'fsr_quality', label: 'FSR quality', category: 'Picture', type: 'select', fallback: 'quality', options: [['quality', 'Quality'], ['balanced', 'Balanced'], ['performance', 'Performance'], ['ultra_performance', 'Ultra performance'], ['native', 'Native · no upscaling, FSR anti-aliasing'], ['game', 'Use game setting']],
    help: 'Quality keeps detail; Performance renders less. Applies at next launch.', locked: s => s.vr_aa !== 'FSR' ? 'Choose AMD FSR 3 first.' : ''}),
  G('fsr_sharpness', {id: 'fsr_sharpness', label: 'FSR sharpening', category: 'Picture', type: 'number', min: -1, max: 1, step: 0.1, fallback: '-1',
    help: '-1 keeps the game\'s own sharpening. 0 turns FSR\'s sharpening off (thin edges can shimmer less in a headset); up to 1 is stronger.', locked: s => s.vr_aa !== 'FSR' ? 'Choose AMD FSR 3 first.' : ''}),
  G('dlss_quality', {id: 'dlss_quality', label: 'DLSS quality', category: 'Picture', type: 'select', options: [['game', 'Use game setting'], ['quality', 'Quality'], ['balanced', 'Balanced'], ['performance', 'Performance'], ['ultra_performance', 'Ultra performance'], ['dlaa', 'DLAA · native resolution']],
    help: 'Quality keeps detail; Performance renders less. Applies at next launch.', locked: s => s.vr_aa !== 'DLSS' ? 'Choose NVIDIA DLSS first.' : ''}),
  G('render_size_dynamic', {id: 'render_size_dynamic', label: 'Adaptive resolution', category: 'Picture', type: 'toggle', help: 'Let the mod lower the render size under sustained load. The selected resolution is its ceiling.'}),
  G('cutscene_bars_scale', {id: 'cutscene_bars_scale', label: 'Letterbox bar multiplier', category: 'Picture', type: 'number', unit: '×', min: 1, max: 4, step: 0.1, fallback: '1.5', source: 'mod/src/gotvr.cpp / camlb', restart: true,
    help: 'Size of the game’s cutscene bars. 1× is the original size; 1.5× is the default. Applies at next launch.'}),
  G('foveated_rendering', {id: 'foveated_rendering', label: 'Fixed foveated shading', category: 'Picture', type: 'select', options: [['0', 'Off'], ['1', 'Light'], ['2', 'Medium'], ['3', 'Strong']], help: 'Shades less near the edges of each eye. Separate from Cheeky foveated DLSS.'}),
  G('vr_lod_fov_fix', {id: 'vr_lod_fov_fix', label: 'Distant detail in VR', category: 'Picture', type: 'select', fallback: '1',
    options: [['1', 'Full · the flat game’s distances'], ['0.75', 'High · three quarters of the way'], ['0.5', 'Medium · half way'], ['0.25', 'Low · a quarter of the way'], ['0', 'Off · the game’s own cut for a wide view (fastest)']],
    help: 'The game draws distant things in less detail - or not at all - the wider the picture is, and the headset’s picture is very wide: far objects vanish or turn into rough shapes. Full gives them the distances of the flat game. Lower settings are faster.'}),
  // Picture · frame generation and foveated DLSS
  G('vr_frame_generation', {id: 'vr_frame_generation', group: 'Frame generation', label: 'Frame generation (OFXR)', category: 'Picture', type: 'select', options: [['0', 'Off'], ['1', 'OFXR optical flow'], ['2', 'OFXR DLSSG · compatible GPU'], ['3', 'FidelityFX interpolation · experimental']],
    help: 'Generated frames between the game\'s frames, inside the VR host. Native same-frame stereo only; the host turns it off in AER, AFW and menus.',
    showsWhenLocked: s => s.$ofxr && !sameFrame(s) ? '0' : null,
    locked: s => !s.$ofxr ? 'OFXR is not installed (Updates page).' : !sameFrame(s) ? SAME_FRAME_ONLY : ''}),
  {id: 'ofxr_multiplier', group: 'Frame generation', label: 'OFXR multiplier', category: 'Picture', type: 'select', options: [['0', '2× · one generated frame'], ['1', '3× · two generated frames']], composite: 'ofxr_triple',
    help: 'Choose 2× or 3× for optical flow. FidelityFX interpolation always uses 2×. Your saved multiplier is kept when another method is selected.',
    locked: s => !s.$ofxr ? 'OFXR is not installed (Updates page).' : !sameFrame(s) ? SAME_FRAME_ONLY : s.vr_frame_generation === '3' ? 'FidelityFX interpolation uses 2×.' : ''},
  G('foveated_dlss', {id: 'foveated_dlss', group: 'Foveated DLSS (Cheeky)', label: 'Cheeky foveated DLSS', category: 'Picture', type: 'toggle', help: 'Full DLSS where you look, lighter processing at the edges.',
    locked: s => !s.$cheeky ? 'Cheeky is not installed (Updates page).' : s.vr_aa !== 'DLSS' ? 'Needs NVIDIA DLSS.' : ''}),
  {id: 'cheeky_width', group: 'Foveated DLSS (Cheeky)', file: 'cheeky', section: 'CheekyFoveatedDLSS', key: 'Width', label: 'Fovea width', category: 'Picture', type: 'select', options: [['0.35', '35%'], ['0.45', '45%'], ['0.55', '55% · Cheeky default'], ['0.65', '65%'], ['0.75', '75%']],
    help: 'Share of the image width at full DLSS. Smaller is faster; the edge is easier to notice.', locked: s => !s.$cheeky ? 'Cheeky is not installed.' : ''},
  {id: 'cheeky_height', group: 'Foveated DLSS (Cheeky)', file: 'cheeky', section: 'CheekyFoveatedDLSS', key: 'Height', label: 'Fovea height', category: 'Picture', type: 'select', options: [['0.35', '35%'], ['0.45', '45% · Cheeky default'], ['0.55', '55%'], ['0.65', '65%'], ['0.75', '75%']],
    help: 'Share of the image height at full DLSS.', locked: s => !s.$cheeky ? 'Cheeky is not installed.' : ''},
  {id: 'cheeky_periphery', group: 'Foveated DLSS (Cheeky)', file: 'cheeky', section: 'CheekyFoveatedDLSS', key: 'PeripheralDlaaScale', label: 'Edge resolution', category: 'Picture', type: 'select', options: [['0.5', '50%'], ['0.6', '60%'], ['0.75', '75% · Cheeky default'], ['0.9', '90%'], ['1', '100%']],
    help: 'Resolution of the edges compared with the game\'s DLSS input.', locked: s => !s.$cheeky ? 'Cheeky is not installed.' : ''},
  // Comfort
  G('fx_vignette', {id: 'fx_vignette', label: 'Combat vignette', category: 'Comfort', type: 'toggle', help: 'The mod\'s combat edge effects (damage, block and parry flashes).'}),
  G('fx_low_health', {id: 'fx_low_health', label: 'Low-health warning', category: 'Comfort', type: 'toggle', help: 'The heartbeat vignette at low health.'}),
  // VRIK / World
  G('fp_hat_visible', {id: 'fp_hat_visible', group: 'Body', label: 'Show equipped hat', category: 'VRIK / World', type: 'toggle', fallback: '0', help: 'Show your equipped hat in first person while keeping Jin’s face hidden. Restart the game after changing this setting.'}),
  G('fp_hat_offset_y_cm', {id: 'fp_hat_offset_y_cm', group: 'Body', label: 'Hat height adjustment', category: 'VRIK / World', type: 'number', min: -50, max: 50, step: 0.5, unit: 'cm', fallback: '0', help: 'Raise or lower the visible hat. Positive values raise it. Requires Show equipped hat; restart after changing this setting.'}),
  G('hand_collisions', {id: 'hand_collisions', group: 'Body', label: 'Hand collisions', category: 'VRIK / World', type: 'toggle', fallback: '0', help: 'Stop empty hands or sword-holding hands at solid surfaces, with vibration based on impact strength. Inactive while holding a bow or throwable. Enemy weapons remain unaffected. Restart required.'}),
  G('weapon_collisions', {id: 'weapon_collisions', group: 'Body', label: 'Sword collisions', category: 'VRIK / World', type: 'toggle', fallback: '0', help: 'Stop the katana or training sword against the world and Jin’s body, with impact vibration. Swords still pass through living targets and enemy weapons. Restart required.'}),
  G('fp_hand_side_cm', {id: 'fp_hand_side_cm', group: 'Hands (unarmed)', label: 'Hand position · side', unit: 'cm', category: 'VRIK / World', type: 'number', min: -15, max: 15, step: 0.5, calibration: true, help: 'Where Jin\'s hand sits on your controller, left / right.'}),
  G('fp_hand_up_cm', {id: 'fp_hand_up_cm', group: 'Hands (unarmed)', label: 'Hand position · up', unit: 'cm', category: 'VRIK / World', type: 'number', min: -15, max: 15, step: 0.5, calibration: true, help: 'Up / down.'}),
  G('fp_hand_back_cm', {id: 'fp_hand_back_cm', group: 'Hands (unarmed)', label: 'Hand position · back', unit: 'cm', category: 'VRIK / World', type: 'number', min: -15, max: 15, step: 0.5, calibration: true, help: 'Back toward your wrist / forward.'}),
  G('fp_hand_pitch_deg', {id: 'fp_hand_pitch_deg', group: 'Hands (unarmed)', label: 'Hand rotation · pitch', unit: '°', category: 'VRIK / World', type: 'number', min: -90, max: 90, step: 1, calibration: true, help: 'Tilt up / down.'}),
  G('fp_hand_yaw_deg', {id: 'fp_hand_yaw_deg', group: 'Hands (unarmed)', label: 'Hand rotation · yaw', unit: '°', category: 'VRIK / World', type: 'number', min: -90, max: 90, step: 1, calibration: true, help: 'Turn left / right.'}),
  G('fp_hand_roll_deg', {id: 'fp_hand_roll_deg', group: 'Hands (unarmed)', label: 'Hand rotation · roll', unit: '°', category: 'VRIK / World', type: 'number', min: -90, max: 90, step: 1, calibration: true, help: 'Roll about the forearm.'}),
  G('world_scale', {id: 'world_scale', group: 'World', label: 'World scale', unit: '×', category: 'VRIK / World', type: 'number', min: 0.5, max: 2, step: 0.05, fallback: '1.0', help: '1.0 uses the default scale. Higher values make the world feel larger.'}),
  G('player_height_cm', {id: 'player_height_cm', group: 'World', label: 'Your height', unit: 'cm', category: 'VRIK / World', type: 'number', min: 0, max: 230, step: 1, fallback: '0', help: 'Set your standing view height. 0 keeps the existing view height. Jin’s standing reference is 169 cm.'}),
  G('fp_eye_up_cm', {id: 'fp_eye_up_cm', group: 'World', label: 'Viewpoint height adjustment', unit: 'cm', category: 'VRIK / World', type: 'number', min: -60, max: 40, step: 1, fallback: '0', help: 'Raise or lower the viewpoint relative to Jin’s animated head. 0 keeps the game height. Physical head movement remains tracked.'}),
  G('units_per_m', {id: 'units_per_m', group: 'World', label: 'Tracking scale', category: 'VRIK / World', type: 'number', min: 50, max: 200, step: 1, fallback: '100', help: 'Existing game units per tracked metre. 100 is the game default; larger values make the world feel smaller.'}),
  G('fp_run_drop_scale', {id: 'fp_run_drop_scale', group: 'Camera comfort', label: 'Running camera drop', category: 'VRIK / World', type: 'number', min: 0, max: 1, step: 0.01, fallback: '0.5', help: 'Fraction of the native running height drop. Half is the default; gait bob is retained.'}),
  G('fp_roll_comfort', {id: 'fp_roll_comfort', group: 'Camera comfort', label: 'Comfortable roll camera', category: 'VRIK / World', type: 'toggle', fallback: '1', help: 'Reduce the camera drop during confirmed dodge rolls.'}),
  G('fp_roll_drop_scale', {id: 'fp_roll_drop_scale', group: 'Camera comfort', label: 'Roll camera drop', category: 'VRIK / World', type: 'number', min: 0, max: 1, step: 0.01, fallback: '0.33333333', help: 'Fraction of the native roll height drop.'}),
  G('fp_roll_body', {id: 'fp_roll_body', group: 'Camera comfort', label: 'Keep normal body during rolls', category: 'VRIK / World', type: 'toggle', fallback: '1', help: 'Keep the normal drawn body pose during confirmed rolls and recovery.'}),
  G('fp_roll_body_camera_follow', {id: 'fp_roll_body_camera_follow', group: 'Camera comfort', label: 'Align roll body with camera', category: 'VRIK / World', type: 'toggle', fallback: '1', help: 'Keep shoulders aligned with the reduced camera drop while retaining planted feet.'}),
  G('horse_view_follow', {id: 'horse_view_follow', group: 'Horse', label: 'Turn the view with the horse', category: 'VRIK / World', type: 'toggle', fallback: '1', help: 'On: while you ride unarmed, your view turns to follow the horse once it faces far enough away from where you look. Off: the view never turns by itself on a horse; turn with the stick or your body.'}),
  G('horse_view_follow_keep_look', {id: 'horse_view_follow_keep_look', group: 'Horse', label: 'Keep my look while the horse turns', category: 'VRIK / World', type: 'toggle', fallback: '1', help: 'On: when the view follows the horse it turns by exactly what the horse turned, so your look keeps its angle to the horse and looking around never turns the view. Off: the view never turns your head past the horse\'s forward, and what is left is turned when you look back.', locked: s => s.horse_view_follow === '0' ? 'Turn on "Turn the view with the horse" first.' : ''}),
  G('horse_view_follow_deg', {id: 'horse_view_follow_deg', group: 'Horse', label: 'Horse turn angle', unit: '°', category: 'VRIK / World', type: 'number', min: 5, max: 170, step: 5, fallback: '40', help: 'How far the horse must face away from your view before the view starts to follow it. 40 is the default; a larger angle lets you look around more before the view turns.', locked: s => s.horse_view_follow === '0' ? 'Turn on "Turn the view with the horse" first.' : ''}),
  // Combat
  G('stance_special', {id: 'stance_special', label: 'Stance specials (Y button)', category: 'Combat', type: 'toggle', fallback: '0',
    help: 'Off by default. On: with the katana in your right hand only, hold Y for the current stance\'s heavy special, press Y again soon after for its extension. Off: Y stays quick attack / assassinate.'}),
  // Hand placement per headset (kept by the launcher; never shown as rows): which headset the live fp_hand_* values belong to, and each headset's own six
  // values "pitch yaw roll back up side". See syncHandSet in app.js.
  G('fp_hand_headset', {id: 'fp_hand_headset', hidden: true, label: 'Hand values belong to', category: 'Hidden', type: 'text', fallback: '', help: ''}),
  ...Object.keys(window.GOTVR_HEADSETS).map(h => G('fp_hand_set_' + h, {id: 'fp_hand_set_' + h, hidden: true, label: 'Hand values · ' + window.GOTVR_HEADSETS[h].name, category: 'Hidden', type: 'text', fallback: '', help: ''})),
  // Controls · turning, moving and the sticks ([controls] in gotvr.ini)
  G('turn', {id: 'turn', section: 'controls', group: 'Turning and moving', label: 'Turning', category: 'Controls', type: 'select', options: [['snap', 'Snap turn'], ['smooth', 'Smooth turn']], fallback: 'snap',
    help: 'Right stick left / right. Snap turns the view in steps; smooth turns it continuously.'}),
  G('snap_turn_deg', {id: 'snap_turn_deg', section: 'controls', group: 'Turning and moving', label: 'Snap turn angle', unit: '°', category: 'Controls', type: 'number', min: 5, max: 90, step: 5, fallback: '30',
    help: 'How far one snap turn turns the view.', locked: s => (s.turn || 'snap') !== 'snap' ? 'Choose Snap turn first.' : ''}),
  G('smooth_turn_speed', {id: 'smooth_turn_speed', section: 'controls', group: 'Turning and moving', label: 'Smooth turn speed', category: 'Controls', type: 'number', min: 0.1, max: 1, step: 0.1, fallback: '1',
    help: '1 = 150 degrees a second with the stick fully over; lower is slower.', locked: s => (s.turn || 'snap') !== 'smooth' ? 'Choose Smooth turn first.' : ''}),
  G('move_direction', {id: 'move_direction', section: 'controls', group: 'Turning and moving', label: 'Walking direction', category: 'Controls', type: 'select', fallback: 'head',
    options: [['head', 'Head · forward is where you look'], ['controller', 'Controller · forward is where the left controller points']],
    help: 'Which way pushing the left stick forward walks. Head: where your headset faces, as before. Controller: where your left controller points, so you can look around while walking straight on.'}),
  G('move_follows_head', {id: 'move_follows_head', section: 'controls', group: 'Turning and moving', label: 'Walk where you look', category: 'Controls', type: 'toggle', fallback: '1',
    help: 'On: pushing the left stick forward walks where your head faces. Off: forward stays where the view was last turned to, whichever way you look.',
    locked: s => (s.move_direction || 'head') === 'controller' ? 'Walking direction is set to Controller.' : ''}),
  G('stick_deadzone', {id: 'stick_deadzone', section: 'controls', group: 'Turning and moving', label: 'Stick dead zone', category: 'Controls', type: 'number', min: 0, max: 0.6, step: 0.05, fallback: '0.2',
    help: 'How far a stick must move before it counts. Raise it if Jin walks or turns by himself (a drifting stick).'}),
  G('rumble_strength', {id: 'rumble_strength', section: 'controls', group: 'Turning and moving', label: 'Vibration strength', category: 'Controls', type: 'number', min: 0, max: 1, step: 0.1, fallback: '1',
    help: 'The controllers\' vibration. 0 = off.'}),
  // Controls
  G('menu_gesture', {id: 'menu_gesture', section: 'controls', group: 'Pause menu', label: 'Pause menu by button hold', category: 'Controls', type: 'toggle', fallback: '0',
    help: 'Off by default. On: with nothing in your hands, hold the left trigger and the left upper button (Quest Y; Index left B; Steam Frame D-pad up; Pimax Y) together for two seconds to open the pause menu. The menu button keeps working either way.'}),
  G('menu_gesture_steamvr', {id: 'menu_gesture_steamvr', section: 'controls', group: 'Pause menu', label: 'Pause menu by button hold on SteamVR', category: 'Controls', type: 'toggle', fallback: '1',
    help: 'On by default. SteamVR keeps the left menu button of Quest-type (Touch) controllers for its own dashboard, so the game never gets it. Pimax controllers have no pause button of their own either. With SteamVR as the runtime, the button hold above opens the pause menu even when it is switched off. Other runtimes are not affected.'}),
  G('index_grip_force_full', {id: 'index_grip_force_full', label: 'Index / Steam Frame grip force', category: 'Controls', type: 'number', min: 0, max: 1, step: 0.05, fallback: '0.45',
    help: 'Valve Index and Steam Frame controllers only. How hard a squeeze counts as a full grip (0.45 by default: a normal squeeze). Lower = lighter. 0 = use the touch-sensitive grip value instead, which already reads as gripping when you merely hold the controller.'}),
  // System
  G('vr_runtime', {id: 'vr_runtime', label: 'OpenXR runtime', category: 'System', type: 'select', options: [['auto', 'System default'], ['steamvr', 'SteamVR'], ['virtualdesktop', 'Virtual Desktop / VDXR'], ['oculus', 'Meta / Oculus'], ['custom', 'Custom manifest…']], help: 'For GoTVRHost only. Does not change Windows\' default runtime. With SteamVR chosen, Play starts SteamVR first when it is not running.'}),
  G('xr_runtime_json', {id: 'xr_runtime_json', label: 'Custom runtime manifest', category: 'System', type: 'text', help: 'Path to a runtime\'s manifest .json, used only with Custom.', locked: s => s.vr_runtime !== 'custom' ? 'Choose Custom manifest first.' : ''}),
  G('xr_display_hz', {id: 'xr_display_hz', label: 'Headset refresh rate', category: 'System', type: 'select', dynamicOptions: 'refresh', help: 'The rates your headset offers. The runtime confirms it at start.'}),
  // Graphics · the game's own graphics settings (its registry values under HKCU\...\Ghost of Tsushima DIRECTOR'S CUT\Graphics).
  // Names, values and option lists are the game's own (v1053.9 exe: settings table, menu option lists, presets). The launcher shows
  // your current values and writes only what you change; the locked ones are shown and never written.
  ...(() => {
    const L = (...n) => n.map((l, i) => [String(i), l]);
    const q4 = L('Low', 'Medium', 'High', 'Very High'), q5u = L('Low', 'Medium', 'High', 'Very High', 'Ultra');
    const onoff = [['0', 'Off'], ['1', 'On']];
    const g = (key, label, group, options, help, extra = {}) => ({id: 'g_' + key, file: 'game', section: 'Graphics', key, label, category: 'Graphics', group, type: 'select', options, help, ...extra});
    const t = (key, label, group, help, extra = {}) => g(key, label, group, onoff, help, {type: 'toggle', ...extra});
    // needs Off for VR: shown with your value, never written; turn it off in the game's own menu if it is on
    const off = what => s => s['g_' + what] === undefined || s['g_' + what] === '' ? 'Not in your game settings yet. VR needs it Off. Locked.' : (+s['g_' + what] === 0 ? 'Off, as VR needs. Locked.' : 'On in your game settings. VR needs it Off: turn it off in the game\'s Graphics menu. The launcher does not change it.');
    const byGotvr = 'Set by GoTVR in VR from Anti-aliasing and DLSS quality (Picture tab). Your own choice here stays saved for flat play. Locked.';
    return [
      g('TextureQuality', 'Texture quality', 'Detail', q4, 'Texture resolution. Very High needs the most video memory.'),
      g('TextureFiltering', 'Texture filtering', 'Detail', L('Trilinear', '2× anisotropic', '4× anisotropic', '8× anisotropic', '16× anisotropic'), 'Sharpness of textures at an angle. Cheap and worth keeping high in VR.'),
      g('LevelOfDetail', 'Level of detail', 'Detail', q4, 'How far detailed models and foliage reach.'),
      g('TerrainDetail', 'Terrain detail', 'Detail', L('Low', 'Medium', 'High'), 'Ground geometry and detail.'),
      g('HairQuality', 'Hair quality', 'Detail', L('Very Low', 'Low', 'Medium', 'High', 'Very High'), 'Hair and fur rendering.'),
      g('ShadowQuality', 'Shadow quality', 'Lighting', q5u, 'Shadow resolution and distance.'),
      // Off is not offered: with screen-space shadows off, Jin's arms show through in first person (BUG-80; the clean state is AO off + SSS on)
      g('ScreenSpaceShadows', 'Screen-space shadows', 'Lighting', [['1', 'Low'], ['2', 'High'], ['3', 'Very High']], 'Small contact shadows. Keep them on in VR: with them off, Jin\'s arms show through in first person.',
        {warn: s => s.g_ScreenSpaceShadows === '0' ? 'Off in your game settings. VR needs it on: with it off, Jin\'s arms show through in first person. Pick Low, High or Very High.' : ''}),
      g('VolumetricFogQuality', 'Volumetric fog', 'Lighting', q5u, 'Fog and light shafts.'),
      g('ParticleLighting', 'Particle lighting', 'Lighting', q4, 'Lighting on smoke, embers and leaves.'),
      t('WaterCaustics', 'Water caustics', 'Effects', 'Light patterns under water.'),
      t('Bloom', 'Bloom', 'Effects', 'Glow around bright light.'),
      g('VSync', 'VSync', 'Performance', L('Off', 'On', 'Half refresh rate', 'One-third refresh rate', 'Quarter refresh rate'), 'The game\'s monitor sync.'),
      g('ReflexMode', 'NVIDIA Reflex', 'Performance', L('Off', 'Off with latency markers', 'On', 'On + Boost'), 'Lower input latency on NVIDIA GPUs.'),
      t('AsyncCompute', 'Async compute', 'Performance', 'Runs some GPU work in parallel.'),
      // locked: needs Off for VR, or set by GoTVR
      g('AmbientOcclusionQuality', 'Ambient occlusion', 'Off for VR · locked', L('Off', 'SSAO Performance', 'SSAO Quality', 'HBAO+', 'XeGTAO'), 'Soft shadowing in corners and creases. In first person it makes Jin\'s arms see-through.', {locked: off('AmbientOcclusionQuality')}),
      g('ScreenSpaceReflections', 'Screen-space reflections', 'Off for VR · locked', L('Off', 'Low', 'High', 'Very High'), 'Reflections on water and wet surfaces. They trace the screen image, so in first person your hands get reflected and trail over glossy surfaces.', {locked: off('ScreenSpaceReflections')}),
      g('DOFQuality', 'Depth of field', 'Off for VR · locked', L('Off', 'Very Low', 'Low', 'Medium', 'High', 'Very High'), 'Blurs what the camera is not focused on. In a headset your eyes do the focusing.', {locked: off('DOFQuality')}),
      g('MotionBlurScale', 'Motion blur', 'Off for VR · locked', [], 'Smears the image when the camera moves.', {type: 'display', display: 'percent',
        locked: () => 'GoTVR holds motion blur at 0 while in VR (motion_blur_off) and puts your value back when the game closes. Locked.'}),
      g('FilmGrainStrength', 'Film grain', 'Off for VR · locked', [], 'A noise overlay on the image.', {type: 'display', display: 'percent', locked: off('FilmGrainStrength')}),
      t('Vignette', 'Vignette', 'Off for VR · locked', 'Darkens the edges of the image.', {locked: off('Vignette')}),
      t('LensFlares', 'Lens flares', 'Off for VR · locked', 'Camera-lens flares from bright lights.', {locked: off('LensFlares')}),
      t('ScreenEffects', 'Screen effects', 'Off for VR · locked', 'Full-screen effects drawn over the image.', {locked: off('ScreenEffects')}),
      g('FrameGen', 'Frame generation (game)', 'Off for VR · locked', L('Off', 'FSR frame generation', 'DLSS frame generation'), 'The game\'s own frame generation. In VR use OFXR (Picture tab) instead.', {locked: off('FrameGen')}),
      g('AA', 'Anti-aliasing (game)', 'Set by GoTVR · locked', L('Off', 'SMAA', 'SMAA T2x', 'TAA', 'DLAA', 'FSR', 'XeAA'), 'The game\'s anti-aliasing choice.', {locked: () => byGotvr}),
      g('UpscaleMethod', 'Upscaling (game)', 'Set by GoTVR · locked', L('Off', 'DLSS', 'FSR', 'XeSS'), 'The game\'s upscaler choice.', {locked: () => byGotvr}),
      g('UpscaleQuality', 'Upscaling quality (game)', 'Set by GoTVR · locked', L('Ultra Performance', 'Performance', 'Balanced', 'Quality', 'Ultra Quality', 'Ultra Quality Plus'), 'The game\'s upscaler quality.', {locked: () => byGotvr}),
    ];
  })(),
  // Recordings (owner, 22 Nov 2026: "add a capture to the settings under a new tab Recordings"). GoTVRHost reads it when it starts
  // (mod/src/host.cpp recorderLayer): 0 keeps the VRCapture recorder out of the game's VR session, 1 leaves it in.
  G('vrcapture_layer', {id: 'vrcapture_layer', label: 'VRCapture', category: 'Recordings', type: 'toggle', fallback: '0',
    help: 'Let the VRCapture recorder into the game\'s VR session. Turn it on before a session you want to record and off again afterwards: while it is on, the recorder takes part in every frame, recording or not. Takes effect the next time the game starts. Needs VRCapture installed.'}),
];
// ---------------------------------------------------------------- hand placement per headset
// The six hand values (where Jin's wrist sits from the controller's grip pose, and its angle) are a calibration made on Quest 3 Touch Plus controllers.
// OpenXR defines the grip pose on the HAND (palm centre, along the closed fingers), so a runtime that follows it gives every controller the same values.
// Known exception: on Valve Index controllers SteamVR's OpenXR grip pose is pitched about 28 degrees up from the hand-grip frame its own render-model
// files describe (OpenComposite's Index profile applies exactly that 28 degree correction about the side axis; its Touch, Vive wand and Reverb G2 profiles
// apply none). Pimax's own controllers are presented to games as Index controllers. A positive fp_hand_pitch_deg turns the hand down, so those two start
// 28 degrees above the Quest value. These are STARTING values for a headset that has none of its own yet - not verified on the hardware; each headset's
// values are then kept separately (changed only by you: F1-F3 position / F4-F6 rotation, or these rows).
window.GOTVR_HAND_KEYS = ['fp_hand_pitch_deg', 'fp_hand_yaw_deg', 'fp_hand_roll_deg', 'fp_hand_back_cm', 'fp_hand_up_cm', 'fp_hand_side_cm'];
window.GOTVR_HAND_DELTA = {touch: [0, 0, 0, 0, 0, 0], sense: [0, 0, 0, 0, 0, 0], frame: [0, 0, 0, 0, 0, 0], index: [28, 0, 0, 0, 0, 0], pimax: [28, 0, 0, 0, 0, 0]};
window.GOTVR_CATEGORIES = ['Picture', 'Graphics', 'Comfort', 'VRIK / World', 'Combat', 'Controls', 'System', 'Recordings'];

// ---------------------------------------------------------------- the controls guide
// {X} placeholders are canonical controls, shown with the selected headset's own button names.
window.GOTVR_CONTROLS = [
  {id: 'basics', title: 'Getting started', intro: 'Movement follows where your headset looks. The face buttons keep the game\'s own jobs.', items: [
    ['Move', 'Push {LS}. Movement goes where you look.'],
    ['Sprint', 'Click {LSC} while moving.'],
    ['Turn', 'Flick {RS} left or right to snap turn.'],
    ['Crouch', 'Click {RSC}.'],
    ['Jump · climb', 'Press {RA}.'],
    ['Dodge', 'Press {RB}.'],
    ['Interact · pick up', 'Pull {RT} (the game\'s R2).'],
    ['Focus (listen)', 'Hold {LT} with nothing in your hands.'],
    ['Pause menu', 'Press {LM}.'],
    ['Pause menu by button hold', 'With nothing in your hands, hold {LT} and {LY} together for two seconds. Turn it on under Settings › Controls.'],
    ['Recenter your view', '{RECENTER}. F11 on the keyboard also works.'],
  ]},
  {id: 'items', title: 'Healing, items and gestures', items: [
    ['Heal', 'Tap {LX}.'],
    ['Item wheel', 'Hold {LX}, choose with {RS}, let go to confirm: Photo mode, Call horse, Play flute.'],
    ['Assassinate', 'While the game shows its assassination prompt, press {LX} to assassinate and {LY} for a chain assassination. {LX} neither heals nor opens the wheel while the prompt is up; {LY} does no quick attack: swing the katana for that.'],
    ['Guiding wind', 'Raise your right hand to the side of your head and pull {RT}.'],
    ['Objective and HUD', 'Raise your left hand to the side of your head and pull {LT}.'],
  ]},
  {id: 'katana', title: 'Katana and defense', intro: 'The katana rides in its sheath on your left hip. The blade only cuts when you really swing it.', items: [
    ['Draw', 'Reach across to the hilt at your left hip with your right hand, hold {RG} and pull. A light rumble while it slides out. Your left hand can steady the sheath with {LG}.'],
    ['Attack', 'Swing. Speed and follow-through count; the first centimetres above the guard do not cut.'],
    ['Heavy attack', 'With the katana out, hold {RT} and keep your hands still a moment to charge, then swing.'],
    ['Lunge', 'Swing at an enemy a few metres away and Jin steps in to meet them.'],
    ['Block', 'Hold the blade across the path of the enemy\'s strike.'],
    ['Parry · perfect parry', 'Meet the strike with your blade as it begins. Timed with the enemy\'s attack flash it becomes a perfect parry.'],
    ['Sheathe', 'Bring the tip to the sheath mouth at your left hip, line it up and push it home. A light buzz while it slides, a heavier one when it seats. Let go part-way and it slides home.'],
  ]},
  {id: 'mythic', title: 'Mythic moves, standoffs and stances', intro: 'Each move appears only once you have unlocked it in the game.', items: [
    ['Standoff', 'When the game offers a standoff, pull {LT}. Jin sheathes; rest your right hand on the hilt holding {RG} and draw the instant the enemy attacks.'],
    ['Heavenly Strike', 'Once unlocked: with the katana sheathed, hold {RT} as you draw. Jin dashes to the enemy you face with an unblockable strike. Costs 1 resolve.'],
    ['Dance of Wrath', 'Once unlocked: with the katana sheathed, hold {LT} and {RT} together as you draw. Jin strikes the first enemy; each new swing dashes to the next, up to three. Costs 3 resolve.'],
    ['Ghost Stance', 'When the game\'s meter is full: click {LSC} and {RSC} together. Every katana blow kills, and the katana stays in your hand until it ends.'],
    ['Stance specials · off by default', 'Turn on under Settings → Combat. Then, with the katana in your right hand only, hold {LY} for the current stance\'s heavy special and press {LY} again soon after for its extension.'],
  ]},
  {id: 'bow', title: 'Bow and blowgun', items: [
    ['Take the bow', 'Reach over your left shoulder with your left hand and hold {LG}. The katana must be sheathed.'],
    ['Take an arrow', 'Reach over your right shoulder with your right hand and hold {RG}.'],
    ['Nock, draw, release', 'Bring the arrow to the bow, pull back, and open your right hand ({RG}) to shoot.'],
    ['Concentration', 'With the bow raised, hold {LT} to slow time.'],
    ['Arrow type', 'With the bow raised, push {RS} toward an arrow type.'],
    ['Half bow ↔ long bow', 'With the bow raised, press {LY}.'],
    ['Bow ↔ blowgun', 'With a ranged weapon raised, press {LX}.'],
    ['Blowgun', 'Raise the blowgun to your mouth and fire with {RT}. Push {RS} to change darts.'],
  ]},
  {id: 'throw', title: 'Kunai and ghost weapons', items: [
    ['Kunai', 'Reach to your right hip with an empty hand and hold its grip button. Swing and let go to throw; let go without swinging to put it back.'],
    ['Ghost weapons', 'Reach behind your lower back with an empty hand (a tick in the controller tells you you are there) and hold its grip button. Throw it like a kunai.'],
    ['Next ghost weapon', 'While holding one, press {RB}.'],
  ]},
  {id: 'calibration', title: 'Calibration', items: [
    ['Hand placement', 'Settings → VRIK / World moves Jin\'s unarmed hands on your controllers.'],
    ['Bow grip', 'With the bow in hand, Ctrl+Alt+I / K, J / L and U / O turn its grip 5° a press (saved to gotvr.ini); Ctrl+Alt+P resets it.'],
    ['Blowgun position', 'With the blowgun in hand, Ctrl+Alt with the arrow keys moves it (saved to gotvr.ini).'],
  ]},
];
})();
