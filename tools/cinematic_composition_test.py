"""Exercise the production camera composition without starting the game."""
import argparse
from pathlib import Path
import subprocess

p = argparse.ArgumentParser()
p.add_argument('--compiler', required=True)
p.add_argument('--legacy', action='store_true', help='reproduce pre-cinematic-heading composition')
a = p.parse_args()
root = Path(__file__).resolve().parents[1]
source = (root/'mod/src/gotvr.cpp').read_text(encoding='utf-8')
out = root/'build/cinematic-composition-check'
out.mkdir(parents=True, exist_ok=True)

def function(signature):
    start = source.index(signature)
    opening = source.index('{', start)
    depth = 1
    end = opening + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]

start = source.index('auto compose =', source.index('static scene_transition::CinematicYaw cinematicYaw;'))
end = source.index('float o[16]; compose', start)
compose = source[start:end]
code = r'''
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "gotvr_shared.h"
#include "scene_transition.h"
struct Config { bool level=true,headPos=true; float unitsPerM=100; } g_cfg;
static std::atomic<int> m_yaw{0};
static GvPose g_ref{};
static const float kC[3][3]={{0,-1,0},{0,0,1},{-1,0,0}};
'''
code += '\n'.join(function(s) for s in ['static void rotateZ(', 'static void quatMat(', 'static void poseLocal('])
code += r'''
static GvPose yawPose(float degrees) {
 GvPose p{};p.q[1]=sinf(degrees*.01745329252f*.5f);p.q[3]=cosf(degrees*.01745329252f*.5f);return p;
}
static float wrap(float a){return std::remainder(a,360.f);}
int main(){
 unsigned cases=0;float worst=0;
 for(float native : {-170.f,-45.f,0.f,80.f,175.f})
 for(float reference : {-120.f,0.f,95.f})
 for(float head : {-160.f,-20.f,0.f,65.f,179.f})
 for(float hold : {-150.f,0.f,90.f}) {
  g_ref=yawPose(reference);scene_transition::CinematicYaw cinematic;
  float gm[16]={},hdSnap=hold;
  const float angle=native*.01745329252f;
  gm[0]=cosf(angle);gm[1]=sinf(angle);gm[4]=-gm[1];gm[5]=gm[0];gm[10]=gm[15]=1;
'''
code += compose
code += r'''
  for(int phase=0;phase<3;phase++) {
   // Entry, head movement within the shot, then F11 at that same head pose.
   auto h=yawPose(head+(phase?20.f:0.f));
   if(phase==2)g_ref=h;
   float local[3][3],d[3];poseLocal(h,local,d);
   float relative=atan2f(local[1][0],local[0][0])*57.2957795f;
   hdSnap=hold;
'''
if not a.legacy:
    code += 'hdSnap=cinematic.step(true,true,relative,hold,phase==2?2:1);\n'
code += r'''
   float result[16];compose(&h,result);
   // OpenXR positive yaw maps to positive game yaw through the real kC basis.
   const float expected=native+(phase==1?20.f:0.f);
   float error=fabsf(wrap(atan2f(result[1],result[0])*57.2957795f-expected));
   if(error>worst)worst=error;cases++;
  }
 }
 printf("%s actual camera composition: %u entry/head-turn/recenter cases, max heading error %.6f degrees\n",worst<.001f?"PASS":"FAIL",cases,worst);
 return worst<.001f?0:1;
}
'''
cpp = out/('legacy.cpp' if a.legacy else 'current.cpp')
cpp.write_text(code, encoding='utf-8')
exe = cpp.with_suffix('.exe')
subprocess.run([str(Path(a.compiler).resolve()/'clang++.exe'), '-std=c++17', '-static', '-I'+str(root/'mod/src'), str(cpp), '-o', str(exe)], check=True)
raise SystemExit(subprocess.run([str(exe)]).returncode)
