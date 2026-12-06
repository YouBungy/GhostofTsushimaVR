#include "../mod/src/grip_trace.h"
#include <cassert>
#include <cstdio>
using namespace grip_trace;
int main(){
  for(int hz:{30,36,45,60,72,75,80,90,100,120,144,165}){
    Watch w;
    Pose p{};p.aim=p.weighted=p.axis={1,0,0};p.rig=1;
    int triggers=0;
    for(int i=0;i<=hz*2;++i){
        const auto t=5000+i*1000/hz;
        p.sample=5000000000ull+uint64_t(i)*1000000000ull/hz;
        p.arm=p.sample;
        p.input=p.target={i*250.f/hz,0,0};
        if(i!=hz){p.fist=p.target;p.tip=p.fist;p.tip.y=72.f;}
        else {p.flags=5;p.arm-=10000000;}
        if(w.sample(p,t)){
            ++triggers;
            assert(w.peak.time==6000 && w.peak.flags==5 && w.peak.hand==0 && w.peak.tip==0 &&
                   w.peak.raw>1.f && w.peak.want>1.f && w.peak.skew==10 && w.async==1);
            assert(w.prior.time<6000 && w.after.time>6000 && w.repeats>0);
            w.emitted(t);
        }
        assert(!w.sample(p,t));
    }
    assert(triggers==1);
    p.origin++;p.sample+=10000000;p.target.x+=50;
    assert(!w.sample(p,8000) && !w.peak.time);
    w.lost();assert(!w.sample(p,8020) && !w.peak.time);
    p.sample+=10000000;p.arm=p.sample;p.fist=p.target;
    p.aim=p.weighted={0,1,0};assert(!w.sample(p,8030));
    p.sample+=10000000;p.arm=p.sample;
    assert(w.sample(p,8040) && w.peak.shown==0 && w.peak.weighted>70);
    w.clear();p.beforeContact=p.axis={1,0,0};w.sample(p,9000);
    for(int i=1;i<=3;++i){
        p.sample+=1000000000/hz;p.arm=p.sample;p.flags=1;
        p.beforeContact={std::cos(.12f*i),std::sin(.12f*i),0};
        w.sample(p,9000+i*1000/hz);
        auto partner=p;partner.flags|=128u;
        if(i==2)partner.axis={0,1,0};
        assert(!w.sample(partner,9000+i*1000/hz));
    }
    assert(w.pairs==3&&w.angularHolds==3&&w.longest==3&&w.pairDelta>75);
    w.emitted(9500);assert(!w.angularHolds&&!w.pairs&&!w.pairDelta);
  }
  puts("PASS grip trace at 12 rates: translation and angular stalls, before/after, repeated samples, new origin, lost palette");
}
