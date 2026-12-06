"""Compile the shipping support turn and exercise visual tracking independently of the game."""
import argparse
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--compiler", required=True, type=Path)
args = parser.parse_args()
src = (root / "mod/src/gotvr.cpp").read_text(encoding="utf8")
begin = src.index("static void twoSteer(")
two_steer = src[begin:src.index("static bool circumC(", begin)]
begin = src.index("float tg[3]={a1", src.index("bool visualSupportDiffers"))
solve = src[begin:src.index("float H1[3]", begin)]
begin = src.index("if (ww > 0.0f && fistLocOk[side] && A.frame")
fit = src[begin:src.index("        { const float *Sh =", begin)]

code = r'''
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "fbik.h"
#include "draw_visual.h"
namespace fp {
$two_steer
}
static void check(bool ok, const char *name) {
    if(!ok){std::fprintf(stderr,"FAIL %s\n",name);std::exit(1);}
}
constexpr float deg=57.2957795f;
static float angle(atk::V3 v){return std::atan2(v.y,v.x)*deg;}
// Stage between the published weighted blade axis and the scenery solver.
// Use the live controller-to-wrist correction and actual FBIk reach clamp.
static void gripFit(float a, float tilt, float distance) {
    constexpr int side=1,spk=0;
    const float ww=1,rotOnlyAx=0;
    struct { bool katOk=true; float dSnapW=1; } sp;
    float pose[5*16]{};
    for(int i=0;i<5;i++)pose[16*i]=pose[16*i+5]=pose[16*i+10]=pose[16*i+15]=1;
    pose[28]=5;pose[44]=35;pose[60]=62;pose[76]=64;
    fbik::Arm A{};A.clav=0;A.sh=1;A.el=2;A.hand=3;A.upper=30;A.lower=27;
    A.frame=true;A.fl[0]=1;A.tl[1]=1;
    for(int i=0;i<4;i++)for(int j=i?i:1;j<5;j++)A.sub[i][A.nSub[i]++]=j;
    const float ca=std::cos(a),sa=std::sin(a),ct=std::cos(tilt),st=std::sin(tilt);
    fbik::Target T{{distance,15,-5},{ca,sa,0},{-sa,ca,0},true};
    const float Am[]={ca*ct,sa*ct,st},P0raw[]={distance,15,-5};
    float P0[3];std::memcpy(P0,P0raw,sizeof(P0));
    bool fistLocOk[2]={true,true},drawnTgtOk=false;
    int nSnapped[2]{};
    float fistGl[2][3]={{},{3,1,-1}},fistDl[2][3]={{},{1,0,0}};
    float drawnTgtP[3]{},drawnTgtA[3]{};
    $fit
    check(drawnTgtOk,"right grip was fitted");
    fbik::Params params;params.stretch=.6f;
    fbik::solveArm(pose,A,side,T,1,params);
    const float* actual=pose+3*16;
    check(fbik::dot3(actual,Am)>.99994f,"rotation frozen before contact");
}
int main(){
    atk::Cfg cfg{};
    cfg.weight=1;cfg.sagDeg=3;cfg.twoHandFactor=.33f;
    constexpr float mixed[]={.011f,.017f,.040f,.048f,.080f,.010f,.028f,.020f};
    unsigned n=0;
    for(unsigned hz:{20,24,30,36,45,60,72,80,90,120,144,165,0}){
        auto interval=[&](int i){return hz?1.f/hz:mixed[i%8];};
        for(float initial:{30.f,120.f,179.42704f}){
            draw_visual::Steering adultSteering;
            support_grip::Steering reference;
            draw_visual::Follow follow;
            draw_visual::Sample sample{1000000000,1,2,3,4,5,{.35f,.5f,.1f},0};
            const float a1[]={1,0,0}, u=1, tw2=1;
            const float gripM[2][16]={{},{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};
            for(int i=0;i<80;i++){
                const float dt=interval(i);
                const bool usableSupport=(i%11!=7);
                const float a=(i%2?-1.f:1.f)*initial/deg;
                const float grip[2][3]={{13*cosf(a),13*sinf(a),0},{}};
                $solve
                float baseline[]={1,0,0}, line[]={grip[0][0],grip[0][1],0};
                if(usableSupport){fbik::norm3(line);fp::twoSteer(a1,line,1.f,baseline);}
                reference.step(gripM[1],usableSupport,dt,baseline);
                check(!memcmp(tg,baseline,sizeof tg),"physical direction or recovery changed");
                if(initial<=120)check(!memcmp(shown,tg,sizeof tg),"ordinary support changed");
                float axis[3];fbik::rotv(fbik::scaled(fbik::arc(a1,shown),.5f),a1,axis);
                sample.ns+=std::llround(dt*1e9);
                const auto weighted=follow.step(sample,{axis[0],axis[1],axis[2]},1,cfg);
                if(initial>179){
                    check(std::fabs(std::atan2(axis[1],axis[0])*deg)<.01f,"singular support flip");
                    check(std::fabs(angle(weighted))<.01f,"weighted flip after support loss");
                }
                ++n;
            }
        }
        // A fast change of direction legitimately trails the grip. No sustained
        // unchanged pose, runaway inertia or repeated skin-job advancement.
        draw_visual::Follow f;
        draw_visual::Sample s{1000000000,1,2,3,4,5,{.35f,.5f,.1f},0};
        float time=0,previous=0,previousTarget=0,stuck=0,opposite=0;
        for(int i=0;time<5;++i){
            const float dt=interval(i);
            time+=dt;
            const float a=1.32f*std::sin(time*12.566371f);
            s.ns+=std::llround(dt*1e9);s.local.x=.4f*std::sin(a);
            atk::V3 target{std::cos(a),std::sin(a),0};
            const auto d=f.step(s,target,0,cfg);
            for(float reach:{34.f,108.f})gripFit(a,.45f*std::sin(time*18.f),reach);
            check(std::fabs(atk::len(d)-1)<1e-4f,"unit length");
            check(std::fabs(angle(d)-angle(target))<=28.1f,"bounded lag");
            if(i){
                float travel=angle(d)-previous,request=angle(target)-previousTarget;
                stuck=(std::fabs(request)>1 && std::fabs(travel)<.05f)?stuck+dt:0;
                opposite=(std::fabs(request)>1 && travel*request<=0)?opposite+dt:0;
                check(stuck<=dt+.0001f && opposite<=.090f,"sustained reversal stall");
            }
            for(int j=0;j<5;j++)check(atk::len(atk::sub(f.step(s,target,0,cfg),d))<1e-6f,"duplicate job");
            previous=angle(d);previousTarget=angle(target);++n;
        }
        // A locomotion/turn change moves a previously sampled grip into a new
        // world frame. Only its basis changes; a second eye must not add inertia.
        for(float support:{0.f,1.f}){
            draw_visual::Follow still,walking;
            draw_visual::Sample a{1000000000,1,2,3,4,5,{.3f,.25f,.2f},0},b=a;
            for(int i=0;i<240;++i){
                a.ns+=std::llround(interval(i)*1e9);
                a.local.x=.3f+.07f*std::cos(i*.31f);
                b=a;b.yaw=std::remainder(.13f*i+(i/19)*.65f,6.28318531f);
                const float theta=.86f*std::sin(i*.21f);
                atk::V3 dir{std::cos(theta),std::sin(theta),0};
                auto rotate=[](atk::V3 v,float yaw){
                    const float c=std::cos(yaw),s=std::sin(yaw);
                    return atk::V3{v.x*c-v.y*s,v.x*s+v.y*c,v.z};
                };
                const auto local=still.step(a,dir,support,cfg);
                auto world=walking.step(b,rotate(dir,b.yaw),support,cfg);
                check(atk::len(atk::sub(world,rotate(local,b.yaw)))<1e-4f,"moving turn changed lag");
                b.yaw+=.2f;
                world=walking.step(b,rotate(dir,b.yaw),support,cfg);
                check(atk::len(atk::sub(world,rotate(local,b.yaw)))<1e-4f,"same-sample turn changed lag");
                ++n;
            }
        }
    }
    std::printf("draw_visual_tracking PASS: %u updates, 20-165 Hz and mixed\n",n);
}
'''.replace("$two_steer",two_steer).replace("$solve",solve).replace("$fit",fit)
with tempfile.TemporaryDirectory(prefix="gotvr-visual-") as tmp:
    test = Path(tmp)/"visual.cpp"
    exe = Path(tmp)/"visual.exe"
    test.write_text(code,encoding="utf8")
    subprocess.run([args.compiler,"-std=c++17","-O2","-static","-I",root/"mod/src",test,"-o",exe],check=True)
    subprocess.run([exe],check=True)
