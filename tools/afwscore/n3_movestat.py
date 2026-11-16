# N3 (night plan): how much of each captured image the game marks MOVING (depth bit 4) outside the hero mask (bit 5), and the motion
# vectors there against the still world - the share N3 (A moved by its object motion) could act on. Usage: python3 -I n3_movestat.py afwcap_N.bin ...
import sys, numpy as np
import os; exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'ndlssm_trail.py')).read().split('def colour')[0])
import struct
for path in sys.argv[1:]:
    d=load(path); imgs=parse(d); ver,nImg,nRef=struct.unpack_from('<3I',d,8)
    off=272+168*nImg; refs=[struct.unpack_from('<4i',d,off+416*r) for r in range(nRef)]
    for i,im in enumerate(imgs):
        raw=np.frombuffer(d,np.uint32,im['zW']*im['zH'],im['zoff']).reshape(im['zH'],im['zW'])[:im['dH'],:im['dW']]
        mov=(raw&16)!=0; hero=(raw&32)!=0; geo=(raw&~np.uint32(63))>0
        s=f'{path.split("/")[-1]} img {i} eye {im["eye"]} frame {im["frame"]}: moving bit {100*mov.mean():.2f} % (non-hero {100*(mov&~hero).mean():.2f} %), hero {100*hero.mean():.1f} %'
        if im['mvFmt']:
            mvW,mvH=im['mvW'],im['mvH']; mo=im['zoff']+im['zW']*im['zH']*4
            if im['mvBpp']==4:
                h=np.frombuffer(d,np.float16,mvW*mvH*2,mo).reshape(mvH,mvW,2).astype(np.float32)
            else:
                h=np.frombuffer(d,np.float32,mvW*mvH*2,mo).reshape(mvH,mvW,2)
            mag=np.hypot(h[...,0]*im['dW'],h[...,1]*im['dH'])
            ys=np.arange(im['dH'])*mvH//im['dH']; xs=np.arange(im['dW'])*mvW//im['dW']; M=mag[ys][:,xs]
            nm=mov&~hero&geo
            s+=f' | MV px: median all {np.median(M[geo]):.2f}, moving non-hero median {np.median(M[nm]) if nm.any() else 0:.2f} (p90 {np.percentile(M[nm],90) if nm.any() else 0:.2f}), static p90 {np.percentile(M[geo&~mov],90):.2f}; mv fmt {im["mvFmt"]} {mvW}x{mvH}'
        print(s)
    print('  refs (dst,A,B,T):',refs)
