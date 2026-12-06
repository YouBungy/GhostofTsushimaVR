"""Check the native-pair late-warp shader against a planar projection on the GPU."""
from pathlib import Path
import argparse, subprocess

ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--source',type=Path,default=ROOT/'mod/src/xrafw.h')
p.add_argument('--output',type=Path,default=ROOT/'build/pair-warp-coverage')
a=p.parse_args();text=a.source.read_text()
start=text.index('static const char kPairSrc[] =')
end=text.index('\n// 0.18.34 S6\'s baseline',start)
a.output.mkdir(parents=True,exist_ok=True)
(a.output/'pair_shader.inc').write_text(text[start:end])
exe=a.output/'pair_warp_coverage_test.exe'
subprocess.run([str(a.compiler),'-std=c++17','-O2','-static','-I'+str(a.output),
               str(ROOT/'tools/pair_warp_coverage_test.cpp'),'-ld3d11','-ld3dcompiler','-o',str(exe)],check=True)
r=subprocess.run([str(exe)],text=True,capture_output=True)
(a.output/'result.txt').write_text(r.stdout+r.stderr)
print(r.stdout+r.stderr,end='');raise SystemExit(r.returncode)
