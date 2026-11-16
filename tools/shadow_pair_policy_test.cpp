#include "../mod/src/shadow_pair_policy.h"
#include <cstdio>
int main() {
    int failures=0;
    for(int mask=0;mask<2;++mask) for(int companion=0;companion<2;++companion)
    for(int motion=0;motion<2;++motion) {
        int a=1,b=1,copies=0;
        const bool restored=shadow_pair::restore(mask,companion,motion,
            [&]{a=0;++copies;},[&]{b=0;++copies;});
        const bool complete=mask&&companion&&motion;
        failures += restored!=complete || copies!=(complete?2:0) || a!=b;
    }
    // Replay alternating frames from a cold bank. Old code saved the companion
    // only after restoring the mask: L's first return became mask=L, partner=R.
    bool mh[2]{},ch[2]{}; int last=-1;
    int mask=0,companion=0,restores=0;
    for(int frame=0;frame<40;++frame) {
        int eye=frame&1;
        if(frame==12 || frame==24) { // either resource recreated / camera cut
            mh[0]=mh[1]=ch[0]=ch[1]=false;last=-1;
        }
        if(last>=0) {
            mh[last]=ch[last]=true;
            bool r=shadow_pair::restore(mh[eye],ch[eye],true,
                [&]{mask=eye;},[&]{companion=eye;});
            restores+=r;
            failures+=mask!=companion;
            if(frame%12>=2) failures+=!r;
        }
        mask=companion=eye;last=eye;
    }
    failures+=restores==0;
    // A skipped producer breaks continuity. Merely clearing previousEye (the
    // old path) lets a stale eye texture reappear with a newer previous camera.
    mh[0]=mh[1]=ch[0]=ch[1]=true;last=1;
    shadow_pair::invalidate(mh,ch,last);
    failures+=last!=-1 || mh[0] || mh[1] || ch[0] || ch[1];
    mh[0]=ch[0]=true; // first returning render primes only its own eye
    int copies=0;
    failures+=shadow_pair::restore(mh[1],ch[1],true,[&]{++copies;},[&]{++copies;});
    failures+=copies!=0;
    std::printf("Shadow history pair: %s (%d failures)\n",failures?"FAIL":"PASS",failures);
    return failures?1:0;
}
