"""Exercise the real passive headwear probe/wrapper without a game or capture.

The test reads canonical source directly and creates only an isolated CPU
fixture. It never applies a patch, arms a live capture, or needs local research
folders. Native callbacks are private stubs; observation code is unmodified.
"""
import argparse
from pathlib import Path
import struct
import subprocess

from headwear_probe_read import decode


def reader_checks():
    old_stride = 40 + 32 * 536
    current = bytearray(20 + old_stride + 24)
    struct.pack_into('<5I', current, 0, 0x48575033, 1, old_stride + 24, 32, 512)
    struct.pack_into('<3Q4I', current, 20, 1, 2, 3, 5, 21, 0, 0)
    struct.pack_into('<2QIi', current, 20 + old_stride, 4, 5, 10, 1)
    row = decode(current)['records'][0]
    assert row['observed_pair_phase'] == 1 and row['native_frame'] == 10 and row['virtual_frame'] == 21
    old = bytearray(20 + old_stride)
    struct.pack_into('<5I', old, 0, 0x48575031, 1, old_stride, 32, 512)
    assert decode(old)['records'][0]['observed_pair_phase'] is None
    for invalid in (current[:-1], b'bad header', bytes(20)):
        try:
            decode(invalid)
        except ValueError:
            continue
        raise AssertionError('invalid observation format accepted')
    return 'PASS: HWP1 unknown identity / HWP3 identity trailer / malformed data refusal.\n'


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--compiler', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    source = (root / 'tools/headwear_game_test.cpp').read_text().split('int main(){', 1)[0]
    source = source.replace('"../mod/src/', '"')
    old = 'static void logf(const char*,...){}'
    assert source.count(old) == 1
    source = source.replace(old, 'static unsigned logCalls=0;static void logf(const char*,...){++logCalls;}')
    old = '#include "headwear_runtime.inc"'
    assert source.count(old) == 1
    source = source.replace(old,
        'static constexpr uintptr_t RVA_FRAMECTR=0x100;\nstatic std::atomic<int> g_zPhase{-1};\n'
        '#include "headwear_runtime.inc"\n#include "headwear_probe.h"')
    source += (root / 'tools/headwear_probe_fixture.cpp').read_text()
    translation = out / 'headwear_probe_test.cpp'
    translation.write_text(source)
    exe = out / 'headwear_probe_test.exe'
    subprocess.run([str(args.compiler / 'clang++.exe'), '-std=c++17', '-O2', '-static',
                    '-I' + str(root / 'mod/src'), str(translation), '-o', str(exe)], check=True)
    result = subprocess.run([str(exe), str(out)], capture_output=True, text=True)
    text = result.stdout + result.stderr
    if result.returncode == 0:
        text += reader_checks()
    (out / 'results.txt').write_text(text)
    print(text, end='')
    if result.returncode:
        raise SystemExit(result.returncode)


if __name__ == '__main__':
    main()
