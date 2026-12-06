#include "../mod/src/theatre_surface.h"
#include "gotvr_shared.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <utility>

struct Source {
    bool valid=true;
    uint32_t epoch=1,flags=GV_SLOT_FLAT|GV_SLOT_THEATER,tex=0,frame=1,guideCutSerial=0;
    uint64_t fence=1;
};
static constexpr unsigned both=GV_SLOT_FLAT|GV_SLOT_THEATER;
static unsigned checked=0;
static void check(bool b,const char* reason){if(!b){std::fprintf(stderr,"FAIL %s\n",reason);std::exit(1);}++checked;}
int main(){
    Source shown[2]{};shown[1].tex=1;Source same[2]={shown[0],shown[1]};
    auto use=[&](const Source (&pair)[2],unsigned epoch=1,bool l=true,bool r=true){return theatre_surface::reusable(shown,pair,epoch,both,l,r);};
    check(use(same),"both released full flat surfaces can be retained");
    check(!use(same,2)&&!use(same,1,false,true)&&!use(same,1,true,false),"new epoch, first flat frame or recreated chain forces a real copy");
    for(int eye=0;eye<2;++eye){
        auto changed=[&](auto f){Source next[2]={shown[0],shown[1]};f(next[eye]);return !use(next);};
        check(changed([](Source &s){s.frame++;})&&changed([](Source &s){s.fence++;})&&changed([](Source &s){s.tex++;}),"each eye source identity is checked");
        check(changed([](Source &s){s.valid=false;})&&changed([](Source &s){s.epoch++;})&&changed([](Source &s){s.guideCutSerial++;}),"invalid source, mixed epoch and camera cut refresh");
        check(changed([](Source &s){s.flags=GV_SLOT_FLAT;})&&changed([](Source &s){s.flags=GV_SLOT_THEATER;})&&changed([](Source &s){s.flags=GV_SLOT_NATIVE;}),"flat alone, real stereo cinema and gameplay never reuse through this policy");
        check(changed([](Source &s){s.flags|=GV_SLOT_CROP169;}),"crop or presentation flag change stays visible");
    }
    shown[0].fence=same[0].fence=0;check(!use(same),"unpublished zero fence");
    std::printf("Theatre surface PASS: %u independent assertions, identity and both-eye transitions.\n",checked);
}
