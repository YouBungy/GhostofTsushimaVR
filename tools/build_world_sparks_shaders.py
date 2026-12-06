"""Regenerate/verify embedded spark shaders offline; normal builds need no shader tool."""
import argparse
from pathlib import Path
import subprocess

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',required=True,type=Path,help='llvm-mingw bin directory or clang++.exe')
p.add_argument('--check',action='store_true',help='verify without modifying the checked-in cache')
a=p.parse_args()
root=Path(__file__).resolve().parents[1]
out=root/'build/world-sparks-shaders';out.mkdir(parents=True,exist_ok=True)
cc=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
exe=out/'world_sparks_shader_test.exe'
subprocess.run([str(cc),'-std=c++17','-O2','-static',str(root/'tools/world_sparks_shader_test.cpp'),'-o',str(exe)],check=True)
command=[str(exe),str(root/'mod/src/world_sparks.hlsl'),str(root/'mod/src/world_sparks_shader_cache.inc')]
if not a.check:command.append('--write')
subprocess.run(command,check=True)
