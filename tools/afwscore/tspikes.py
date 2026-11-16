import json,sys
def sp(l,th):
    n=0; big=0
    for i in range(1,len(l)-1):
        d=l[i]-(l[i-1]+l[i+1])/2
        if abs(d)>th and (l[i]-l[i-1])*(l[i]-l[i+1])>0: n+=1; big=max(big,abs(d))
    return n,big
for f in sys.argv[1:]:
    d=json.load(open(f))
    L=d['meanLumaLeft']; R=d['meanLumaRight']
    print(f, 'diffs',d['diffs'],'skipped',d['skipped'],'MAD L/R',d['meanAbsDiffLeft'],d['meanAbsDiffRight'],
      '| one-frame luma spikes >0.15: L %d (max %.2f) R %d (max %.2f)'%(sp(L,0.15)+sp(R,0.15)),
      '| >0.4: L %d R %d'%(sp(L,0.4)[0],sp(R,0.4)[0]), 'frames',len(L))
