"""Compile and run the actual AFW compose shader against its CPU reference.

Headless D3D11: no game, window, OpenXR or VR runtime. Default runs 24 thin
geometry cases. --size WIDTH HEIGHT also times the shaders; it requires an
explicit older xrafw3.inc via --baseline to avoid comparing a shader to itself.
"""
from pathlib import Path
import argparse, os, subprocess

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--compiler',required=True,type=Path,help='clang++ executable')
parser.add_argument('--baseline',type=Path)
parser.add_argument('--size',nargs=2,type=int)
parser.add_argument('--lighting',action='store_true',help='check moving own-eye shading against the CPU mirror')
parser.add_argument('--diagonal',action='store_true',help='check no-source diagonal recovery against the CPU mirror')
parser.add_argument('--world-cost',action='store_true',help='compare 192 varied world fixtures against --baseline')
parser.add_argument('--foreground',action='store_true',help='compare 96 foreground fixtures against --baseline')
parser.add_argument('--transparency',action='store_true',help='compare 96 transparency fixtures against the CPU reference')
parser.add_argument('--policy-sweep',action='store_true',help='compare CPU/GPU with each live AFW lever independently disabled and guide defaults')
parser.add_argument('--early-control',action='store_true',help='foreground: compare current shader with its fresh early exit disabled under the same policy')
args=parser.parse_args()
if sum([args.foreground,args.transparency,args.world_cost,args.diagonal,args.lighting])>1:parser.error('choose only one fixture set')
if args.early_control and not args.foreground:parser.error('--early-control requires --foreground')
if args.early_control and args.baseline:parser.error('--early-control uses the current shader; omit --baseline')
if (args.foreground or args.world_cost) and not (args.baseline or args.early_control):parser.error('baseline comparison requires --baseline')
if args.size and not args.baseline:parser.error('--size requires --baseline')
if args.size and any(n<32 or n>8192 for n in args.size):parser.error('size must be 32..8192')
root=Path(__file__).resolve().parents[1]
out=root/('build/afw-lighting-gpu' if args.lighting else 'build/afw-diagonal-gpu' if args.diagonal else 'build/afw-world-cost-gpu' if args.world_cost else 'build/afw-transparency-gpu' if args.transparency else 'build/afw-foreground-gpu' if args.foreground else 'build/afw-thin-gpu');out.mkdir(parents=True,exist_ok=True)
base=(root/'mod/src/xrafw.h').read_text()
start=base.index('static const char kSrc[] =')
end=base.index(';',base.index('#include "xrafw3.inc"'))+1
initializer=base[start:end]
current=root/'mod/src/xrafw3.inc'
for name,path in [('shader_initializer.inc',current),('shader_baseline.inc',args.baseline.resolve() if args.baseline else current)]:
    if not path.is_file():raise FileNotFoundError(path)
    (out/name).write_text(initializer.replace('#include "xrafw3.inc"',f'#include "{path.as_posix()}"'))
env=dict(os.environ,TEMP=str(out),TMP=str(out))
if args.early_control:env['AFW_BASELINE_EXTRA']=str(1<<26)
exe=out/'afw_thin_gpu_test.exe'
probe='afw_lighting_gpu_test.cpp' if args.lighting else 'afw_diagonal_gpu_test.cpp' if args.diagonal else 'afw_world_cost_gpu_test.cpp' if args.world_cost else 'afw_transparency_gpu_test.cpp' if args.transparency else 'afw_foreground_gpu_test.cpp' if args.foreground else 'afw_thin_gpu_test.cpp'
subprocess.run([str(args.compiler.resolve()),'-std=c++17','-O2','-static',f'-I{root / "mod/src"}',f'-I{out}',str(root/'tools'/probe),'-ld3d11','-ld3dcompiler','-o',str(exe)],check=True,env=env)
masks=[0,*[1<<i for i in range(17,28)],sum(1<<i for i in (18,19,20,21,27))] if args.policy_sweep else [None]
failed=False
for mask in masks:
    run_env=dict(env)
    if mask is not None:run_env['AFW_DISABLED']=str(mask)
    result=subprocess.run([str(exe),*(map(str,args.size) if args.size else [])],text=True,capture_output=True,env=run_env)
    text=result.stdout+result.stderr
    (out/('result.log' if mask is None else f'policy-{mask}.log')).write_text(text)
    if mask is None:print(text,end='')
    else:print(f'disabled={mask:#x}: {"PASS" if result.returncode==0 else "FAIL"} (see policy-{mask}.log)')
    failed |= result.returncode!=0
raise SystemExit(1 if failed else 0)
