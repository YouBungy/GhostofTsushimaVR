# N-DLSS-M (night plan): the hand trail beyond the depth edge in the NATIVE images of an AFW capture.
# Every image in a capture is a native DLSS output with the drawn hero mask in bit 5 of its depth (nhero.h twin A).
# For each world texel (no hero bit, beyond 1.5 m) in a ring 1..R1 px outside the hero mask, is its colour nearer the hand's colour (the nearest hero
# texel, sampled 2 px inside the edge) than the world's own colour (the same direction, 12..16 px further out)? "trail-like" share in the ring, against
# the same share in a control ring 24..28 px out (chance). trail excess = ring - control; also the mean colour distance from the world reference.
# Usage: python3 -I ndlssm_trail.py afwcap_N.bin [...]
import sys, struct, glob, numpy as np
from scipy import ndimage as ndi
def load(path):
    parts = sorted(glob.glob(path + '*'), key=lambda s: (len(s), s)); return b''.join(open(p, 'rb').read() for p in parts)
def parse(d):
    assert d[:8] == b'GVAFWCAP'; ver, nImg, nRef = struct.unpack_from('<3I', d, 8); off = 272; imgs = []
    for i in range(nImg):
        f = struct.unpack_from('<4IQ7f4f3If3I3I3I3I4II7I', d, off)
        imgs.append(dict(eye=f[0], frame=f[3], dW=f[16], dH=f[17], near=f[19], flags=f[20], ok=f[22], cW=f[23], cH=f[24], cFmt=f[25], zW=f[26], zH=f[27], mvW=f[29], mvH=f[30], mvFmt=f[31], mvBpp=f[32])); off += 168
    off += 416 * nRef
    for im in imgs:
        im['coff'] = off; off += im['cW'] * im['cH'] * 4; im['zoff'] = off; off += im['zW'] * im['zH'] * 4
        if im['mvFmt']: off += im['mvW'] * im['mvH'] * im['mvBpp']
    return imgs
def colour(d, im):
    a = np.frombuffer(d, np.uint8, im['cW'] * im['cH'] * 4, im['coff']).reshape(im['cH'], im['cW'], 4).astype(np.float32)
    f = im['cFmt']
    if f in (87, 88, 90, 91, 92, 93): return a[:, :, [2, 1, 0]]
    if f in (27, 28, 29, 30): return a[:, :, :3]
    if f in (23, 24, 25):
        w = np.frombuffer(d, np.uint32, im['cW'] * im['cH'], im['coff']).reshape(im['cH'], im['cW'])
        return np.stack([(w & 1023), (w >> 10) & 1023, (w >> 20) & 1023], 2).astype(np.float32) * (255.0 / 1023.0)
    raise SystemExit(f'colour format {f}')
def run(path):
    d = load(path); imgs = parse(d); res = []
    for i, im in enumerate(imgs):
        raw = np.frombuffer(d, np.uint32, im['zW'] * im['zH'], im['zoff']).reshape(im['zH'], im['zW'])[:im['dH'], :im['dW']]
        hero = (raw & 32) != 0; s = (raw & ~np.uint32(63)).view(np.float32); geo = s > 0; vz = np.where(geo, im['near'] / np.where(geo, s, 1), np.inf)
        if hero.sum() < 500: print(f'{path} img {i}: no hero mask ({hero.sum()})'); continue
        C = colour(d, im)[:im['cH'], :im['cW']]
        # the colour image at the depth's size (nearest)
        ys = (np.arange(im['dH']) * im['cH'] // im['dH']); xs = (np.arange(im['dW']) * im['cW'] // im['dW']); C = C[ys][:, xs]
        dist, (iy, ix) = ndi.distance_transform_edt(~hero, return_indices=True)
        inner = ndi.binary_erosion(hero, iterations=2)
        di, (jy, jx) = ndi.distance_transform_edt(~inner, return_indices=True)
        world = ~hero & (vz > 1.5)
        H, W = hero.shape; yy, xx = np.mgrid[0:H, 0:W]
        out = []
        for lo, hi in ((1, 4), (24, 28)):
            m = world & (dist >= lo) & (dist <= hi)
            py, px = yy[m], xx[m]; ey, ex = iy[m], ix[m]                       # the nearest hero texel
            hy, hx = jy[ey, ex], jx[ey, ex]                                     # 2 px inside: the hand's colour there
            vy = (py - ey).astype(np.float32); vx = (px - ex).astype(np.float32); n = np.maximum(np.hypot(vy, vx), 1e-3); vy /= n; vx /= n
            ry = np.clip(np.round(py + vy * 14).astype(int), 0, H - 1); rx = np.clip(np.round(px + vx * 14).astype(int), 0, W - 1)   # the world reference further out
            ok = world[ry, rx]
            c = C[py, px][ok]; ch = C[hy, hx][ok]; cw = C[ry, rx][ok]
            dh = np.abs(c - ch).sum(1); dw = np.abs(c - cw).sum(1)
            out.append((ok.sum(), float((dh < dw).mean()) if ok.sum() else 0.0, float(dw.mean() / 3) if ok.sum() else 0.0))
        (n1, t1, e1), (n2, t2, e2) = out
        # A close wall may leave no world samples beyond the distance gate.
        # Zero observations are unavailable evidence, not a zero-trail result.
        if not n1 or not n2:
            print(f'{path.split("/")[-1]} img {i} eye {im["eye"]} frame {im["frame"]}: '
                  f'UNAVAILABLE: eligible ring/control texels {n1}/{n2}; no trail score')
            continue
        res.append((t1 - t2, e1 - e2))
        print(f'{path.split("/")[-1]} img {i} eye {im["eye"]} frame {im["frame"]}: hero {100*hero.mean():.1f} % | ring 1-4 px: {n1} texels, hand-like {100*t1:.1f} %, |c - world ref| {e1:.2f} | control 24-28 px: hand-like {100*t2:.1f} %, {e2:.2f} | TRAIL excess {100*(t1-t2):+.1f} pts, error excess {e1-e2:+.2f}')
    if res: a = np.array(res); print(f'{path.split("/")[-1]} MEAN over {len(res)} images: trail excess {100*a[:,0].mean():+.2f} pts, error excess {a[:,1].mean():+.2f}')
    else: print(f'{path.split("/")[-1]} UNAVAILABLE: no images with eligible ring and control samples; cannot assess native trails')
for p in sys.argv[1:]: run(p)
