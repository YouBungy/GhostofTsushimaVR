"""Compile the independent eligibility helper; does not launch the game."""
from pathlib import Path
import argparse
import subprocess

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--compiler', type=Path, required=True)
args = parser.parse_args()
compiler = args.compiler / 'clang++.exe' if args.compiler.is_dir() else args.compiler
out = root / 'build/prologue-targeting-check'
out.mkdir(parents=True, exist_ok=True)
exe = out / 'actual.exe'
subprocess.run([str(compiler), '-std=c++17', '-O2', '-static', '-I', str(root / 'mod/src'),
                str(root / 'tools/prologue_targeting_test.cpp'), '-o', str(exe)], check=True)
result = subprocess.run([str(exe)], capture_output=True, text=True)
(out / 'result.txt').write_text(result.stdout + result.stderr)
print(result.stdout + result.stderr, end='')
raise SystemExit(result.returncode)
