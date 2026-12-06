"""Early loader check (mod/src/early_loader.c). No game, headset, window or user settings."""
import argparse, os, re, shutil, subprocess
from pathlib import Path

repo = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler', type=Path, required=True)
p.add_argument('--output', type=Path, default=repo / 'build/early-loader-checks')
a = p.parse_args(); out = a.output.resolve(); out.mkdir(parents=True, exist_ok=True)
nt = (a.compiler / 'clang.exe').is_file()
cc, cxx = ((a.compiler / 'clang.exe', a.compiler / 'clang++.exe') if nt else
           tuple(a.compiler / ('x86_64-w64-mingw32-' + n) for n in ('clang', 'clang++')))
def run(*args): subprocess.run([str(x) for x in args], cwd=out, check=True)
# The forwarded list and the .def agree.
src = (repo / 'mod/src/early_loader.c').read_text()
listed = re.findall(r'X\(\d+, (\w+)\)', src)
defined = re.findall(r'^\s+(\w+)=gotvr_fwd_\1$', (repo / 'mod/src/early_loader_hid.def').read_text(), re.M)
assert listed == defined and len(set(listed)) == len(listed) == int(re.search(r'#define HID_COUNT (\d+)', src).group(1)), 'early_loader.c and early_loader_hid.def disagree'
run(cc, '-O2', '-shared', '-static', repo / 'mod/src/early_loader.c', repo / 'mod/src/early_loader_hid.def', '-o', out / 'HID.DLL')
run(cxx, '-std=c++17', '-O2', '-shared', '-static', '-DSTAND_IN_XINPUT', repo / 'tools/early_loader_test.cpp', '-o', out / 'xinput1_4.dll')
# Link against the early loader itself so the program imports HID.DLL from its own folder.
run(cxx, '-std=c++17', '-O2', '-static', repo / 'tools/early_loader_test.cpp', out / 'HID.DLL', '-o', out / 'GhostOfTsushima.exe')
shutil.copy2(out / 'GhostOfTsushima.exe', out / 'OtherProgram.exe')
if os.name == 'nt':
    # Every export of this PC's own hid.dll is forwarded (a missing one would stop another module loading).
    import struct
    def export_names(path):   # a minimal PE export reader (no third-party module)
        b = path.read_bytes(); pe = struct.unpack_from('<I', b, 0x3C)[0]
        nsec = struct.unpack_from('<H', b, pe + 6)[0]; opt = pe + 24; optsize = struct.unpack_from('<H', b, pe + 20)[0]
        rva = struct.unpack_from('<I', b, opt + 112)[0]   # PE32+ export directory
        secs = [struct.unpack_from('<IIII', b, opt + optsize + 40 * i + 8) for i in range(nsec)]
        def off(r): return next(raw + r - va for vs, va, rs, raw in secs if va <= r < va + max(vs, rs))
        e = off(rva); count, names = struct.unpack_from('<I', b, e + 24)[0], struct.unpack_from('<I', b, e + 32)[0]
        out = set()
        for i in range(count):
            n = off(struct.unpack_from('<I', b, off(names) + 4 * i)[0]); out.add(b[n:b.index(0, n)].decode())
        return out
    system = Path(os.environ['SystemRoot']) / 'System32/hid.dll'
    exports = export_names(system)
    missing = sorted(exports - set(listed))
    assert not missing, 'system hid.dll exports not forwarded: ' + ', '.join(missing)
    print(f'system hid.dll: all {len(exports)} exports forwarded')
    for exe in ('GhostOfTsushima.exe', 'OtherProgram.exe'): run(out / exe)
    print('EARLY LOADER CHECKS: ALL PASS')
else:
    print('Built (Windows needed to run):', out)
