"""Run AFW row, depth-extent and color-footprint GPU checks without a VR session."""
from pathlib import Path
import argparse
import os
import subprocess

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler', required=True, type=Path)
args = p.parse_args()
root = Path(__file__).resolve().parents[1]
out = root / 'build/afw-row-checks'
out.mkdir(parents=True, exist_ok=True)
source = (root / 'mod/src/xrafw.h').read_text()
start = source.index('static const char kSrc[] =')
end = source.index(';', source.index('#include "xrafw3.inc"')) + 1
shader = source[start:end].replace('#include "xrafw3.inc"',
    f'#include "{(root / "mod/src/xrafw3.inc").as_posix()}"')
for name in ('shader_initializer.inc', 'shader_baseline.inc'):
    (out / name).write_text(shader)
env = dict(os.environ, TEMP=str(out), TMP=str(out),
           AFW_DISABLED=str(sum(1 << i for i in (18, 19, 20, 21, 27))))
for name in ('afw_live_policy_test', 'afw_row_gpu_test',
             'afw_depth_extent_gpu_test', 'afw_footprint_gpu_test'):
    exe = out / (name + '.exe')
    command = [str(args.compiler.resolve()), '-std=c++17', '-O2', '-static',
               '-I' + str(out), '-I' + str(root / 'mod/src'),
               str(root / 'tools' / (name + '.cpp')), '-o', str(exe)]
    if name.endswith('gpu_test'):
        command += ['-ld3d11', '-ld3dcompiler']
    subprocess.run(command, check=True, env=env)
    subprocess.run([str(exe)], check=True, env=env)
