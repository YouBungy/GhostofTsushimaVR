#include "../mod/src/segment_query.h"
#include <cstdio>
#include <limits>
using namespace segment_query;
static int mode=0,calls=0;static void *owner=(void*)0x1000;
static bool yes(void *context,const void *collider) {return context==owner && collider==(void*)0x2000;}
static bool no(void *,const void *) {return false;}
static int native(void *manager,unsigned flags,unsigned count,const Ray *rays,const Filter *f,
                  NativeHit **heads,unsigned capacity,NativeHit *storage) {
    ++calls;
    if(manager!=owner||flags!=0||count!=2||capacity!=Scratch::capacity||rays[0].from[2]!=1)return -99;
    if(mode==1)return -1;
    if(!f->accepts(f->context,(void*)0x2000))return 0;
    storage[0]={};storage[0].normal[2]=1;storage[0].fraction=.5f;storage[0].collider=0x2000;
    heads[0]=&storage[0];
    if(mode==2)heads[0]=(NativeHit*)((std::uintptr_t)storage+1);
    if(mode==3)storage[0].next=storage;
    if(mode==4)storage[0].fraction=std::numeric_limits<float>::quiet_NaN();
    if(mode==5)storage[0].normal[2]=2;
    if(mode==6)heads[1]=heads[0];
    if(mode==7)return 0;
    if(mode==8)storage[0].point[0]=std::numeric_limits<float>::infinity();
    if(mode==9)storage[0].fraction=1.1f;
    if(mode==10)storage[0].collider=0;
    return 1;
}
static int broad(void *manager,unsigned flags,unsigned count,const Ray *r,const Filter *f,
                 NativeHit **,unsigned capacity,NativeHit*){
    ++calls;
    if(manager!=owner||flags||count!=1||capacity!=Scratch::capacity||
       r->from[0]!=-1||r->from[1]!=-2||r->from[2]!=-3||
       r->to[0]!=1||r->to[1]!=2||r->to[2]!=3||r->from[3]||r->to[3])return -99;
    if(mode==12)return -1;
    const unsigned n=mode==11?257:3;
    for(unsigned i=0;i<n;++i){
        const auto p=(const void*)(uintptr_t(0x2000)+i*0x40);
        if(f->accepts(f->context,p)||f->accepts(f->context,p))return -98;
    }
    if(mode==13)f->accepts(f->context,nullptr);
    return 0;
}
int main() {
    Scratch s;Ray r[2]{};r[0].from[2]=1;r[0].to[2]=-1;r[1].from[0]=5;r[1].to[0]=6;
    Hit h[2];Filter f{yes,owner};int failed=0;
    auto check=[&](bool pass,const char *what){if(!pass){++failed;std::printf("FAIL %s\n",what);}};
    check(closest(native,owner,r,2,f,s,h)==Status::Ok&&h[0].touching&&!h[1].touching&&h[0].fraction==.5f,"native positive and miss");
    check(closest(native,owner,r,2,Filter{no,nullptr},s,h)==Status::Ok&&!h[0].touching,"filter negative control clears old hit");
    for(mode=1;mode<=10;++mode)check(closest(native,owner,r,2,f,s,h)!=Status::Ok&&!h[0].touching&&!h[1].touching,"malformed result refuses whole batch");
    mode=0;const int before=calls;r[0].from[3]=1;
    check(closest(native,owner,r,2,f,s,h)==Status::InvalidInput&&calls==before,"fourth component is not guessed radius");
    r[0].from[3]=0;r[0].to[1]=std::numeric_limits<float>::infinity();
    check(closest(native,owner,r,2,f,s,h)==Status::InvalidInput&&calls==before,"nonfinite input never reaches engine");
    check(closest(native,owner,r,65,f,s,h)==Status::InvalidInput&&calls==before,"oversized request refused before output write");
    Candidates out;const float minimum[]={-1,-2,-3},maximum[]={1,2,3};mode=0;
    check(candidates(broad,owner,minimum,maximum,s,out)==Status::Ok&&out.count==3&&out.collider[2]==0x2080,"AABB diagonal and deduplicated reject-all enumeration");
    mode=11;check(candidates(broad,owner,minimum,maximum,s,out)==Status::CapacityExceeded&&out.count==0,"candidate overflow is not a partial scene");
    mode=12;check(candidates(broad,owner,minimum,maximum,s,out)==Status::NativeFailure&&out.count==0,"enumeration native failure clears output");
    mode=13;check(candidates(broad,owner,minimum,maximum,s,out)==Status::InvalidResult&&out.count==0,"null collider is invalid");
    const int unchanged=calls;
    check(candidates(broad,owner,maximum,minimum,s,out)==Status::InvalidInput&&calls==unchanged,"reversed bounds never queried");
    std::printf("segment query boundary: %s\n",failed?"FAIL":"PASS");return failed?1:0;
}
