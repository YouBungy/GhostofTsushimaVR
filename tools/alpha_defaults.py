"""Explicitly prepare a portable alpha baseline from an approved INI copy.

Never called by launcher startup/update; never writes the supplied INI.
Use --write only after the owner authorizes replacing the shipped baseline.
Renderer correctness switches and every calibration remain unchanged. Optional
DLSS/OFXR/Cheeky choices start disabled. Only the reviewed expensive research,
capture and cheat switches below start off; ordinary diagnostics are retained.
"""
import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re

ROOT=Path(__file__).resolve().parents[1]
CHOICES={
    'environment_collisions':'1', 'horse_view_follow':'0', 'sound_swing_gain':'0.60',
    'vr_aa':'taa', 'dlss_quality':'quality', 'dlss_preset':'0', 'dlss_sharpen':'0',
    'vr_frame_generation':'0', 'foveated_dlss':'0',
    'ofxr_dlssg_backend':'0', 'ofxr_optical_backend':'0', 'ofxr_optical_3x_backend':'3',
    'ofxr_autostart':'1',
}
DIAGNOSTICS={
    'census','debug_hotkeys','diagnostic_test','guard_trace','guard_trace_dr',
    'hero_upgrade_research','technique_test_lock','research_fx_hooks','research_fx_vr_scan',
    'afw_debug','debug_combat_test','debug_arrow_scan','debug_particle_census',
    'debug_throw_research','debug_s2_leaves','debug_s2_vt','debug_pass_gpu_timing',
    'debug_eye_flash','debug_eye_flash_pictures','debug_vq_census','debug_step42_split',
    'debug_assassinate','debug_unlock_watch','debug_particle_systems','debug_flame_record',
    'debug_stance_research','debug_guard_research','debug_guard_drop','debug_fill_consumables',
}
def diagnostic(key):
    # Do not infer cost from a name or silently disable a future useful diagnostic.
    return key in DIAGNOSTICS

def prepare(text):
    sections={};section=None
    for line in text.lstrip('\ufeff').splitlines():
        if re.match(r'^\s*[;#]',line) or not line.strip():continue
        match=re.match(r'^\s*\[([^]]+)\]',line)
        if match:
            section=match[1].lower();sections.setdefault(section,{})
            continue
        if not section or '=' not in line:continue
        key,value=line.split('=',1);key=key.strip().lower();value=value.strip()
        if key in sections[section]:raise ValueError('Duplicate key: '+section+'/'+key)
        sections[section][key]=value
    if 'gotvr' not in sections:raise ValueError('Missing [gotvr] section')
    values=sections['gotvr'];changes={}
    for old_key in ('hand_collisions','weapon_collisions'):
        if old_key in values:changes[old_key]={'from':values.pop(old_key),'to':None}
    for key,value in list(values.items()):
        replacement=CHOICES.get(key,'0' if diagnostic(key) else value)
        # Hardware-specific executable/runtime locations cannot be portable.
        if re.search(r'(?:[A-Za-z]:[\\/]|\\\\)',replacement):
            if key in ('xr_runtime_json','ofxr_bridge_path'):replacement=''
            else:raise ValueError('Review nonportable setting: '+key)
        if replacement!=value:changes[key]={'from':value,'to':replacement}
        values[key]=replacement
    for key,value in {**CHOICES,**{key:'0' for key in sorted(DIAGNOSTICS)},'hotkeys':'1'}.items():
        if key not in values:values[key]=value;changes[key]={'from':None,'to':value}
    # Applies only to a newly captured release baseline. Live files are never patched at startup.
    riding=sections.setdefault('controls',{})
    if riding.get('ride_direction')!='controller':
        changes['controls/ride_direction']={'from':riding.get('ride_direction'),'to':'controller'}
        riding['ride_direction']='controller'
    lines=['; GoTVR alpha defaults. Existing installations keep their own settings.',
           '; Calibrations/gameplay follow the approved player profile.',
           '; Choose DLSS, frame generation and Cheeky in the launcher if desired.',
           '; Expensive scenario research/captures and cheats are off; ordinary logs stay on.',
           '; Shift reverses calibration keys.',
           '; F1/F2/F3: wrist back/up/thumb-side (1 cm). F4/F5/F6: pitch/yaw/roll (5 degrees).','']
    for name,items in sections.items():
        lines.append('['+name+']')
        lines.extend(key+'='+value for key,value in items.items())
        lines.append('')
    return '\r\n'.join(lines).encode('utf-8'),values,changes

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--ini',required=True,type=Path)
    p.add_argument('--write',action='store_true');p.add_argument('--report',type=Path)
    a=p.parse_args();original=a.ini.read_bytes();data,values,changes=prepare(original.decode('utf-8-sig'))
    digest=hashlib.sha256(data).hexdigest()
    metadata={'source':'Approved alpha baseline; optional rendering, expensive research and cheats excluded',
        'capturedAt':datetime.now(timezone.utc).isoformat(),'sha256':digest,
        'policy':'Owner-authorized alpha defaults. Existing live INI wins; never applied automatically to an existing file.',
        'values':values}
    if a.write:
        for directory in (ROOT/'launcher/ui/defaults',):
            (directory/'owner-defaults.ini').write_bytes(data)
            (directory/'owner-defaults.json').write_text(json.dumps(metadata,indent=2)+'\n',encoding='utf-8')
            (directory/'owner-defaults.js').write_text('// Generated approved alpha baseline. Existing live values take precedence.\nwindow.GOTVR_OWNER_DEFAULTS = '+json.dumps(metadata,indent=2)+';\n',encoding='utf-8')
        (ROOT/'mod/gotvr.ini').write_bytes(data)
        services=ROOT/'launcher/src/services.h';text=services.read_text(encoding='utf-8')
        text,n=re.subn(r'(kOwnerDefaultsSha = ")[a-f0-9]{64}(";)',r'\g<1>'+digest+r'\2',text)
        if n!=1:raise ValueError('Expected exactly one launcher baseline checksum')
        services.write_text(text,encoding='utf-8')
    if a.ini.read_bytes()!=original:raise RuntimeError('Input changed concurrently; inspect the capture')
    result={'keys':len(values),'sha256':digest,'live_file_unchanged':True,'changes':changes}
    if a.report:a.report.write_text(json.dumps(result,indent=2))
    print(json.dumps(result,indent=2))

if __name__=='__main__':main()
