#include "../mod/src/contact_feedback.h"
#include <cstdio>
using namespace contact_feedback;
using K=contact_material::Kind;
int main(){
    BatchGate gate;ImpactSound s;
    Contact c{100,{-1.f,.8f,0},{},{1,0,0}};c.shownSlide=.8f;c.sound=K::Metal;c.position={0,0,0};
    unsigned taps=0,sounds=0;
    gate.stepAt(1000000000,1,true,true,nullptr,0,1,&s);
    for(unsigned f=1;f<=100;++f){
        c.surface=100+(f-1)/14;c.position.y+=.0088f;
        auto result=gate.stepAt(1000000000+uint64_t(f)*11000000,1,true,true,&c,1,1,&s);
        taps+=result.milliseconds!=0;sounds+=s.surface!=0;
    }
    std::printf("flat metal wall, 100 continuous samples, eight adjacent collider IDs: %u impact pulses, %u sounds, sustained sliding %.5f\n",taps,sounds,gate.scrape);
    if(taps!=1||sounds!=1||gate.scrape<=0)return 1;
    // A distinct perpendicular face, separated parallel surface or a physical break must still hit.
    for(int control=0;control<3;control++){
        BatchGate g;ImpactSound sound;
        Contact a{11,{-1.f,-1.f,0},{},{1,0,0}};a.sound=K::Metal;a.shownSlide=1;
        g.stepAt(1000000000,1,true,true,nullptr,0,1,&sound);
        for(unsigned f=1;f<=18;++f)g.stepAt(1000000000+uint64_t(f)*11000000,1,true,true,&a,1,1,&sound);
        if(control==0)a.normal={0,1,0};
        if(control==1)a.position.x+=.2f;
        if(control==2)g.stepAt(1210000000,1,true,true,nullptr,0,1,&sound);
        a.surface=12;
        const auto q=g.stepAt(1221000000,1,true,true,&a,1,1,&sound);
        if(!q.milliseconds||!sound.surface)return 2+control;
    }
    std::puts("perpendicular edge, separated parallel wall and physical separation still impact");
}
