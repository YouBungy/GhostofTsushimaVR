# N-AFW-2 (plan 0c item 2): the drawn hero mask as published - bit 5 of each image's depth words (nhero.h twin A). Per image: how many texels carry it,
# their depth range, near texels (< 0.9 m) without it, and a PNG (grey = depth, red = hero bit) per image. Usage: python3 -I mask_check.py afwcap_N.bin outdir
import sys, os, numpy as np
exec(open(os.path.join(os.path.dirname(__file__), 'n2_same_moment_hands.py')).read().split("print('images:'")[0])
summary_only = len(sys.argv) > 2 and sys.argv[2] == '--summary-only'
if not summary_only:
    from PIL import Image
    out = sys.argv[2]; os.makedirs(out, exist_ok=True)
for i, im in enumerate(imgs):
    raw = np.frombuffer(d, np.uint32, im['zW'] * im['zH'], im['zoff']).reshape(im['zH'], im['zW'])[:im['dH'], :im['dW']]
    hero = (raw & 32) != 0; vz = depth(im); geo = np.isfinite(vz)
    nh = hero.sum(); near = geo & (vz < 0.9); nearNo = near & ~hero; farHero = hero & (vz > 1.5)
    hz = vz[hero]
    flags = struct.unpack_from('<I', d, 272 + i * 168 + 84)[0]
    label = f'img {i} eye {im["eye"]} frame {im["frame"]} flags {flags} coherent {im["ok"]}'
    print(f'{label}: hero texels {nh} ({100*nh/hero.size:.2f} %), depth {np.percentile(hz,1):.2f}-{np.percentile(hz,99):.2f} m (median {np.median(hz):.2f}) | '
          f'near < 0.9 m: {near.sum()} texels, {100*(near & hero).sum()/max(near.sum(),1):.1f} % marked, unmarked {nearNo.sum()} | hero texels beyond 1.5 m {farHero.sum()}' if nh else f'{label}: no hero texels; near < 0.9 m {near.sum()}')
    if flags & 16 and not nh:
        print('  WARNING: advertised hero mask is empty; inspect native colour/draw provenance before treating it as no foreground.')
    if summary_only:
        continue
    g = np.clip(1.0 - np.log10(np.where(geo, vz, 100.0)) / 2.0, 0, 1); rgb = np.stack([g, g, g], 2); rgb[hero] = [1, 0, 0]; rgb[nearNo] = [0, 0.6, 1]
    Image.fromarray((rgb * 255).astype(np.uint8)).resize((im['dW'] // 3, im['dH'] // 3)).save(os.path.join(out, f'mask_img{i}.png'))
