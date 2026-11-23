"""Exercise actual audio callback/diagnostic queue source with isolated native calls."""
import argparse
from pathlib import Path
import subprocess

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
a=p.parse_args()
source=(root/'mod/src/gotvr.cpp').read_text()
start=source.index('static void ctAudioValue(u32 id, float v);')
end=source.index('static void init(const wchar_t *ini)',start)
actual=source[start:end]
assert 'ksnd::ctAudioDrain(now);' in source[source.index('static DWORD WINAPI worker(void *)'):]
pre=r'''
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <string>
#include <vector>
using u32=uint32_t;using u64=uint64_t;
struct SRWLOCK{bool held=false;};
#define SRWLOCK_INIT {}
static bool forceBusy=false;static unsigned held=0,tries=0;
static bool TryAcquireSRWLockExclusive(SRWLOCK*p){++tries;if(forceBusy||p->held)return false;p->held=true;++held;return true;}
static void ReleaseSRWLockExclusive(SRWLOCK*p){assert(p->held&&held);p->held=false;--held;}
static u64 clockNow=1000;static u64 GetTickCount64(){return clockNow;}
static std::vector<std::string> logs;
static void logf(const char*fmt,...){assert(!held);char b[512];va_list ap;va_start(ap,fmt);vsnprintf(b,sizeof b,fmt,ap);va_end(ap);logs.emplace_back(b);}
static bool g_ctOn=true;static std::atomic<u64> nCxRt{0};
static void cxNote(u32,u32,u32,u64){}static void cvNote(u32,u32,u32,u64){}
struct RtArgs{u32 id;float v;u64 obj;int ms,cv;bool by;} lastRt{};
static unsigned rtCalls=0,stCalls=0;static u32 stGroup=0,stValue=0;
static int nativeRt(u32 id,float v,u64 obj,int ms,int cv,bool by){lastRt={id,v,obj,ms,cv,by};++rtCalls;return -17;}
static int nativeSt(u32 g,u32 v){stGroup=g;stValue=v;++stCalls;return 42;}
static auto oRt=nativeRt;static auto oSt=nativeSt;
'''
tests=r'''
int main(){
 assert(hRt(7,1.f,~0ull,55,6,true)==-17);
 clockNow=2101;assert(hRt(7,2.f,~0ull,56,8,false)==-17);
 assert(rtCalls==2&&lastRt.id==7&&lastRt.v==2.f&&lastRt.obj==~0ull&&lastRt.ms==56&&lastRt.cv==8&&!lastRt.by);
 assert(logs.empty()&&ctAudioCount==1);
 clockNow=3200;assert(hSt(3,9)==42&&stGroup==3&&stValue==9&&stCalls==1);
 assert(logs.empty()&&ctAudioCount==2);
 ctAudioDrain(4000);assert(logs.size()==2&&ctAudioCount==0);
 assert(logs[0].find("observed 2101 ms")!=std::string::npos&&logs[1].find("observed 3200 ms")!=std::string::npos);
 // Every native callback survives saturated diagnostics; no log on producers.
 logs.clear();for(unsigned i=0;i<160;++i)assert(hSt(3,100+i)==42);
 assert(ctAudioCount==128&&ctAudioDropped==32&&logs.empty()&&stCalls==161);
 ctAudioDrain(4500);assert(ctAudioCount==112&&logs.size()==16);
 while(ctAudioCount)ctAudioDrain(4500);assert(logs.size()==128);
 // Busy queue drops observation without blocking or suppressing the native call.
 ctAudioQueueLock.held=true;auto before=stCalls;
 assert(hSt(3,888)==42&&stCalls==before+1&&ctAudioCount==0&&ctAudioDropped==33);
 clockNow=4300;before=rtCalls;assert(hRt(7,4.f,~0ull,80,2,true)==-17&&rtCalls==before+1&&ctAudioDropped==34);
 ctAudioQueueLock.held=false;
 // Busy observation tables likewise do not wait; native args/return unchanged.
 forceBusy=true;before=stCalls;assert(hSt(3,999)==42&&stCalls==before+1);
 before=rtCalls;assert(hRt(7,8.f,~0ull,90,3,false)==-17&&rtCalls==before+1);forceBusy=false;
 assert(lastRt.v==8.f&&lastRt.ms==90&&lastRt.cv==3&&!lastRt.by);
 unsigned n=logs.size();ctAudioDrain(5000);assert(logs.size()==n+1&&ctAudioDropped==0);
 ctAudioDrain(5001);assert(logs.size()==n+1);
 // Disabled diagnostics and object-local RTPC calls remain untouched.
 g_ctOn=false;before=stCalls;assert(hSt(3,1000)==42&&stCalls==before+1&&ctAudioCount==0);
 g_ctOn=true;before=rtCalls;assert(hRt(7,16.f,1234,33,4,true)==-17&&rtCalls==before+1&&ctAudioCount==0);
 assert(lastRt.obj==1234&&lastRt.ms==33&&lastRt.cv==4&&lastRt.by);
 assert(!held);
 std::puts("PASS actual audio callbacks: native args/returns, no producer logging/waits, busy/full/disabled, capacity128/drain16, original time, logs outside lock");
}
'''
out=root/'build/tests/ct-audio-callback';out.mkdir(parents=True,exist_ok=True)
cpp=out/'test.cpp';exe=out/'test.exe';cpp.write_text(pre+actual+tests)
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static',str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
