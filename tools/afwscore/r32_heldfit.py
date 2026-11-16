# R3-2 (AFW directive 2026-11-05): how far off is each source's camera in an AFW capture? For every reference, the held image B and the fresh
# image A are mapped into the target (this eye now, T) by the capture's own constants (K, as the GPU used them), world texels only (no hero bit,
# beyond 1.5 m, textured: luma gradient above a floor). Then a small extra camera motion of the source is searched - a translation in the
# target's view axes (cm) and a yaw / pitch (deg) - for the one that best matches T's colour. A non-zero best for B and a zero best for A says
# the held world is placed by a wrong camera: what the motion model must supply.
# Usage: python3 -I r32_heldfit.py afwcap_N.bin [step_px]
import sys, struct, glob, numpy as np
def load(path):
    parts = sorted(glob.glob(path + '*'), key=lambda s: (len(s), s)); return b''.join(open(p, 'rb').read() for p in parts)
def parse(d):
    assert d[:8] == b'GVAFWCAP'; ver, nImg, nRef = struct.unpack_from('<3I', d, 8); off = 272; imgs = []; refs = []
    for i in range(nImg):
        f = struct.unpack_from('<4IQ7f4f3If3I3I3I3I4II7I', d, off)
        imgs.append(dict(eye=f[0], frame=f[3], q=f[5:9], p=f[9:12], dW=f[16], dH=f[17], near=f[19], flags=f[20], ok=f[22], cW=f[23], cH=f[24], cFmt=f[25], zW=f[26], zH=f[27], mvW=f[29], mvH=f[30], mvFmt=f[31], mvBpp=f[32])); off += 168
    for r in range(nRef):
        a = struct.unpack_from('<4i4I', d, off); k = np.array(struct.unpack_from('<88f', d, off + 32), np.float64)
        refs.append(dict(dst=a[0], A=a[1], B=a[2], T=a[3], W=a[4], H=a[5], k=k)); off += 416
    for im in imgs:
        im['coff'] = off; off += im['cW'] * im['cH'] * 4; im['zoff'] = off; off += im['zW'] * im['zH'] * 4
        if im['mvFmt']: off += im['mvW'] * im['mvH'] * im['mvBpp']
    return imgs, refs
def colour(d, im):
    a = np.frombuffer(d, np.uint8, im['cW'] * im['cH'] * 4, im['coff']).reshape(im['cH'], im['cW'], 4).astype(np.float32)
    f = im['cFmt']
    if f in (87, 88, 90, 91, 92, 93): return a[:, :, [2, 1, 0]]
    if f in (27, 28, 29, 30): return a[:, :, :3]
    if f in (23, 24, 25):
        w = np.frombuffer(d, np.uint32, im['cW'] * im['cH'], im['coff']).reshape(im['cH'], im['cW'])
        return np.stack([(w & 1023), (w >> 10) & 1023, (w >> 20) & 1023], 2).astype(np.float32) * (255.0 / 1023.0)
    raise SystemExit(f'colour format {f}')
def cam(k, c):
    P = k[20 * c: 20 * c + 20]; pos = P[0:3]; R = np.array([P[4:7], P[8:11], P[12:15]]); T = P[16:20]; return pos, R, T
def bil(C, u, v):
    H, W = C.shape[:2]; x = u * W - 0.5; y = v * H - 0.5; x0 = np.floor(x).astype(int); y0 = np.floor(y).astype(int); fx = (x - x0)[:, None]; fy = (y - y0)[:, None]
    x0c = np.clip(x0, 0, W - 1); x1c = np.clip(x0 + 1, 0, W - 1); y0c = np.clip(y0, 0, H - 1); y1c = np.clip(y0 + 1, 0, H - 1)
    return (C[y0c, x0c] * (1 - fx) * (1 - fy) + C[y0c, x1c] * fx * (1 - fy) + C[y1c, x0c] * (1 - fx) * fy + C[y1c, x1c] * fx * fy)
def rot(yaw, pitch):
    cy, sy, cp, sp = np.cos(yaw), np.sin(yaw), np.cos(pitch), np.sin(pitch)
    Ry = np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]]); Rx = np.array([[1, 0, 0], [0, cp, -sp], [0, sp, cp]]); return Ry @ Rx
