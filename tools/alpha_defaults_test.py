"""Portable alpha defaults, diagnostic isolation, and calibration routing."""
from pathlib import Path
import hashlib,json,re
import alpha_defaults

root=Path(__file__).resolve().parents[1]
fixture='''[gotvr]
fp_hand_pitch_deg=17.5
fp_hand_side_cm=-2.25
vr_aa=DLSS
vr_frame_generation=3
foveated_dlss=1
foveated_rendering=2
debug_fill_consumables=1
guard_trace=1
hotkeys=1
debug_future_lightweight_log=1
parry_log=1
[controls]
unrecognized_binding=keep exactly
'''
out,values,changes=alpha_defaults.prepare(fixture)
assert values['fp_hand_pitch_deg']=='17.5' and values['fp_hand_side_cm']=='-2.25'
assert values['foveated_rendering']=='2' and values['foveated_dlss']=='0'
assert values['vr_aa']=='taa' and values['vr_frame_generation']=='0'
assert values['debug_fill_consumables']=='0' and values['guard_trace']=='0'
assert values['debug_future_lightweight_log']=='1' and values['parry_log']=='1'
assert not alpha_defaults.diagnostic('debug_future_lightweight_log')
assert b'unrecognized_binding=keep exactly' in out
assert alpha_defaults.prepare(fixture)[0]==out
try:alpha_defaults.prepare('[gotvr]\nx=1\nx=2\n')
except ValueError:pass
else:raise AssertionError('ambiguous duplicated setting accepted')

paths=[root/'mod/gotvr.ini',root/'launcher/ui/defaults/owner-defaults.ini',root/'ui-kit/launcher/defaults/owner-defaults.ini']
data=paths[0].read_bytes()
assert all(p.read_bytes()==data for p in paths)
digest=hashlib.sha256(data).hexdigest()
for directory in (root/'launcher/ui/defaults',root/'ui-kit/launcher/defaults'):
    metadata=json.loads((directory/'owner-defaults.json').read_text())
    assert metadata['sha256']==digest
    js=(directory/'owner-defaults.js').read_text()
    assert json.loads(js[js.index(' = ')+3:].rstrip(';\n'))==metadata
    for key,value in metadata['values'].items():
        if alpha_defaults.diagnostic(key):assert value=='0',(key,value)
assert f'kOwnerDefaultsSha = "{digest}"' in (root/'launcher/src/services.h').read_text()
s=(root/'mod/src/gotvr.cpp').read_text()
# These production gates previously depended on the diagnostic master switch,
# silently disabling enemy reactions when making a quiet release profile.
guard=s[s.index('// 0.22.28 VR: the enemy'):s.index('GAME GUARD BLOCK (VR):')]
assert 'if (!g_playFlat && eg::gameGuard && eg::gameAnim)' in guard and 'gtr::on &&' not in guard
assert 'if (!g_playFlat && eg::evade)' in s
assert 'int census = 0;' in s and 'L"census", 0, ini' in s
keys=s[s.index('const int keys[11]'):s.index('const int keys[11]')+1500]
calibration=keys[keys.index('if (down'):keys.index('if (down',keys.index('if (down')+1)]
assert 'hand_calibration_keys::edit' in calibration and 'continue;' in calibration
assert 'debugHotkeys' not in calibration and '!g_playFlat' in calibration
assert '/release/' in (root/'.gitignore').read_text()
print('PASS portable defaults, exclusions, metadata, independent gameplay hooks and calibration precedence')
