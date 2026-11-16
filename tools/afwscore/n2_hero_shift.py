# N2: at ONE moment (an AER capture: A and T rendered from the same game frame), reproject the other eye's near texels (< 0.9 m) into the target eye
# by their own depth and compare with the target's near mask - the same-moment hand offset. Background: the same for 3-30 m texels.
import sys, struct, numpy as np, glob, os
def load(path):
    parts = sorted(glob.glob(path + '*'), key=lambda s: (len(s), s)); data = b''.join(open(p, 'rb').read() for p in parts); return data
def quat(q):
    x, y, z, w = q
    return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])
d = load(sys.argv[1]); assert d[:8] == b'GVAFWCAP'
ver, nImg, nRef = struct.unpack_from('<3I', d, 8); off = 272; imgs = []
for i in range(nImg):
    f = struct.unpack_from('<4IQ7f4f3If3I3I3I3I4II7I', d, off)
    eye, buf, tex, frame, fence = f[0:5]; q = f[5:9]; p = f[9:12]; fov = f[12:16]; dW, dH, dFrame = f[16:19]; dNear = f[19]; flags, ticket, ok = f[20:23]
    cW, cH, cFmt, zW, zH, zFmt, mvW, mvH, mvFmt, mvBpp = f[23:33]
    imgs.append(dict(eye=eye, frame=frame, q=q, p=p, fov=fov, dW=dW, dH=dH, near=dNear, ok=ok, cW=cW, cH=cH, zW=zW, zH=zH, mvW=mvW, mvH=mvH, mvFmt=mvFmt, mvBpp=mvBpp)); off += 168
refs = []
for r in range(nRef):
    dst, a, b, t = struct.unpack_from('<4i', d, off); refs.append((dst, a, b, t)); off += 416
for im in imgs:
    im['coff'] = off; off += im['cW'] * im['cH'] * 4; im['zoff'] = off; off += im['zW'] * im['zH'] * 4
    if im['mvFmt']: off += im['mvW'] * im['mvH'] * im['mvBpp']
def depth(im):
    z = np.frombuffer(d, np.uint32, im['zW'] * im['zH'], im['zoff']).reshape(im['zH'], im['zW'])[:im['dH'], :im['dW']] & ~np.uint32(31)
    s = z.view(np.float32); with_ = s > 0; vz = np.where(with_, im['near'] / np.where(with_, s, 1), np.inf); return vz   # metres along -Z
def pts(im, mask, vz):
    v, u = np.nonzero(mask); W, H = im['dW'], im['dH']; l, r, up, dn = [np.tan(a) for a in im['fov']]
    tx = l + (u + 0.5) / W * (r - l); ty = up + (v + 0.5) / H * (dn - up); z = vz[v, u]
    P = np.stack([tx * z, ty * z, -z], 1); return (quat(im['q']) @ P.T).T + np.array(im['p'])
def proj(im, Pw):
    R = quat(im['q']); P = (R.T @ (Pw - np.array(im['p'])).T).T; z = -P[:, 2]; W, H = im['dW'], im['dH']; l, r, up, dn = [np.tan(a) for a in im['fov']]
    u = ((P[:, 0] / z) - l) / (r - l) * W - 0.5; v = ((P[:, 1] / z) - up) / (dn - up) * H - 0.5; return u, v

