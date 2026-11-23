#!/usr/bin/env python3
"""Exercise the real gameSwordScan child publication and native socket capture.

--source-root may point at a saved source tree to reproduce the pre-fix failure.
No game, proprietary captures, or controller input are required.
"""
import argparse
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--compiler", required=True)
    parser.add_argument("--source-root", type=Path, default=ROOT)
    args = parser.parse_args()
    compiler = Path(args.compiler)
    if compiler.is_dir():
        compiler /= "clang++.exe"
    source = (args.source_root / "mod/src/gotvr.cpp").read_text(encoding="utf-8")
    start = source.index("static void gameSwordScan(")
    end = source.index("    const int gb = sp.gameBlade", start)
    actual = source[start:end] + "    ++adultCalls;\n}\n"
    header = (args.source_root / "mod/src/native_hand_item.h").resolve().as_posix()
    output = ROOT / "build/training-socket-ownership-check"
    output.mkdir(parents=True, exist_ok=True)
    cpp = output / "actual.cpp"
    cpp.write_text(r'''
#include <atomic>
#include <array>
#include <vector>
#include <cassert>
#include <cstdio>
#include <limits>
#include "fbik.h"
#include "NATIVE_HEADER"
using u8=unsigned char;
namespace sword { constexpr int S_DRAWN=2; }
struct SwordPub {avatar_rig::Owner owner;int state=0,onHilt=0;};
static avatar_rig::Owner currentOwner{0x20000,4,634};
static SwordPub published{currentOwner,sword::S_DRAWN,1};
static int snapshotResult=0,adultCalls=0,entered=0;
static uint32_t frame=17;
static bool g_playFlat=false,cinematic=false;
static std::atomic<int> g_flatRender{0},parState{1},gameDrawn{0};
static float g_nativeUnitsPerM=100;
static int16_t *parents=nullptr;
static native_hand_item::Sample youngHeldItem;
static avatar_rig::Owner rigOwner(u8*,int count){auto o=currentOwner;o.joints=count;return o;}
static uint32_t frameCtr(){return frame;}
static int swordSnapshot(SwordPub &out){out=published;return snapshotResult;}
static void enterNativeSwordRig(avatar_rig::Owner){++entered;}
namespace vrin {static bool trainingCinematic(){return cinematic;}}
ACTUAL_SCAN
static std::array<int16_t,634> topology(){
    std::array<int16_t,634> p{};
    p[0]=-1;p[9]=8;p[15]=14;p[78]=15;p[582]=4;p[583]=582;
    p[616]=0;p[633]=632;p[559]=553;return p;
}
static std::vector<float> pose(bool parked){
    std::vector<float> p(634*16);
    for(int j=0;j<634;++j)for(int k=0;k<4;++k)p[j*16+k*5]=1;
    fing::Aff h=fing::fromPose(p.data()+559*16),g=h;
    h.t[0]=20;h.t[1]=-5;h.t[2]=90;
    const float axis[3]={0,0,1};const auto r=fbik::axisAngle(axis,.71f);
    memcpy(g.R,r.m,sizeof g.R);g.t[0]=1;g.t[1]=2;g.t[2]=3;
    fing::toPose(h,p.data()+559*16);fing::toPose(g,p.data()+617*16);
    auto item=fing::mul(h,g);if(parked){item.t[0]=-75;item.t[1]=18;item.t[2]=35;}
    fing::toPose(item,p.data()+616*16);return p;
}
static void scan(std::vector<float> &p,int count=634){gameSwordScan(nullptr,p.data(),count);}
static void expectCurrent(std::vector<float> &p){
    assert(gameDrawn==1&&youngHeldItem.valid);
    const auto before=p;
    // The solved owning wrist can move after capture; the weapon must follow
    // THAT wrist and THIS tick's authored grip, without changing anything else.
    p[559*16+12]+=11;p[559*16+14]-=2;
    const auto solved=p;
    const auto expected=fing::mul(fing::fromPose(p.data()+559*16),fing::fromPose(p.data()+617*16));
    assert(youngHeldItem.apply(currentOwner,frame,p.data(),true));
    const auto actual=fing::fromPose(p.data()+616*16);
    for(int k=0;k<9;++k)assert(fabsf(actual.R[k]-expected.R[k])<.00001f);
    for(int k=0;k<3;++k)assert(fabsf(actual.t[k]-expected.t[k])<.00001f);
    for(int j=0;j<634;++j)if(j!=616)assert(!memcmp(p.data()+j*16,solved.data()+j*16,64));
    const auto stable=p;
    assert(youngHeldItem.apply(currentOwner,frame,p.data(),true));assert(p==stable);
    assert(!youngHeldItem.apply({currentOwner.model,5,634},frame,p.data(),true));
    assert(!youngHeldItem.apply(currentOwner,frame+1,p.data(),true));
    assert(!youngHeldItem.apply(currentOwner,frame,p.data(),false));assert(p==stable);
}
int main(){
    auto par=topology();parents=par.data();
    auto normal=pose(false);scan(normal);expectCurrent(normal);
    auto parked=pose(true);scan(parked);
    assert(youngHeldItem.valid&&"published child draw lost to a shown parked native socket");
    expectCurrent(parked);
    ++frame;auto fresh=pose(true);fresh[617*16+12]=6;scan(fresh);expectCurrent(fresh);
    puts("PASS shown parked616: current wrist/authored grip, rotation, no stale pose or unrelated writes");
    // A stale drawn publication must not override the native cinematic owner.
    for(int gate=0;gate<9;++gate){
        published={currentOwner,sword::S_DRAWN,1};snapshotResult=0;
        g_playFlat=false;g_flatRender=0;cinematic=false;parState=1;
        if(gate==0)cinematic=true;
        if(gate==1)published.state=0;
        if(gate==2)published.onHilt=0;
        if(gate==3)g_playFlat=true;
        if(gate==4)g_flatRender=1;
        if(gate==5)published.owner.model++;
        if(gate==6)published.owner.epoch++;
        if(gate==7)snapshotResult=-1;
        if(gate==8)parState=0;
        auto p=pose(true);const auto before=p;scan(p);
        assert(!youngHeldItem.valid&&gameDrawn==0);
        assert(!youngHeldItem.apply(currentOwner,frame,p.data(),true));assert(p==before);
    }
    published={currentOwner,sword::S_DRAWN,1};snapshotResult=0;parState=1;
    g_playFlat=false;g_flatRender=0;cinematic=true;
    auto native=pose(false);scan(native);assert(youngHeldItem.valid); // original native capture retained
    cinematic=false;
    for(int joint:{559,617})for(int failure=0;failure<4;++failure){
        auto p=pose(true);
        if(failure==0)for(int k=0;k<12;++k)p[joint*16+k]=0;
        if(failure==1)p[joint*16+12]=std::numeric_limits<float>::quiet_NaN();
        if(failure==2)for(int r=0;r<3;++r)for(int c=0;c<3;++c)p[joint*16+r*4+c]=1;
        if(failure==3)p[617*16+12]=35;
        scan(p);assert(!youngHeldItem.valid&&gameDrawn==0);
    }
    auto optional=pose(true);for(int k=0;k<12;++k)optional[523*16+k]=0;
    scan(optional);assert(youngHeldItem.valid&&!youngHeldItem.supportValid);
    puts("PASS cinematic/stowed/flat/identity/epoch/invalid-grip refusal, optional support wrist retained");
    currentOwner.joints=655;published={currentOwner,sword::S_DRAWN,1};
    auto adult=pose(true);const auto before=adult;scan(adult,655);
    assert(adultCalls==1&&!youngHeldItem.valid&&adult==before);
    puts("PASS adult routing and transforms unchanged");
}
'''.replace("NATIVE_HEADER", header).replace("ACTUAL_SCAN", actual), encoding="utf-8")
    exe = output / "actual.exe"
    subprocess.run([str(compiler), "-std=c++17", "-O2", "-static", str(cpp),
                    "-I", str(ROOT / "mod/src"), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    main()
