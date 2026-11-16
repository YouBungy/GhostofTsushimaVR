#!/usr/bin/env python3
"""R3-8 gate (owner's order 2026-11-05): resolve 3's CPU mirror EDGE / NEAR per reference on afwcap_40-42 against a baseline, within 2 %.
usage: r3gate.py base_dir new_dir   (each holds cap40.txt cap41.txt cap42.txt = afwscore output with AFW_RESOLVE=3 ...)"""
import re, sys
def refs(p):
    out = {}; r = None
    for l in open(p, errors='replace'):
        m = re.match(r'\s*ref (\d+):', l)
        if m: r = int(m.group(1))
        m = re.search(r'ghost RESOLVE3 \(seed maps \+ ladder\): near ([\d.]+)\s+edge ([\d.]+)\s+all ([\d.]+)', l)
        if m and r is not None: out[r] = tuple(float(x) for x in m.groups())
    return out
bad = 0
import os
for n in [n for n in (40, 41, 42, 44) if os.path.exists(f'{sys.argv[1]}/cap{n}.txt')]:
    b = refs(f'{sys.argv[1]}/cap{n}.txt'); c = refs(f'{sys.argv[2]}/cap{n}.txt')
    for r in sorted(b):
        if r not in c: print(f'cap{n} ref {r}: MISSING'); bad += 1; continue
        dn = 100 * (c[r][0] / b[r][0] - 1); de = 100 * (c[r][1] / b[r][1] - 1); ok = dn <= 2.0 and de <= 2.0
        bad += not ok
        print(f'cap{n} ref {r}{" (next present)" if r >= 2 else ""}: NEAR {b[r][0]:.3f} -> {c[r][0]:.3f} ({dn:+.2f} %)  EDGE {b[r][1]:.3f} -> {c[r][1]:.3f} ({de:+.2f} %)  ALL {b[r][2]:.3f} -> {c[r][2]:.3f}  {"ok" if ok else "OVER 2 %"}')
print('R3-8 GATE', 'PASS' if not bad else f'FAIL ({bad})'); sys.exit(1 if bad else 0)