def hero(im): return (np.frombuffer(d, np.uint32, im['zW'] * im['zH'], im['zoff']).reshape(im['zH'], im['zW'])[:im['dH'], :im['dW']] & 32) != 0
print('images:', [(i, m['eye'], m['frame'], m['ok']) for i, m in enumerate(imgs)], 'refs (dst, A, B, T):', refs)
print('poses:', [(i, np.round(m['p'], 4).tolist(), np.round(m['q'], 4).tolist()) for i, m in enumerate(imgs)])
# audit 1520 FIX 2: every ordered pair of images of different eyes - A's hero texels (bit 5) by their own depth into T, against T's hero texels
for a in range(len(imgs)):
    for t in range(len(imgs)):
        A, T = imgs[a], imgs[t]
        if A['eye'] == T['eye']: continue
        za = depth(A); ha = hero(A) & np.isfinite(za); ht = hero(T)
        u, v = proj(T, pts(A, ha, za)); W, H = T['dW'], T['dH']
        ok = (u >= 0) & (v >= 0) & (u < W) & (v < H); ui = np.floor(u[ok] + 0.5).astype(int).clip(0, W - 1); vi = np.floor(v[ok] + 0.5).astype(int).clip(0, H - 1)
        pm = np.zeros((H, W), bool); pm[vi, ui] = True
        pm2 = pm.copy(); pm2[1:] |= pm[:-1]; pm2[:-1] |= pm[1:]; pm2[:, 1:] |= pm[:, :-1]; pm2[:, :-1] |= pm[:, 1:]   # close splat cracks by one texel
        inter = (pm2 & ht).sum(); uni = (pm2 | ht).sum(); vt, ut = np.nonzero(ht)
        fa = struct.unpack_from('<4IQ', d, 272 + 168 * a)[4]; ft = struct.unpack_from('<4IQ', d, 272 + 168 * t)[4]
        print(f'A img {a} (eye {A["eye"]}, frame {A["frame"]}, fence {fa}) -> T img {t} (eye {T["eye"]}, frame {T["frame"]}, fence {ft}): hero texels A {ha.sum()} T {ht.sum()} | centroid shift x {u[ok].mean()-ut.mean():+.2f} y {v[ok].mean()-vt.mean():+.2f} depth texels | IoU {inter/uni:.3f} (render {W}x{H})')
# the translation of the reprojected mask that best fits T's (IoU at 1/4 resolution, +-100 depth texels): edge clipping cannot bias it the way it biases a centroid
print('best-fit translation (reprojected A mask -> T mask), depth texels:')
def ds(m): H, W = m.shape; return m[:H//4*4, :W//4*4].reshape(H//4, 4, W//4, 4).any(axis=(1, 3))
for a in range(len(imgs)):
    for t in range(len(imgs)):
        A, T = imgs[a], imgs[t]
        if A['eye'] == T['eye']: continue
        za = depth(A); ha = hero(A) & np.isfinite(za); ht = hero(T); W, H = T['dW'], T['dH']
        u, v = proj(T, pts(A, ha, za)); ok = (u >= 0) & (v >= 0) & (u < W) & (v < H)
        pm = np.zeros((H, W), bool); pm[np.floor(v[ok] + 0.5).astype(int).clip(0, H - 1), np.floor(u[ok] + 0.5).astype(int).clip(0, W - 1)] = True
        P, Q = ds(pm), ds(ht); best = (-1, 0, 0)
        for dy in range(-25, 26):
            for dx in range(-25, 26):
                Ps = np.roll(np.roll(P, dy, 0), dx, 1); i = (Ps & Q).sum(); un = (Ps | Q).sum(); 
                if i / un > best[0]: best = (i / un, dx, dy)
        print(f'  A img {a} -> T img {t}: best shift x {best[1]*4:+d} y {best[2]*4:+d} (IoU {best[0]:.3f}; at zero {(P & Q).sum() / (P | Q).sum():.3f})')
print('fine (full resolution, +-3 depth texels):')
for a, t in ((0, 3), (3, 0)):
    A, T = imgs[a], imgs[t]; za = depth(A); ha = hero(A) & np.isfinite(za); ht = hero(T); W, H = T['dW'], T['dH']
    u, v = proj(T, pts(A, ha, za)); ok = (u >= 0) & (v >= 0) & (u < W) & (v < H)
    pm = np.zeros((H, W), bool); pm[np.floor(v[ok] + 0.5).astype(int).clip(0, H - 1), np.floor(u[ok] + 0.5).astype(int).clip(0, W - 1)] = True
    pm2 = pm.copy(); pm2[1:] |= pm[:-1]; pm2[:-1] |= pm[1:]; pm2[:, 1:] |= pm[:, :-1]; pm2[:, :-1] |= pm[:, 1:]
    best = (-1, 0, 0)
    for dy in range(-3, 4):
        for dx in range(-3, 4):
            Ps = np.roll(np.roll(pm2, dy, 0), dx, 1); r = (Ps & ht).sum() / (Ps | ht).sum()
            if r > best[0]: best = (r, dx, dy)
    print(f'  A img {a} -> T img {t}: best shift x {best[1]:+d} y {best[2]:+d} depth texels (IoU {best[0]:.4f})')
