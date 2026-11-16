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
print('images:', [(i, m['eye'], m['frame'], m['ok']) for i, m in enumerate(imgs)], 'refs (dst, A, B, T):', refs)
for (dst, a, b, t) in refs:
    A, T = imgs[a], imgs[t]; za, zt = depth(A), depth(T)
    for name, lo, hi in (('near (hands) < 0.9 m', 0.05, 0.9), ('background 3-30 m', 3.0, 30.0)):
        ma = (za > lo) & (za < hi); mt = (zt > lo) & (zt < hi)
        if ma.sum() < 50 or mt.sum() < 50: print(f'ref dst {dst}: {name}: too few texels (A {ma.sum()}, T {mt.sum()})'); continue
        u, v = proj(T, pts(A, ma, za)); vt, ut = np.nonzero(mt)
        if name.startswith('near'):
            print(f'ref dst {dst} A frame {A["frame"]} T frame {T["frame"]}: {name}: A texels {ma.sum()} reprojected centroid x {u.mean():.1f} y {v.mean():.1f} | T near mask centroid x {ut.mean():.1f} y {vt.mean():.1f} | offset {u.mean()-ut.mean():+.1f} px, {v.mean()-vt.mean():+.1f} px (render size {T["dW"]}x{T["dH"]})')
        else:   # background: per reprojected texel, the depth T has there vs the reprojected depth
            ui = np.round(u).astype(int); vi = np.round(v).astype(int); ok = (ui >= 0) & (ui < T['dW']) & (vi >= 0) & (vi < T['dH']); Pw = pts(A, ma, za)[ok]
            R = quat(T['q']); zz = -((R.T @ (Pw - np.array(T['p'])).T).T)[:, 2]; rel = np.abs(zt[vi[ok], ui[ok]] - zz) / zz
            print(f'ref dst {dst}: {name}: {ok.sum()} texels land inside T, depth agrees within 2 % at {100*(rel < 0.02).mean():.1f} % (the reprojection itself is right)')
print('--- near band 0.25-0.9 m, clipped to the image, best horizontal shift of the reprojected mask against T\'s mask ---')
for (dst, a, b, t) in refs:
    A, T = imgs[a], imgs[t]; za, zt = depth(A), depth(T); W, H = T['dW'], T['dH']
    ma = (za > 0.25) & (za < 0.9); mt = (zt > 0.25) & (zt < 0.9)
    Pw = pts(A, ma, za); u, v = proj(T, Pw); ui = np.round(u).astype(int); vi = np.round(v).astype(int); ok = (ui >= 0) & (ui < W) & (vi >= 0) & (vi < H)
    R = np.zeros((H, W), bool); R[vi[ok], ui[ok]] = True
    R2 = R[::4, ::4]; M2 = mt[::4, ::4]; best = None
    for s in range(-60, 61):
        sh = np.roll(R2, s, axis=1); inter = (sh & M2).sum(); uni = (sh | M2).sum(); iou = inter / max(uni, 1)
        if best is None or iou > best[1]: best = (s * 4, iou)
    iou0 = (R2 & M2).sum() / max((R2 | M2).sum(), 1)
    zz = -((quat(T['q']).T @ (Pw[ok] - np.array(T['p'])).T).T)[:, 2]; agree = np.abs(zt[vi[ok], ui[ok]] - zz) / zz < 0.05
    print(f'ref dst {dst}: A near texels {ma.sum()} ({ok.sum()} land in T), T near texels {mt.sum()} | overlap with no shift {iou0:.3f}, best shift {best[0]:+d} px (overlap {best[1]:.3f}) | landed texels whose depth T agrees with (5 %): {100*agree.mean():.1f} %')
