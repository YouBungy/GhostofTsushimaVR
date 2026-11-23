"""Compile actual gameplay hook gates with diagnostic masters both off and on.

Windows hook installation is replaced by counters; source conditions, signature
refusal, helper initialization and the production flat/VR boundaries are kept.
No game, runtime, settings or desktop access.
"""
import argparse,re,subprocess
from pathlib import Path

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
a=p.parse_args();s=(root/'mod/src/gotvr.cpp').read_text()

def block_after(marker):
    start=s.index('if (',s.index(marker));opening=s.index('{',start)
    depth=1;end=opening+1
    while depth:
        depth+=(s[end]=='{')-(s[end]=='}');end+=1
    return s[start:end]

reaction=block_after('// 0.22.28 VR: the enemy')
evade=re.search(r'if \(!g_playFlat[^\n]*installDodge\(\)[^\n]*',s).group()
start=s.index('const bool wantOut =');end=s.index('if (fns && wantOut',start)
outcome=s[start:end]
assert 'if (checkSig(s14))' in s # native attack phase observer is unconditional
cpp=r'''
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>
using u8=unsigned char;
static bool g_playFlat=false,signatures=true;static int parryEngine=5;
static u8 memory[4096]{};static u8*g_base=memory;
struct Sig{const char*name;int rva;const char*bytes;};
static Sig s28{},s29{},s30{},s31{},s32{},s33{};
static bool checkSig(const Sig&){return signatures;}
static void logf(const char*,...){}
namespace eg{static int gameGuard=1,gameAnim=1,evade=1;}
namespace scripted_observer{static std::atomic<bool>enabled{false};}
namespace gtr{static int on=0,drOn=0;namespace r6{
enum{RVA_SEQ=16,RVA_OWNREACT=20,RVA_SEQFIN=24,RVA_SYNCTAG=28,RVA_SEQINIT=32,
     RVA_BYHASH=36,RVA_LAUNCH=40,RVA_STOP=44,RVA_LOOK=48,RVA_HREG=52,RVA_HUNREG=56};
using FnByHash=void*;using FnAct=void*;using FnLook=void*;using FnH=void*;
using FnSeq=void*;using FnOwnReact=void*;using FnSeqFin=void*;using FnSyncTag=void*;using FnSeqInit=void*;
static void*pByHash=nullptr,*pLaunch=nullptr,*pStop=nullptr,*pLook=nullptr,*pHReg=nullptr,*pHUnreg=nullptr;
static void*pSeq=nullptr,*pOwnReact=nullptr,*pSeqFin=nullptr,*pSyncTag=nullptr,*pSeqInit=nullptr;
static bool fnOk=false;static unsigned libraries=0,dodges=0;
static void libLoad(){++libraries;}
static bool installDodge(){++dodges;return signatures;}
}}
static bool install(){
@REACTION@
@EVADE@
@OUTCOME@
return wantOut;
}
static void check(bool ok,const char*m){if(!ok){fprintf(stderr,"FAIL: %s\n",m);exit(1);}}
int main(){using namespace gtr::r6;memory[RVA_BYHASH+0x51]=0xe9;
 for(int trace=0;trace<2;trace++){
  gtr::on=trace;gtr::drOn=trace;g_playFlat=false;signatures=true;fnOk=false;libraries=dodges=0;
  check(install(),"native parry outcomes active independent of research");
  check(fnOk&&libraries==1&&dodges==1&&pByHash&&pLaunch&&pStop&&pSeq&&pOwnReact&&pSeqFin&&pSyncTag&&pSeqInit,
        "guard reaction helpers, timing library and anti-stunlock sidestep initialized without research");
  eg::gameGuard=0;libraries=dodges=0;fnOk=false;install();
  check(!fnOk&&!libraries&&dodges==1,"explicit gameplay guard toggle respected");eg::gameGuard=1;
  eg::evade=0;libraries=dodges=0;install();check(libraries==1&&!dodges,"explicit evade toggle respected");eg::evade=1;
  signatures=false;fnOk=false;libraries=0;install();check(!fnOk&&!libraries,"failed native signature never enables reaction");signatures=true;
  g_playFlat=true;libraries=dodges=0;install();check(!libraries&&!dodges,"VR reaction installer stays out of flat mode");
 }
 gtr::on=0;g_playFlat=false;parryEngine=0;
 check(!install(),"unused outcome hook not forced by disabled research");
#ifdef GOTVR_SCRIPTED_OBSERVER
 scripted_observer::enabled=true;check(install(),"explicit scripted observer still records outcomes");
#endif
 puts("PASS production gameplay hook gates: diagnostic OFF/ON equivalence, native outcomes, reaction helpers, sidestep, signature refusal and gameplay toggles");
}
'''.replace('@REACTION@',reaction).replace('@EVADE@',evade).replace('@OUTCOME@',outcome)
out=root/'build/diagnostic-gameplay-hooks';out.mkdir(exist_ok=True)
src=out/'actual.cpp';src.write_text(cpp)
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
for profile,defs in [('normal',[]),('observer',['-DGOTVR_SCRIPTED_OBSERVER'])]:
    exe=out/(profile+'.exe')
    subprocess.run([str(compiler),'-std=c++17','-O2','-static',*defs,str(src),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