def run(path, step):
    d = load(path); imgs, refs = parse(d)
    for ri, r in enumerate(refs):
        k = r['k']; T = imgs[r['T']]; CT = colour(d, T); out = []
        for name, si, c, pw in (('A fresh', r['A'], 0, k[3]), ('B held', r['B'], 1, k[23])):
            if si < 0: continue
            S = imgs[si]; CS = colour(d, S)
            raw = np.frombuffer(d, np.uint32, S['zW'] * S['zH'], S['zoff']).reshape(S['zH'], S['zW'])[:S['dH']:step, :S['dW']:step]
            hero = (raw & 32) != 0; s = (raw & ~np.uint32(63)).view(np.float32); geo = s > 1e-7
            z = np.where(geo, pw / np.where(geo, s, 1), np.inf)
            yy, xx = np.mgrid[0:S['dH']:step, 0:S['dW']:step]; u = (xx + 0.5) / S['dW']; v = (yy + 0.5) / S['dH']
            pos, R, Tn = cam(k, c); posD, RD, TD = cam(k, 2)
            # textured world texels: the source colour's luma gradient
            Ls = (CS @ np.array([0.2126, 0.7152, 0.0722], np.float32)); gx = np.abs(np.diff(Ls, axis=1, append=Ls[:, -1:])); gy = np.abs(np.diff(Ls, axis=0, append=Ls[-1:, :]))
            G = (gx + gy)[(v * S['cH']).astype(int).clip(0, S['cH'] - 1), (u * S['cW']).astype(int).clip(0, S['cW'] - 1)]
            m = geo & ~hero & (z > 1.5) & (z < 200) & (G > 12)
            u, v, z = u[m], v[m], z[m]
            ray = np.stack([Tn[0] + u * (Tn[1] - Tn[0]), Tn[2] - v * (Tn[2] - Tn[3]), -np.ones_like(u)], 1)
            Pw = pos + (ray * z[:, None]) @ R.T                     # world (tracking) points
            q0 = (Pw - posD) @ RD                                    # target view space (rotT = R^T v)
            cs = bil(CS, u, v)
            def err(dt, yaw, pitch):
                q = q0 @ rot(yaw, pitch).T + dt; zz = -q[:, 2]; ok = zz > 1e-3
                tx = q[:, 0] / zz; ty = q[:, 1] / zz; tu = (tx - TD[0]) / (TD[1] - TD[0]); tv = (TD[2] - ty) / (TD[2] - TD[3])
                ok &= (tu > 0.01) & (tu < 0.99) & (tv > 0.01) & (tv < 0.99)
                ct = bil(CT, tu[ok], tv[ok]); return float(np.abs(ct - cs[ok]).mean()), int(ok.sum())
            e0, n0 = err(np.zeros(3), 0, 0); best = (e0, 0, 0, 0, 0, 0)
            for it, sc in enumerate((0.12, 0.04, 0.012, 0.004)) if len(sys.argv) > 3 else enumerate((0.04, 0.012, 0.004)):   # coarse to fine: metres and radians
                b = best
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1):
                        for dz in (-1, 0, 1):
                            for ya in (-1, 0, 1):
                                for pi in (-1, 0, 1):
                                    t = (b[1] + dx * sc, b[2] + dy * sc, b[3] + dz * sc, b[4] + ya * sc * 0.15, b[5] + pi * sc * 0.15)
                                    e, n = err(np.array(t[:3]), t[3], t[4])
                                    if e < best[0]: best = (e,) + t
            mv = np.linalg.norm(np.array(pos) - np.array(posD)) * 100
            out.append(f'  {name} (img {si}, cam {mv:.1f} cm from the target): {len(z)} textured world texels, err {e0:.2f} -> best {best[0]:.2f} at '
                       f'dx {best[1]*100:+.1f} dy {best[2]*100:+.1f} dz {best[3]*100:+.1f} cm, yaw {np.degrees(best[4]):+.3f} pitch {np.degrees(best[5]):+.3f} deg')
        print(f'{path.split("/")[-1]} ref {ri}: dst eye {r["dst"]} A img {r["A"]} B img {r["B"]} T img {r["T"]}')
        for o in out: print(o)
for p in sys.argv[1:2]: run(p, int(sys.argv[2]) if len(sys.argv) > 2 else 4)
