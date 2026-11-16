"""Install a built paired candidate and the user's existing OFXR runtime, with backups.
No downloads, game launch, registry edits, or git operations. Close game/host first.
"""
import argparse
import ctypes
import hashlib
import json
from pathlib import Path
import shutil
from datetime import datetime

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--game', type=Path, required=True)
p.add_argument('--ofxr', type=Path, required=True)
a = p.parse_args()
root = Path(__file__).resolve().parents[1]
game, source = a.game.resolve(), a.ofxr.resolve()
build = root / 'build'
addon = game / 'GoTVR' / 'OFXR'
files = ['XR_APILAYER_XRFrameBridge_diagnostic.dll', 'nvngx_dlssg.dll',
         'nvngx.dll_dlssg.dll', 'nvngx.dll_dlssnr.dll',
         'ofxr_amd_fidelityfx_framegeneration_dx12.dll', 'PDAFWPlugin.dll',
         'OFXR_vulkan_queue_layer.dll']
copies = [(build / 'xinput1_4.dll', game / 'xinput1_4.dll'),
          (build / 'GoTVRHost.exe', game / 'GoTVR' / 'GoTVRHost.exe')]
copies += [(source / f, addon / f) for f in files]
for src, dst in copies:
    if not src.is_file(): raise SystemExit(f'Missing required build/runtime: {src}')
ini = game / 'GoTVR' / 'gotvr.ini'
cheeky = game / 'CheekyFoveatedDLSS' / 'CheekyFoveatedDLSS.ini'
if not ini.is_file() or not cheeky.is_file(): raise SystemExit('Existing mod and Cheeky settings required')
backup = build / 'install-backups' / datetime.now().strftime('%Y%m%d-%H%M%S-render')
backup.mkdir(parents=True, exist_ok=False)
manifest = []
def digest(path): return hashlib.sha256(path.read_bytes()).hexdigest()
targets = [dst for _, dst in copies] + [ini, cheeky, addon / 'XR_APILAYER_OFXRBridge.json',
           addon / 'ofxr_bridge.ini', addon / 'profiles' / 'ofxr-bridge.ini']
for dst in targets:
    rel = dst.relative_to(game)
    if dst.exists():
        save = backup / rel; save.parent.mkdir(parents=True, exist_ok=True); shutil.copy2(dst, save)
        manifest.append({'target': str(dst), 'backup': str(save), 'before_sha256': digest(dst)})
    else: manifest.append({'target': str(dst), 'backup': None})
(backup / 'manifest.json').write_text(json.dumps(manifest, indent=2))
for src, dst in copies:
    dst.parent.mkdir(parents=True, exist_ok=True); shutil.copy2(src, dst)
    if digest(dst) != digest(src): raise RuntimeError(f'Copy verification failed: {dst}')
(addon / 'XR_APILAYER_OFXRBridge.json').write_text(json.dumps({
    'file_format_version': '1.0.0', 'api_layer': {
        'name': 'XR_APILAYER_OFXRBridge',
        'library_path': '.\\XR_APILAYER_XRFrameBridge_diagnostic.dll',
        'api_version': '1.0', 'implementation_version': '773',
        'description': 'GoTVR private explicit OFXR Bridge (installed v773 runtime)'}}, indent=2))
settings = '''[ofxr]
enabled=0
backend=fidelityfx
frame_generation=dlss
motion_vectors=dlss
dlssg_resolution=100
deep_pipeline=1
triple_frame_gen=0
capture_at_end_frame=1
afw_only=0
steamvr_separate_queue=1
pacing=auto
pacing_mode=1
[diagnostics]
logging_enabled=1
max_file_mb=32
[overlay]
position=off
'''
(addon / 'ofxr_bridge.ini').write_text(settings)
(addon / 'profiles').mkdir(exist_ok=True)
(addon / 'profiles' / 'ofxr-bridge.ini').write_text(settings)
write = ctypes.windll.kernel32.WritePrivateProfileStringW
write.argtypes = [ctypes.c_wchar_p] * 4
def setting(path, section, key, value):
    if not write(section, key, value, str(path)): raise ctypes.WinError()
for key, value in {'foveated_dlss':'1', 'vr_frame_generation':'2', 'vr_runtime':'auto',
                   'vr_shadow_fov_margin_deg':'5', 'vr_same_frame':'1', 'vr_afw':'0'}.items(): setting(ini, 'gotvr', key, value)
setting(cheeky, 'CheekyFoveatedDLSS', 'Enabled', '1')
setting(cheeky, 'CheekyFoveatedDLSS', 'FgEnabled', '0')
for item in manifest: item['installed_sha256'] = digest(Path(item['target']))
(backup / 'manifest.json').write_text(json.dumps(manifest, indent=2))
print(f'Installed and hash-verified paired build and local OFXR runtime. Backup: {backup}')
print('Same-frame stereo selected, AFW off, DLSSG selected; mode gate keeps FG OFF in AER/AFW and menus. No game launched.')
