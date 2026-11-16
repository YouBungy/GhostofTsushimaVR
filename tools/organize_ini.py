import re, sys
src, dst = sys.argv[1], sys.argv[2]
lines = open(src, encoding='utf-8', errors='replace').read().splitlines()
sections = {}; order = []; cur = None; pend = []; inHdr = False
for l in lines:
    s = l.strip()
    m = re.match(r'^\[(.+)\]$', s)
    if m: cur = m.group(1); sections.setdefault(cur, []); order.append(cur); pend = []; continue
    if cur is None: continue
    if s.startswith('; ====='): inHdr = not inHdr; continue   # our own group headers: rebuilt, never carried
    if inHdr: continue
    if s.startswith('; GoTVR settings - grouped') or s.startswith('; Everything in [gotvr] is read by name') or s.startswith('; The VR controller bindings') or s.startswith(';   wheel_tap='): continue
    if s.startswith(';') or not s: 
        if s.startswith(';'): pend.append(s)
        continue
    if '=' in s:
        k, v = s.split('=', 1); sections[cur].append((k.strip(), v.strip(), pend)); pend = []
extra = [('fp_drawn_chest_square', '0', []), ('parry_face_turn_past_deg', '4', []), ('parry_riposte_assist_cm', '170', []), ('world_ui', '1', ['; world-space UI: prompts, enemy health bars and awareness markers drawn at their place in the world (and cut out of the HUD panel)']), ('world_ui_health', '1', []), ('world_ui_awareness', '1', []), ('world_ui_scale', '1.0', []), ('world_ui_prompt_rect', '-220 -140 440 280', ['; the part of the UI picture cut out around each element: x y width height in 1920x1080 canvas pixels, y up']), ('world_ui_health_rect', '-120 -35 240 70', []), ('world_ui_aware_rect', '-70 -70 140 140', []), ('sword_hit_hand_min_speed', '1.2', ['; a cut needs your hand to swing: the blade tip moving this fast (m/s) in the room']), ('parry_perfect_invulnerable_ms', '200', ['; the perfect-parried enemy takes no cut for this long right after the parry']), ('dlss_jitter_pairs', '1', ['; vr_aa = dlss: both eyes of a pair share one DLSS jitter phase and the phase advances once per pair (0 = the game\'s own 8-phase jitter)']), ('dlss_jitter_phases', '18', ['; how many jitter phases each eye cycles through (DLSS guide: 8 x (output / render size)^2 - 18 for Quality, 32 Performance, 8 DLAA)']), ('world_ui_health_above_cm', '30', ['; how far above the enemy\'s head its health bar / awareness marker sits (cm)']), ('world_ui_aware_above_cm', '55', []), ('sword_hit_hand_share', '0.35', ['; a cut needs your hand to bring this share of the blade\'s speed into the enemy (an enemy lurching onto a held blade is no cut)']), ('sword_hit_stumble_hand_speed', '3.0', ['; an enemy you blocked / parried (for parry_stumble_no_damage_ms) is only cut by a real swing: your blade tip at this speed (m/s)']), ('sword_hit_skip_cm', '15', ['; the first cm of the blade above the guard do not cut']), ('sword_hit_exit_cm', '12', ['; after a hit the blade must leave the enemy by this much (cm beyond its body) before it can hit it again']), ('sword_hit_one_enemy', '1', ['; 1 = a swing that hit one enemy hits no other until you swing again']), ('parry_riposte_min_ms', '250', ['; the riposte step after a perfect parry only for a swing begun this long after it (not the parry motion itself)']), ('parry_riposte_range_cm', '300', ['; ... and only toward the parried enemy within this distance']), ('foveated_rendering', '2', ['; foveated rendering (the 3D world only; menus and the HUD stay sharp): 0 off, 1 light, 2 medium, 3 strong']), ('foveated_inner_deg', '0', ['; full shading within this angle of each eye\'s centre (0 = the preset\'s)']), ('foveated_mid_deg', '0', ['; 2x2 shading out to this angle, coarser beyond (0 = the preset\'s)']), ('dlss_shadows_per_eye', '1', ['; vr_aa = dlss: the temporal screen-space effect (shadows) keeps its own history per eye (0 = the engine\'s shared one)']), ('render_size', '2304', ['; headset picture size per eye in pixels (square, 512-4096; 2304 default; 0 = the game\'s own size). Bigger = sharper and slower. With DLSS this is the output size (DLSS renders below it by its quality setting). The game must be in windowed mode; Ctrl+Alt+F2 cycles 1536 / 1792 / 2048 / 2304 / 2560 / own while playing']), ('parry_timed_intercept', '1', ['; experiment: a parry only when your blade STARTED moving close to when the enemy\'s parry window opens (still -> moving); a blade already swinging around (or held still) only blocks. 0 = the rules before']), ('parry_intercept_lead_ms', '350', ['; ... the movement may begin up to this long before the window opens']), ('parry_intercept_late_ms', '400', ['; ... or up to this long after it (the window opens when the enemy\'s strike begins)']), ('parry_intercept_still_ms', '120', ['; ... "still" = the tip under 0.8 m/s for this long (a pause that starts a new movement)']), ('world_ui_reticle_rect', '-70 -70 140 140', ['; the bow (0.19.60): the game\'s aiming reticle (canvas px around the middle, x y w h) - shown out along your bow\'s line, not on the HUD']), ('world_ui_ammo_rect', '640 -500 300 160', ['; ... and the arrow type / count (canvas px) - shown beside your bow hand']), ('world_ui_ammo_width_m', '0.10', ['; ... that many metres wide']), ('fp_eye_forward_cm', '3', ['; your eyes this far in front of the top of Jin\'s head (cm; bigger = further forward)']), ('fp_breathe_deg', '1.5', ['; standing still, the held pose breathes: the upper chest rises and tilts back this much (deg) per breath (0 = off)']), ('fp_breathe_s', '4.0', ['; ... one breath every this many seconds']), ('sound_swing_onset_speed', '2.5', ['; a light swing\'s whoosh starts the moment the blade tip reaches this speed (m/s), not when the game\'s attack begins'])]
have = {k for k, _, _ in sections['gotvr']}
for e in extra:
    if e[0] not in have: sections['gotvr'].append(e)
