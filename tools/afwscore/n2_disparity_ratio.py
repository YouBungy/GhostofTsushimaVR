# N2 / plan 0c item 5 (the Dishonored AFW guide 9.5): the disparity GAIN of the hands. On an AER capture (A and T rendered from the same game frame),
# block-match A's texels into T along the row and divide the measured disparity by what A's depth predicts (both measured from the point at infinity),
# binned by depth. Ratio ~1 everywhere = no gain (hands land where depth says); a flat ratio != 1 on the near band only = a constant foreground gain;
# a ratio that grows / shrinks with depth = an offset. Usage: python3 -I n2_disparity_ratio.py afwcap_N.bin
import sys, numpy as np
sys.path.insert(0, __import__('os').path.dirname(__file__))
exec(open(__import__('os').path.join(__import__('os').path.dirname(__file__), 'n2_same_moment_hands.py')).read().split("print('images:'")[0])
def colour(im):
    c = np.frombuffer(d, np.uint8, im['cW'] * im['cH'] * 4, im['coff']).reshape(im['cH'], im['cW'], 4)[:, :, :3].astype(np.float32); return c.mean(2)
def rayinf(im, T, mask):   # A's texel directions at infinity, projected into T
    v, u = np.nonzero(mask); W, H = im['dW'], im['dH']; l, r, up, dn = [np.tan(a) for a in im['fov']]
    tx = l + (u + 0.5) / W * (r - l); ty = up + (v + 0.5) / H * (dn - up); Dw = (quat(im['q']) @ np.stack([tx, ty, -np.ones_like(tx)], 1).T).T
    R = quat(T['q']); P = (R.T @ Dw.T).T; z = -P[:, 2]; Wt, Ht = T['dW'], T['dH']; lt, rt, ut, dt = [np.tan(a) for a in T['fov']]
    return ((P[:, 0] / z) - lt) / (rt - lt) * Wt - 0.5
bins = [(0.15, 0.35), (0.35, 0.6), (0.6, 0.9), (0.9, 2.0), (2.0, 6.0)]
for (dst, a, b, t) in refs:
    A, T = imgs[a], imgs[t]
    if A['frame'] != T['frame']: print(f'ref dst {dst}: A frame {A["frame"]} != T frame {T["frame"]} - not the same moment, skipped'); continue
    za, zt = depth(A), depth(T); ca, ct = colour(A), colour(T); sx, sy = A['cW'] / A['dW'], A['cH'] / A['dH']; R9 = 4
    print(f'ref dst {dst}: A eye {A["eye"]} -> T eye {T["eye"]}, frame {A["frame"]}, depth {A["dW"]}x{A["dH"]}, colour {A["cW"]}x{A["cH"]}')
    for lo, hi in bins:
        m = (za > lo) & (za < hi); m[::1, :] &= True; vv, uu = np.nonzero(m)
        if len(uu) < 200: print(f'   {lo:.2f}-{hi:.2f} m: too few texels ({len(uu)})'); continue
        sel = np.random.default_rng(1).choice(len(uu), min(4000, len(uu)), replace=False); mm = np.zeros_like(m); mm[vv[sel], uu[sel]] = True
        Pw = pts(A, mm, za); up_, vp_ = proj(T, Pw); xinf = rayinf(A, T, mm); vs, us = np.nonzero(mm)
        rat = []; zs = []
        for k in range(len(us)):
            xa, ya = int((us[k] + 0.5) * sx), int((vs[k] + 0.5) * sy); xp, yp = (up_[k] + 0.5) * sx, (vp_[k] + 0.5) * sy
            if ya - R9 < 0 or ya + R9 >= A['cH'] or xa - R9 < 0 or xa + R9 >= A['cW']: continue
            pa = ca[ya - R9:ya + R9 + 1, xa - R9:xa + R9 + 1]
            if pa.std() < 6.0: continue   # flat: no match possible
            yi = int(round(yp)); best = None
            for dx in range(-36, 37):
                xi = int(round(xp)) + dx
                if yi - R9 < 0 or yi + R9 >= T['cH'] or xi - R9 < 0 or xi + R9 >= T['cW']: continue
                s = np.abs(ct[yi - R9:yi + R9 + 1, xi - R9:xi + R9 + 1] - pa).mean()
                if best is None or s < best[0]: best = (s, dx)
            if best is None or best[0] > 12.0 or abs(best[1]) >= 36: continue
            dpred = (up_[k] - xinf[k]); dmeas = dpred + best[1] / sx
            if abs(dpred) < 3.0: continue   # too little parallax to divide by
            rat.append(dmeas / dpred); zs.append(abs(dpred))
        rat = np.array(rat)
        if len(rat) < 30: print(f'   {lo:.2f}-{hi:.2f} m: {len(rat)} matched - too few'); continue
        print(f'   {lo:.2f}-{hi:.2f} m: {len(rat):4d} matched texels, disparity measured / predicted: median {np.median(rat):.3f}, IQR {np.percentile(rat,25):.3f}-{np.percentile(rat,75):.3f}; predicted disparity median {np.median(zs):.1f} depth texels')
