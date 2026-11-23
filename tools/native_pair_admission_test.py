"""Run actual pair/independent allocators through optical host-reader interleaving."""
from pathlib import Path
import argparse
import re
import subprocess

repo=Path(__file__).resolve().parents[1]
out=repo/'build/native-pair-admission-check'
out.mkdir(parents=True,exist_ok=True)
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--compiler',type=Path,required=True)
ap.add_argument('--source',type=Path,default=repo/'mod/src/gotvr.cpp')
args=ap.parse_args()
source=args.source.read_text()
gate=re.search(r'const bool pairedReservation=[^;]+;',source).group()
assert 'S->nativeFgPace' in gate
cpp=r'''
#include <cwchar>
#include "native_pair_lease.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
static GvShared shared{};static GvShared *S=&shared;
struct Packet {bool nativePair=true,flat=false;};
static bool reservation(Packet pk){
''' + gate + r'''
    return pairedReservation;
}
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static bool complete(unsigned frame){
    for(int a=0;a<3;++a)for(int b=0;b<3;++b)
        if(S->slot[0][a].frame==frame&&S->slot[1][b].frame==frame)return true;
    return false;
}
static void midPairInspection(int guided,int optical,const char *name){
    std::memset(S,0,sizeof(*S));S->texGen=1;S->nativeFgPace=guided;S->opticalFgMultiplier=optical;
    for(int e=0;e<2;++e)for(int b=0;b<3;++b){
        S->slot[e][b].tex=e*3+b;S->slot[e][b].frame=100+2*b;S->slotEpoch[e][b]=7;
    }
    const bool paired=reservation({});GvNativePairWrite pair;uint32_t next[2]{};
    pair.boundary(S,paired,0,7,106);
    {GvWriteLease write(S);const int b=paired?pair.first(write,0,7,106):write.reserve(next[0],0,3);
     check(b>=0,"first eye has a destination");gvInvalidateImage(S,unsigned(b));S->slot[0][b].frame=106;}
    // host.cpp inspects all six slots and takes a reader lease before checking
    // each candidate's metadata. This transient inspection can occur between
    // the two copyFrame callbacks, even if none of the right images is selected.
    bool taken[3]{};int readers=0;
    for(int b=0;b<3;++b){GvLeaseAtomic a{&S->imageLease[3+b]};taken[b]=image_lease::claim(a,1,image_lease::Reader);readers+=taken[b];}
    pair.boundary(S,paired,1,7,107);
    int second=-1;
    {GvWriteLease write(S);second=paired?pair.second(write,1,7,107):write.reserve(next[1],3,3);
     if(second>=0){gvInvalidateImage(S,unsigned(3+second));S->slot[1][second].frame=106;}}
    std::printf("%s mid-pair inspection: paired=%d borrowed-right=%d right-copy-slot=%d complete106=%d\n",name,paired,readers,second,complete(106));
    check(second>=0&&complete(106),"host candidate inspection must not strand an admitted first eye");
    for(int b=0;b<3;++b)if(taken[b]){GvLeaseAtomic a{&S->imageLease[3+b]};check(image_lease::release(a,1,image_lease::Reader),"reader ownership intact");}
    for(auto &lease:S->imageLease)check(lease==0,"pair completion leaves no writer behind");
}
static void scenario(int guided,int optical,const char *name){
    std::memset(S,0,sizeof(*S));S->texGen=1;S->nativeFgPace=guided;S->opticalFgMultiplier=optical;
    for(int e=0;e<2;++e)for(int b=0;b<3;++b){
        S->slot[e][b].tex=e*3+b;S->slot[e][b].frame=100+2*b;S->slotEpoch[e][b]=7;
    }
    // The host acquires candidates one image at a time, while the producer's
    // eye callbacks run independently. Keep two different slots unavailable.
    GvLeaseAtomic leftReader{&S->imageLease[0]},rightReader{&S->imageLease[4]};
    check(image_lease::claim(leftReader,1,image_lease::Reader),"left host read");
    check(image_lease::claim(rightReader,1,image_lease::Reader),"right host read");
    const bool paired=reservation({});GvNativePairWrite pair;uint32_t next[2]{};
    for(int e=0;e<2;++e){
        pair.boundary(S,paired,e,7,106+e);
        GvWriteLease write(S);
        const int b=paired?(e==0?pair.first(write,e,7,106):pair.second(write,e,7,107)):
            write.reserve(next[e],e*3,3);
        check(b>=0,"nonblocking destination exists");
        gvInvalidateImage(S,unsigned(e*3+b));S->slot[e][b].frame=106;
        check(leftReader.load()==image_lease::token(1,image_lease::Reader),"left GPU lease preserved");
        check(rightReader.load()==image_lease::token(1,image_lease::Reader),"right GPU lease preserved");
    }
    const bool old100=complete(100),old102=complete(102),old104=complete(104);
    std::printf("%s: paired=%d complete100=%d complete102=%d complete104=%d new106=%d\n",name,paired,old100,old102,old104,complete(106));
    check(complete(106),"both new eye images published");
    check(old100&&old102,"reader interleaving must not destroy both pending complete pairs");
    check(image_lease::release(leftReader,1,image_lease::Reader),"left read released");
    check(image_lease::release(rightReader,1,image_lease::Reader),"right read released");
    for(auto &lease:S->imageLease)check(lease==0,"no extra writer lease survives completed pair");
}
int main(){
    midPairInspection(2,0,"guided2x");midPairInspection(0,2,"optical2x");midPairInspection(0,3,"optical3x");
    midPairInspection(0,4,"optical4x");midPairInspection(0,1,"optical active/unknown factor");
    scenario(2,0,"guided2x");scenario(0,2,"optical2x");scenario(0,3,"optical3x");
    scenario(0,4,"optical4x");scenario(0,1,"optical active/unknown factor");
    S->nativeFgPace=0;S->opticalFgMultiplier=0;check(!reservation({}),"disabled FG keeps independent behavior");
    for(int mode=0;mode<2;++mode){
        S->nativeFgPace=mode?2:0;S->opticalFgMultiplier=mode?0:2;
        check(!reservation({true,true}),"flat image excluded");
        check(!reservation({false,false}),"AFW/AER non-native image excluded");
    }
    std::puts("reservation integration: PASS (production predicate and allocators; optical/guided ownership, exclusions)");
}
'''
name='native_pair_admission'
src,exe=out/(name+'.cpp'),out/(name+'.exe')
src.write_text(cpp)
subprocess.run([str(args.compiler/'clang++.exe'),'-std=c++17','-static','-O2','-I'+str(repo/'mod/src'),str(src),'-o',str(exe)],check=True)
result=subprocess.run([str(exe)],capture_output=True,text=True)
(out/(name+'.log')).write_text(result.stdout+result.stderr)
print(result.stdout+result.stderr,end='')
raise SystemExit(result.returncode)