G = [
 ('MODE AND HEADSET', 'How the game runs in VR. play_mode = vr / flat; xr = 4 is the normal VR mode.',
  r'^(play_mode|xr|xr_.*|census|hotkeys|units_per_m|head_position|level_camera|vr_.*|dlss_.*|pose_.*|fov_.*|foveated_.*|render_.*)$'),
 ('HUD, WORLD-SPACE UI, MENUS, WRIST AND SCREEN EFFECTS', 'The floating HUD panel, the prompts / health bars placed in the world, the theatre screen, the forearm HUD and the damage / block vignettes.',
  r'^(hud_.*|ui_.*|theater_.*|theatre_.*|wrist_.*|fx_.*|guard_vignette|world_ui.*)$'),
 ('FIRST-PERSON BODY', "Jin's body under you: following your head, idle hold, chest turn, arms.",
  r'^(fp_(?!head_joint|neck_joint|hand_).*|arms_.*|body_.*)$'),
 ('KATANA: HOLDING, DRAWING, SHEATHING', 'How the sword sits in your hand and goes in and out of the sheath.',
  r'^(sword_(?!hit|heavy|swing|lunge|weight|two_hand_damage|cap_|drawrot_|game_home_|joint$|calibrated$|mouth_[xyz]$|axis_[xyz]$|hilt_cm$).*|draw_.*)$'),
 ('KATANA: HITS, SWINGS, HEAVY ATTACKS, LUNGES', 'When a swing counts as a cut, its damage and rumble, heavy charges and the steps toward enemies.',
  r'^(sword_(hit|heavy|swing|lunge|weight|two_hand_damage).*|lunge_.*)$'),
 ('PARRY, BLOCK AND GUARD BREAK', 'Parry timing, the riposte after a perfect parry, the face-turn, chip damage and the guard break.',
  r'^(parry|parry_.*|perfect_.*|guard_.*|block_.*)$'),
 ('ENEMIES', "The enemies' own guard against strings of hits.", r'^(enemy_.*)$'),
 ('MYTHIC MOVES AND STANDOFF', 'Heavenly Strike, Dance of Wrath and the standoff.', r'^(mythic_.*|heavenly_.*|dance_.*|standoff_.*)$'),
 ('SOUND', 'Swing whooshes, clangs and their volumes.', r'^(sound_.*)$'),
 ('COMBAT INTERNALS', "How the mod hands blows to the game. Leave these unless Claude asks.", r'^(cbt_.*|combat_.*)$'),
 ('SAVED BY THE MOD (calibration, hand trims, one-time update markers)', 'Written by the mod itself (F1-F3 hand trims, the sword calibration, the head joints, *_v update markers). Editing them is safe but rarely needed.',
  r'^(.*_v|sword_cap_.*|sword_drawrot_.*|sword_game_home_.*|sword_joint|sword_calibrated|sword_mouth_[xyz]|sword_axis_[xyz]|sword_hilt_cm|fp_head_joint|fp_head_joints|fp_neck_joint|fp_hand_.*|chip_v)$'),
]
used = set(); out = ["; GoTVR settings - grouped by topic (0.19.49). Restart the game after editing.",
       "; Everything in [gotvr] is read by name, so the order and these comments don't matter to the mod. New settings from later versions are added at the end of [gotvr].", "", "[gotvr]"]
keys = sections['gotvr']
def emit(items):
    for k, v, c in items:
        out.extend(c); out.append(f"{k}={v}")
for title, note, rx in reversed(G):   # the most specific groups claim their keys first
    pass
claimed = {}
for gi in [10, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9]:
    rx = re.compile(G[gi][1 + 1])
    for k, v, c in keys:
        if k not in claimed and rx.match(k): claimed[k] = gi
for gi, (title, note, rx) in enumerate(G):
    items = [x for x in keys if claimed.get(x[0]) == gi]
    if not items: continue
    out += ["", "; " + "=" * 100, f"; {title}", f"; {note}", "; " + "=" * 100]; emit(items)
rest = [x for x in keys if x[0] not in claimed]
if rest: out += ["", "; " + "=" * 100, "; OTHER", "; " + "=" * 100]; emit(rest)
for sname in order:
    if sname == 'gotvr': continue
    out += ["", f"[{sname}]"]
    if sname == 'controls':
        out += ["; The VR controller bindings. wheel_tap (default: down = the game's heal) is what a QUICK press of the wheel button (X) does;",
                ";   wheel_tap= (empty) turns the quick-press heal off. Held past wheel_hold_ms (300) it opens the item wheel."]
    emit(sections[sname])
open(dst, 'w', encoding='utf-8', newline='\r\n').write("\n".join(out) + "\n")
n0 = sum(len(v) for v in sections.values()); print("keys", n0, "groups", {G[g][0][:20]: list(claimed.values()).count(g) for g in range(len(G))}, "other", [k for k,_,_ in rest])
