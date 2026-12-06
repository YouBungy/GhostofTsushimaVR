"""Real D3D12 transport checks. No game, headset, visible window or user settings."""
import argparse, os, subprocess
from pathlib import Path

repo=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--output',type=Path,default=repo/'build/swapchain-gpu-checks')
a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
env=dict(os.environ,TEMP=str(out),TMP=str(out))
cc=a.compiler/'clang.exe';cxx=a.compiler/'clang++.exe';mh=repo/'deps/minhook'
def run(*args):subprocess.run([str(x) for x in args],cwd=out,env=env,check=True)
objects=[]
for name in ('buffer','hook','trampoline','hde/hde64'):
    obj=out/(Path(name).name+'.o');run(cc,'-O2','-c',mh/'src'/(name+'.c'),'-I'+str(mh/'include'),'-o',obj);objects.append(obj)
for name in ('desktop_swapchain_gpu_test','present_queue_order_test'):
    exe=out/(name+'.exe')
    run(cxx,'-std=c++17','-O2','-static','-I'+str(mh/'include'),repo/'tools'/(name+'.cpp'),*objects,'-ld3d12','-ldxgi','-ld3dcompiler','-luuid','-o',exe)
    if name=='desktop_swapchain_gpu_test':
        for mode in ('--verified-queue','--interposed-creation','--late-queue','--late-interposed-queue','--late-overlay-vtable','--late-overlay-inline'):run(exe,mode)
    else:run(exe)
print('SWAPCHAIN GPU CHECKS: PASS')
