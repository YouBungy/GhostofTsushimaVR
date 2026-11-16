#!/usr/bin/env python3
"""The perf row (audits 0120 / 0121 / 0214): one session's host.log + gotvr.log split into phases at the HOSTLIVE / NEAR switches;
per phase GPU WHOLE per warp of the other eye and the late warp's sum (median, range, n), VR ticks/s, tick-to-tick and worst, AFWTIME5 worst,
host frames/s, RATE WARNING count and level, AFW VRAM. usage: perfrow.py host.log gotvr.log [host start marker]"""
import re, sys, statistics as st
H = open(sys.argv[1], errors='replace').read().split('\n'); D = open(sys.argv[2], errors='replace').read().split('\n'); mk = sys.argv[3] if len(sys.argv) > 3 else 'GoTVRHost 0.18'
ts = lambda l: int(re.match(r'\[(\d+)\]', l).group(1)) if re.match(r'\[(\d+)\]', l) else None
start = [i for i, l in enumerate(H) if mk in l][-1]; H = H[start:]
cuts = [(ts(H[0]), 'start')]
for l in H:
    m = re.search(r'HOSTLIVE: (\S+) (\S+) -> (\S+)', l)
    if m: cuts.append((ts(l), f'{m.group(1)} {m.group(3)}'))
for l in D:
    m = re.search(r'NEAR: (nhmask|nhon) (\d)', l); t = ts(l)
    if m and t and t >= cuts[0][0]: cuts.append((t, f'{m.group(1)} {m.group(2)}'))
cuts.sort(); merged = []
for t, n in cuts:
    if merged and t - merged[-1][0] < 3000: merged[-1] = (merged[-1][0], merged[-1][1] + ' + ' + n)
    else: merged.append((t, n))
end = max(ts(l) for l in H if ts(l)); bounds = [m[0] for m in merged] + [end]
def ph(t):
    for i in range(len(merged)):
        if bounds[i] <= t < bounds[i + 1]: return i
R = [dict(w=[], late=[], tick=[], tms=[], tmax=[], w5=[], fps=[], vram=[], rw=[], drawn=[], refused=[], mask=[], nomask=[]) for _ in merged]
for l in H:
    t = ts(l)
    if t is None: continue
    p = ph(t)
    if p is None or t - bounds[p] < 11000: continue
    m = re.search(r'GPU per warp - the other eye: (.*)WHOLE ([\d.]+) \| the late warp: clear ([\d.]+), edge mask ([\d.]+), splat ([\d.]+), temporal ([\d.]+), resolve ([\d.]+), identity check \+ rest ([\d.]+)', l)
    if m and float(m.group(2)) > 0: R[p]['w'].append(float(m.group(2))); R[p]['late'].append(sum(float(m.group(i)) for i in range(3, 9)))
    m = re.search(r'host frames ([\d.]+) per s', l)
    if m: R[p]['fps'].append(float(m.group(1)))
    m = re.search(r"the warp's own targets ([\d.]+) MB", l)
    if m: R[p]['vram'].append(float(m.group(1)))
    m = re.search(r'RATE WARNING .* - (\d+) % of the display rate', l)
    if m: R[p]['rw'].append(int(m.group(1)))
    m = re.search(r'presents of the warped eye \d+ = drawn (\d+) .* refused to resolve 1 (\d+) \| drawn with a source WITHOUT the drawn mask \(0.6 m band\) (\d+)', l)
    if m: R[p]['drawn'].append(int(m.group(1))); R[p]['refused'].append(int(m.group(2))); R[p]['nomask'].append(int(m.group(3)))
for l in D:
    t = ts(l)
    if t is None: continue
    p = ph(t)
    if p is None or t - bounds[p] < 3000: continue
    m = re.search(r'AFWTIME/s: VR ticks (\d+) - tick to tick ([\d.]+) ms \(max ([\d.]+)\)', l)
    if m and int(m.group(1)) > 0: R[p]['tick'].append(int(m.group(1))); R[p]['tms'].append(float(m.group(2))); R[p]['tmax'].append(float(m.group(3)))
    m = re.search(r'AFWTIME5/s: combat per tick \(slowest single tick\)(.*)', l)
    if m:
        v = re.findall(r'\(([\d.]+)\)', m.group(1)); R[p]['w5'].append(max(float(x) for x in v) if v else 0.0)
f = lambda v: f'{st.median(v):.2f} ({min(v):.2f}-{max(v):.2f}, n {len(v)})' if v else '-'
print('| phase | s | GPU WHOLE other eye | late warp sum | VR ticks/s | tick-to-tick / worst ms | AFWTIME5 worst | host fps | RATE WARNINGs (% of display) | drawn / refused / without mask per 10 s | AFW VRAM MB |')
print('|---|---|---|---|---|---|---|---|---|---|---|')
for i, (t, n) in enumerate(merged):
    r = R[i]; dur = (bounds[i + 1] - bounds[i]) / 1000
    tk = f'{st.median(r["tick"]):.0f} ({min(r["tick"])}-{max(r["tick"])})' if r['tick'] else '-'
    tt = f'{st.mean(r["tms"]):.1f} / {max(r["tmax"]):.1f}' if r['tms'] else '-'
    rw = f'{len(r["rw"])} ({min(r["rw"])}-{max(r["rw"])})' if r['rw'] else '0'
    dr = f'{min(r["drawn"])}-{max(r["drawn"])} / {max(r["refused"])} / {min(r["nomask"])}-{max(r["nomask"])}' if r['drawn'] else '-'
    print(f'| {n} | {dur:.0f} | {f(r["w"])} | {f(r["late"])} | {tk} | {tt} | {max(r["w5"]) if r["w5"] else "-"} | {f(r["fps"])} | {rw} | {dr} | {f(r["vram"])} |')
