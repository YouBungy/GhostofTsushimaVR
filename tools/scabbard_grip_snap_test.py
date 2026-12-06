"""Run the real carried-grip publication and rail snap against a captured wrist."""
from pathlib import Path
import argparse
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument("compiler", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
source = (root / "mod/src/gotvr.cpp").read_text(encoding="utf-8")
publish = source.index("sp.carrySerial=sp.carrySheath")
start = source.index("if(sp.carrySheath)", publish)
publication = source[start:source.index("if(sp.looseBlade)", start)]
start = source.index("else if (sp.snapW[side] > 0.0f && !(side == 0")
snap = source[start:source.index("{ const float *Sh =", start)]
joint = source[source.index("static bool carriedJoint("):source.index("static bool moveAttachedSteel(")]
code = r'''
#include <cstdio>
#include "scabbard_mount.h"
#include "sword.h"
namespace carry {
static fing::Aff railTarget{{1,0,0,0,1,0,0,0,1},{0,0,0}};
static float socketMouth[3]{};
static bool bodyMount=false;
static bool placementReady(){return false;}
}
struct SwordPub {
 bool carrySheath=false,twoHand=false,katOk=false,looseBlade=false;
 int mouthLok=0,capNoSnap[2]{},state=sword::S_DRAWING,sheXok=0;
 float sheXR[9]{1,0,0,0,1,0,0,0,1},sheXT[3]{};
 float mouthL[3]{},axisW[3]{1,0,0},contactRailL[3]{1,0,0},mouthW[3]{},hiltAx=18,sheathG=0,dSnapW=0,holdW[2]{1,1},snapW[2]{1,1};
 fing::Aff carriedRail;
 scabbard_mount::WristMount carryMount,carryHilt;
} sp;
static fbik::Arm armsD[2];
struct Catch{bool on=false;fing::Aff W()const{return {};}};
@JOINT@
static float run(bool carryHeld,bool captured,bool inserting=false){
 sp={};sp.carrySheath=carryHeld;
 if(inserting){
  sp.state=sword::S_SHEATHING;sp.sheXok=1;
  sp.sheXR[0]=sp.sheXR[4]=std::sqrt(.75f);sp.sheXR[1]=-.5f;sp.sheXR[3]=.5f;
 }
 struct {bool onHilt=true;int state=0;}sys;sys.state=sp.state;
 bool capOk[2]{false,captured};
 struct {bool ok[2]{};float w[2]{},pos[2][3]{},fing[2][3]{},thumb[2][3]{};} ap;
 @PUBLICATION@
 const bool carriedRail=sp.carrySheath;const Catch cs{};
 float pose[16]{},N[16]{};fing::toPose(carry::railTarget,N);
 const int cnt=1;const bool armSolvedJob[2]{};
 const int side=1,spk=0;const float u=1;
 const auto jD=[](const float *a,float *b){memcpy(b,a,12);};
 const auto jP=jD;
 float Am[3]{},P0[3]{},ww=0,rotOnlyAx=0;
 bool fistLocOk[2]{true,true},drawnTgtOk=false;
 fbik::Arm A{};A.frame=true;A.fl[0]=A.tl[1]=1;
 fbik::Target T{};T.pos[0]=18;T.pos[1]=3;T.fing[0]=T.thumb[1]=1;
 if(inserting){T.pos[0]=std::sqrt(.75f)*18;T.pos[1]=9;}
 float fistGl[2][3]{},fistDl[2][3]{{},{1,0,0}},drawnTgtP[3]{},drawnTgtA[3]{};
 int nSnapped[2]{};
 if(spk>=0){if(false){}
 @SNAP@
 return T.pos[1];
}
int main(){
 const float captured=run(true,true),ordinary=run(true,false),belt=run(false,true);
 const float angled=run(true,false,true);
 std::printf("angled insertion: hilt 9.00 cm off straight rail, right wrist %.2f cm\n",angled);
 std::printf("captured right hand on detached rail %.2f cm, ordinary %.2f cm, hip %.2f cm (captured offset 3.00 cm)\n",captured,ordinary,belt);
 return std::fabs(captured-3)>.001f || std::fabs(ordinary)>.001f || std::fabs(belt)>.001f || std::fabs(angled-9)>.001f;
}
'''
code = code.replace("@PUBLICATION@", publication).replace("@JOINT@",joint).replace("@SNAP@", snap)
args.output.mkdir(parents=True, exist_ok=True)
cpp = args.output / "carry_grip.cpp"
exe = args.output / "carry_grip.exe"
cpp.write_text(code)
subprocess.run([str(args.compiler), "-std=c++17", "-O2", "-static", "-I",
                str(root / "mod/src"), str(cpp), "-o", str(exe)], check=True)
subprocess.run([str(exe)], check=True)
