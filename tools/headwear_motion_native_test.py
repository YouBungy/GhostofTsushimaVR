"""Read-only game binder + actual production UploadAlloc hook, isolated from the game.

No simulator, game process, graphics runtime or settings changes. Native bytes
are extracted only into private test memory and are never distributed.
"""
import argparse
import os
from pathlib import Path
import subprocess
from retail_game_profile import RetailGameProfile

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--game', type=Path, required=True)
p.add_argument('--compiler', type=Path, required=True)
p.add_argument('--out', type=Path)
args = p.parse_args()
repo = Path(__file__).resolve().parents[1]
out = (args.out or repo / 'build/headwear-motion-native').resolve()
out.mkdir(parents=True, exist_ok=True)
profile = RetailGameProfile(args.game)
source = (repo / 'mod/src/gotvr.cpp').read_text()
start = source.index('static u8 *hFalloc(')
end = source.index('return r; }', start) + len('return r; }')
(out / 'upload.inc').write_text(source[start:end] + '\n')
cc = args.compiler / 'clang++.exe'
subprocess.run([str(cc), '-std=c++17', '-O2', '-static', '-DGOTVR_SELFTEST', '-DGOTVR_GAME_MODULE', '-I' + str(out),
                '-DGOTVR_TEST_UPLOAD_HEADER="upload.inc"',
                str(repo / 'tools/headwear_motion_native_test.cpp'), '-o', str(out / 'check.exe')], check=True)
subprocess.run([str(out / 'check.exe'), str(args.game.absolute())], check=True, timeout=30,
               env=dict(os.environ, GOTVR_TEST_IMAGE_STAMP=str(profile.stamp)))
print('Native headwear fixture passed for', profile.version)
