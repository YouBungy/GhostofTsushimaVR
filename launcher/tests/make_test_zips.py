# Builds the fake release archives used by companions_test.exe (test data only).
import hashlib, sys, zipfile, os
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
def z(name, entries):
    with zipfile.ZipFile(os.path.join(out, name), 'w', zipfile.ZIP_DEFLATED) as f:
        for n, d in entries: f.writestr(n, d)
ofxr = [(f'OFXR-BRIDGE-0.3.3-v800/ofxr/{n}', f'new {n}'.encode()) for n in
        ['XR_APILAYER_XRFrameBridge_diagnostic.dll', 'nvngx_dlssg.dll', 'nvngx.dll_dlssg.dll', 'nvngx.dll_dlssnr.dll',
         'ofxr_amd_fidelityfx_framegeneration_dx12.dll', 'PDAFWPlugin.dll', 'OFXR_vulkan_queue_layer.dll']]
ofxr += [('OFXR-BRIDGE-0.3.3-v800/OFXRBridgeTray.exe', b'tray'), ('OFXR-BRIDGE-0.3.3-v800/ofxr/ofxr_bridge.ini', b'[ofxr]\nenabled=1\n')]
sums = ''.join(f'{hashlib.sha256(d).hexdigest()}  {n.split("/",1)[1]}\n' for n, d in ofxr)
z('ofxr.zip', ofxr + [('OFXR-BRIDGE-0.3.3-v800/SHA256SUMS.txt', sums.encode())])
z('ofxr_badsum.zip', ofxr + [('OFXR-BRIDGE-0.3.3-v800/SHA256SUMS.txt', sums.replace(sums[:8], '00000000', 1).encode())])
z('ofxr_incomplete.zip', ofxr[:1])
z('evil.zip', [('ok.txt', b'x'), ('../evil.dll', b'bad')])
z('cheeky.zip', [('dxgi.dll', b'Cheeky loader NEW'), ('version.dll', b'Cheeky version loader'),
                 ('CheekyFoveatedDLSS/CheekyFoveatedDLSSHost.dll', b'host NEW'), ('CheekyFoveatedDLSS/CheekyFoveatedDLSSRuntime.dll', b'runtime NEW 0.7.0'),
                 ('CheekyFoveatedDLSS/CheekyFoveatedDLSS.ini', b'[CheekyFoveatedDLSS]\nEnabled=0\n'), ('CheekyFoveatedDLSS/Vulkan/Cheeky.json', b'{"new":1}'),
                 ('OpenXR/CheekyOpenXRSetup.exe', b'setup')])
print('zips written')
