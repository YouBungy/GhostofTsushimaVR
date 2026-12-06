"""Exercise the native guard-origin readout with a raw entry or a verified original trampoline."""
import argparse
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--compiler",type=Path,required=True)
args=parser.parse_args()
work=root/"build/guard-origin";work.mkdir(exist_ok=True,parents=True)
s=(root/"mod/src/gotvr.cpp").read_text(encoding="utf-8")
a=s.index("static void bfxWPosSet(const Sig& entry){")
b=s.index("// 30 Nov (owner:",a)
fixture=r"""
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
using u8=unsigned char;
struct Sig{const char *label;unsigned rva;};
using FnWPos=float*(*)(u8*,float*);
static FnWPos pWPosVr=nullptr,oWalkPosition=nullptr;
static bool approved=true,asScratch=true;
static int checks=0,calls=0;static u8 *g_base=nullptr;
alignas(16) static u8 tpl[0x160]{},hero[0x400]{},gear[0x400]{};
static struct {float unitsPerM=100;}g_cfg;
static bool checkSig(const Sig &){++checks;return approved;}
static bool readable(const void *p,size_t){return p!=nullptr;}
static bool bfxEntity(u8 *p){return p==hero||p==gear;}
static bool bfxIsTpl(u8 *p,unsigned long long){return p==tpl;}
static bool validSample=true;
static float *position(u8* node,float*out){
    static float reused[4]{};
    ++calls;auto *p=asScratch?reused:out;
    p[0]=node==tpl?1025.f:1000.f;p[1]=node==tpl?1960.f:2000.f;p[2]=node==tpl?3230.f:3200.f;
    if(!validSample)p[1]=std::numeric_limits<float>::quiet_NaN();return p;
}
"""
fixture+=s[a:b]
fixture+=r"""
int main(){
    constexpr unsigned offset=64;
    g_base=(u8*)((std::uintptr_t)&position-offset);Sig entry{"position",offset};
    *(u8**)(tpl+0x38)=gear;
    approved=false;bfxWPosSet(entry);assert(!pWPosVr&&checks==1);
#ifdef GOTVR_ISOLATED_VR_TEST
    oWalkPosition=position;checks=0;bfxWPosSet(entry);
    assert(pWPosVr==position&&!checks);
#else
    approved=true;checks=0;bfxWPosSet(entry);assert(pWPosVr==position&&checks==1);
#endif
    float d=0,z=0;
    for(int i=0;i<2;++i){asScratch=i;calls=0;
        assert(bfxRel(tpl,hero,&d,&z)&&calls==2&&std::fabs(d-std::sqrt(25.*25.+40.*40.+30.*30.))<.001&&z==30);}
    validSample=false;assert(!bfxRel(tpl,hero,&d,&z));
    validSample=true;calls=0;assert(!bfxRel(gear,hero,&d,&z)&&calls==0);
    std::puts("PASS native guard template world readout: current role, original callable, copied return, finite positions and untrusted objects");
}
"""
cpp=work/"probe.cpp";cpp.write_text(fixture,encoding="utf-8")
for name,options in [("normal",[]),("isolated",["-DGOTVR_ISOLATED_VR_TEST"])]:
    exe=work/(name+".exe")
    subprocess.run([args.compiler/"clang++.exe","-std=c++17","-O2","-static",*options,cpp,"-o",exe],check=True)
    subprocess.run([exe],check=True)
