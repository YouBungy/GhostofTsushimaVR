"""Actual native tutorial observation adapters: unchanged calls, lazy hooks, bounded queue/rates."""
from pathlib import Path
import argparse,subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--support-root',type=Path,default=root/'mod/src',help='Only for pre-integration support-copy checks')
a=p.parse_args();support=a.support_root.resolve()
cpp=r'''
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <thread>
#include <cstdarg>
using u8=unsigned char;using u32=uint32_t;using u64=uint64_t;
static u64 now=1000;static u64 mockNow(){return now;}
#define GetTickCount64 mockNow
#include "@SUPPORT@/tutorial_trace.h"
static u8 *g_base=(u8*)0x140000000ull;static constexpr u32 RVA_CLOCK=0x1489df0;
static bool g_playFlat=false;static std::atomic<u32>g_renderEpoch{7};static std::atomic<int>g_jinMode{1},g_flatRender{0},g_cineCur{0};static std::atomic<float>g_flatParkCm{99};
namespace fp{static u8 heroBytes[0x700]{};static u8*hero=heroBytes;static u8*heroPtr(){return hero;}static std::atomic<u64>rigEpoch{8};static std::atomic<float>speedMs{0};}
namespace ui{static std::atomic<int>worldMode{2},pausedTick{0},loadingTick{0};}
static u32 frameCtr(){return 22;}
static float clockData[0xf4/4]{};static u8 nativeNode[32]{};static u8*head=nullptr;static int copies=0,stacks=0;
static bool failCopies=false,failClock=false,failGate=false,changeActor=false,rearm=false;
static bool gv_safe_copy(void*d,const void*s,size_t n){++copies;if(failCopies||!s)return false;
 if(s==g_base+0x34d8c58 && n==8){memcpy(d,&head,n);return true;}
 for(unsigned offset:{8u,0x18u,0x28u})if(s==g_base+RVA_CLOCK+offset&&n==4){if(failClock)return false;memcpy(d,(u8*)clockData+offset,4);return true;}
 if(s==fp::heroBytes+0x6b2&&failGate)return false;
 if(s==g_base+RVA_CLOCK && n==sizeof clockData){memcpy(d,clockData,n);return true;}
 memcpy(d,s,n);return true;}
static USHORT fakeStack(ULONG,ULONG cap,PVOID*out,PULONG){++stacks;for(ULONG i=0;i<cap;++i)out[i]=g_base+0x100+i;return (USHORT)cap;}
#define RtlCaptureStackBackTrace fakeStack
struct Sig{const char*name;u32 rva;const char*bytes;};static int failSig=-1,sigCalls=0,mhCreates=0,mhEnables=0,mhRemoves=0,failCreate=-1,failEnable=-1;
static bool checkSig(const Sig&){return sigCalls++!=failSig;}
enum{MH_OK=0,MH_FAIL=1};
static int created=0,unlinked=0,resetCount=0,scriptedCount=0,moves=0,walks=0,dispatches=0;
static u8*expectedInterface=nullptr;static void nativeDispatch(u8*);
static void unlocked(){assert(TryAcquireSRWLockExclusive(&tutorial_trace::lock));ReleaseSRWLockExclusive(&tutorial_trace::lock);}
static void clear(){tutorial_trace::arm(now,0);tutorial_trace::Record r[64];while(tutorial_trace::pending)tutorial_trace::take(now,r,64);}
static int nativeCreate(u8*manager,const float*v){unlocked();assert(manager==g_base+0x34d8c58);++created;memset(nativeNode,0,sizeof nativeNode);u32 birth=123,token=37;memcpy(nativeNode+8,&birth,4);memcpy(nativeNode+12,&token,4);memcpy(nativeNode+16,v,16);head=nativeNode;
 if(rearm){clear();tutorial_trace::arm(now,30000);}return 37;}
static void nativeUnlink(u8*manager,u8*n){unlocked();assert(manager==g_base+0x34d8c58);++unlinked;memset(n,0,32);head=nullptr;}
static void nativeReset(u8*manager){unlocked();assert(manager==g_base+0x34d8c58);++resetCount;head=nullptr;}
static void nativeScript(u8*,u8*);
static u64 nativeMove(u8*r,u32 f){unlocked();assert(f==0x3b);++moves;auto*h=*(u8**)r;((float*)(h+0x200))[0]+=2;((float*)(h+0x220))[0]+=3;if(changeActor)++fp::rigEpoch;return 0x123456789abcdef0ull;}
static u64 nativeWalk(u8*m){unlocked();++walks;*(float*)(m+0x11c)+=.1f;return 0x1122334455667788ull;}
static int MH_CreateHook(void*at,void*,void**original){const int call=mhCreates++;if(call==failCreate)return MH_FAIL;
 switch((u32)((u8*)at-g_base)){case0x9a8ad0:*original=(void*)nativeCreate;break;case0x9a8f70:*original=(void*)nativeUnlink;break;case0x9a8e30:*original=(void*)nativeReset;break;case0xd11aa0:*original=(void*)nativeScript;break;case0x6a1620:*original=(void*)nativeMove;break;case0xc17050:*original=(void*)nativeWalk;break;case0x88b720:*original=(void*)nativeDispatch;break;default:assert(false);}return MH_OK;}
static int MH_EnableHook(void*){return mhEnables++==failEnable?MH_FAIL:MH_OK;}
static int MH_RemoveHook(void*){++mhRemoves;return MH_OK;}
#include "prologue_targeting.h"
namespace prologue_targeting_game {
static uintptr_t enterScript(uintptr_t,uint32_t){return 0;}static void leaveScript(uintptr_t){}
static prologue_targeting::Creation beforeCreate(uintptr_t,const float*){return {};}
static void created(uintptr_t,const prologue_targeting::Creation&,int){}
static void unlink(uintptr_t,uintptr_t){}static void reset(uintptr_t){}
}
#include "tutorial_time_trace_game.inc"
static void nativeDispatch(u8*iface){unlocked();assert(TryAcquireSRWLockExclusive(&tutorial_time_trace::rateLock));ReleaseSRWLockExclusive(&tutorial_time_trace::rateLock);
 assert(iface==expectedInterface);++dispatches;clockData[2]+=1;clockData[6]+=2;clockData[10]+=3;
 if(changeActor)++fp::rigEpoch;if(rearm){clear();tutorial_trace::arm(now,30000);}}
static void nativeScript(u8*c,u8*a){unlocked();++scriptedCount;const int token=tutorial_time_trace::create(g_base+0x34d8c58,(const float*)(a+4));memcpy(a,&token,4);assert(c==(u8*)0x987654321ull);}
static std::vector<std::string>logs;static void logf(const char*f,...){char b[2048];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);logs.emplace_back(b);}
#include "@SUPPORT@/tutorial_trace_worker.inc"
static tutorial_trace::Record one(){tutorial_trace::Record r{};auto b=tutorial_trace::take(now,&r,1);assert(b.count==1);return r;}
int main(){using namespace tutorial_time_trace;
 originalCreate=nativeCreate;originalUnlink=nativeUnlink;originalReset=nativeReset;originalScript=nativeScript;originalMove=nativeMove;originalWalk=nativeWalk;originalDispatch=nativeDispatch;
 u8 manager[0x80]{};expectedInterface=manager+0x28;memcpy(expectedInterface+0x20,&fp::hero,8);const auto savedManager=std::vector<u8>(manager,manager+sizeof manager);
 float v[4]={0,.25f,1000,.5f};u8 args[24]{};memcpy(args+4,v,16);u8 request[0xd0]{},motion[0x180]{};memcpy(request,&fp::hero,8);memcpy(motion+0x38,&fp::hero,8);
 *(int*)(motion+0x60)=6;*(int*)(motion+0x168)=1;*(float*)(motion+0x11c)=.5f;*(float*)(motion+0x110)=.7f;*(float*)(motion+0x118)=.8f;*(float*)(motion+0x178)=180;
 assert(!hooks&&!moveHooks&&!mhCreates);assert(create(g_base+0x34d8c58,v)==37);scripted((u8*)0x987654321ull,args);unlink(g_base+0x34d8c58,nativeNode);reset(g_base+0x34d8c58);
 move(request,0x3b);walk(motion);dispatch(expectedInterface);assert(!copies&&!stacks&&!tutorial_trace::pending&&!mhCreates); // no automatic hooks or observation
 assert(install()==15&&mhCreates==4&&mhEnables==4);assert(install()==15&&mhCreates==4);assert(installMovement()==0&&mhCreates==4);
 g_playFlat=true;assert(installMovement()==7&&mhCreates==7);assert(tutorial_trace::arm(now,30000));
 assert(create(g_base+0x34d8c58,v)==37);auto r=one();assert(r.kind==Create&&r.id==37&&r.flags==5&&r.object==(u64)nativeNode&&r.words[2]==123&&r.data[1]==.25f&&r.words[3]==4);
 const auto saveArgs=std::vector<u8>(args,args+24);scripted((u8*)0x987654321ull,args);r=one();assert(r.kind==Create&&r.flags==7&&r.sampleAt==0x987654321ull&&r.words[8]==(u32)(u64)args&&r.words[9]==(u32)((u64)args>>32));assert(!script.session);assert(!memcmp(args+4,saveArgs.data()+4,20));
 unlink(g_base+0x34d8c58,nativeNode);r=one();assert(r.kind==Unlink&&r.id==37&&r.data[2]==1000&&!head); // pre-unlink data survives actual native destruction
 reset(g_base+0x34d8c58);assert(one().kind==Reset);
 create(g_base+0x34d8c58,v);one();*(u64*)nativeNode=1;unlink(g_base+0x34d8c58,nativeNode);assert(tutorial_trace::read==tutorial_trace::write); // actor-local scale excluded
 failCopies=true;create(g_base+0x34d8c58,v);r=one();assert(r.kind==Create&&!(r.flags&(ArgsValid|NodeValid))&&r.id==37);failCopies=false;
 rearm=true;create(g_base+0x34d8c58,v);rearm=false;assert(tutorial_trace::read==tutorial_trace::write); // old call cannot enter new session
 {const u32 old=tutorial_trace::serial;clear();assert(tutorial_trace::arm(now,30000));tutorial_trace::Record oldRow{};oldRow.ms=now;oldRow.kind=Create;
  assert(!tutorial_trace::push(oldRow,old)&&tutorial_trace::read==tutorial_trace::write);} // actual locked queue session gate, same millisecond
 clockData[2]=0;const int beforeMoves=moves,beforeWalks=walks;
 auto ret=move(request,0x3b);assert(ret==0x123456789abcdef0ull);r=one();assert(r.kind==Move&&r.flags==127&&r.words[1]==0x3b&&r.data[8]==r.data[5]+2&&r.data[14]==r.data[11]+3&&r.id==ret);
 ret=walk(motion);r=one();assert(ret==0x1122334455667788ull&&r.kind==Walk&&r.flags==119&&r.words[1]==6&&r.words[3]==1&&r.data[3]>r.data[2]);
 for(int i=0;i<99;++i){++now;move(request,0x3b);walk(motion);}assert(tutorial_trace::read==tutorial_trace::write&&moves==beforeMoves+100&&walks==beforeWalks+100);
 ++now;changeActor=true;move(request,0x3b);changeActor=false;r=one();assert((r.flags&256)&&!(r.flags&8));
 now+=100;clockData[2]=NAN;*(float*)(request+0x20)=NAN;g_flatParkCm=NAN;move(request,0x3b);r=one();assert(!(r.flags&(2|16|32|64))&&r.data[0]==0&&r.data[2]==0&&r.data[17]==0);
 *(float*)(motion+0x110)=NAN;walk(motion);r=one();assert(!(r.flags&(2|4|16|32|64))&&r.data[4]==0&&r.data[5]==0);
 v[0]=NAN;create(g_base+0x34d8c58,v);r=one();assert(!(r.flags&ArgsValid)&&(r.flags&NodeValid)&&r.data[0]==0&&r.data[1]==0&&std::isnan(v[0]));v[0]=0;
 clockData[2]=.016f;*(float*)(request+0x20)=0;*(float*)(motion+0x110)=.7f;g_flatParkCm=99;
 now+=100;const int oldStacks=stacks,oldDispatches=dispatches;dispatch(expectedInterface);r=one();
 assert(r.kind==Dispatch&&r.flags==767&&r.id==(u64)expectedInterface&&r.object==(u64)manager&&r.words[3]==4);
 assert(r.data[3]==r.data[0]+1&&r.data[4]==r.data[1]+2&&r.data[5]==r.data[2]+3&&stacks==oldStacks+1);
 for(int i=0;i<99;++i){++now;dispatch(expectedInterface);}assert(dispatches==oldDispatches+100&&tutorial_trace::read==tutorial_trace::write&&stacks==oldStacks+1);
 ++now;dispatch(expectedInterface);r=one();assert(r.words[3]==0&&stacks==oldStacks+1&&!memcmp(manager,savedManager.data(),sizeof manager));
 now+=100;failClock=failGate=true;dispatch(expectedInterface);r=one();assert(r.flags==1);for(int i=0;i<6;++i)assert(r.data[i]==0);failClock=failGate=false;
 now+=100;changeActor=true;dispatch(expectedInterface);changeActor=false;r=one();assert((r.flags&256)&&!(r.flags&(16|32|64|512)));
 now+=100;fp::hero=nullptr;dispatch(expectedInterface);assert(tutorial_trace::read==tutorial_trace::write);fp::hero=fp::heroBytes;
 memset(expectedInterface+0x20,0,8);dispatch(expectedInterface);assert(tutorial_trace::read==tutorial_trace::write);memcpy(expectedInterface+0x20,&fp::hero,8);
 now+=100;rearm=true;dispatch(expectedInterface);rearm=false;assert(tutorial_trace::read==tutorial_trace::write); // old dispatch cannot publish into replacement session
 ++now;clear();assert(tutorial_trace::arm(now,30000));const u64 start=now;
 const int stackStart=stacks;for(int i=0;i<30000;++i){now=start+i;move(request,0x3b);walk(motion);dispatch(expectedInterface);}assert(tutorial_trace::total==900&&stacks==stackStart+1);clear(); // all paths hard bounded by native event sampling
 ++now;assert(tutorial_trace::arm(now,30000));tutorial_trace::Record e{};e.ms=now;e.kind=tutorial_trace::Launch;
 for(u32 i=0;i<tutorial_trace::capacity;++i)assert(tutorial_trace::push(e));const int n=created;create(g_base+0x34d8c58,v);assert(created==n+1&&tutorial_trace::dropped==1);clear();
 ++now;assert(tutorial_trace::arm(now,30000));AcquireSRWLockExclusive(&tutorial_trace::lock);const int prior=created;
 // native callback must run even if the shared evidence queue is busy; native fake uses no blocking assertion for this case.
 originalCreate=[](u8*,const float*)->int{++created;return 37;};std::thread busy([&]{assert(create(g_base+0x34d8c58,v)==37);});busy.join();ReleaseSRWLockExclusive(&tutorial_trace::lock);originalCreate=nativeCreate;assert(created==prior+1&&tutorial_trace::dropped==1);clear();
 ++now;assert(tutorial_trace::arm(now,1));++now;const int reads=copies;create(g_base+0x34d8c58,v);assert(copies==reads);clear(); // expired has no diagnostics
 ++now;assert(tutorial_trace::arm(now,30000));logs.clear();create(g_base+0x34d8c58,v);move(request,0x3b);walk(motion);dispatch(expectedInterface);tutorialTraceTick(now);
 bool a8=false,a11=false,a12=false,a13=false;for(const auto&s:logs){a8|=s.find("kind=8 ")!=std::string::npos;a11|=s.find("kind=11 ")!=std::string::npos;a12|=s.find("kind=12 ")!=std::string::npos;a13|=s.find("kind=13 ")!=std::string::npos;}assert(a8&&a11&&a12&&a13);clear();
 // Lazy installation failures never publish false coverage and never enable partially-created groups.
 attempted=false;hooks=0;sigCalls=0;failSig=0;const int oldCreates=mhCreates;assert(install()==0&&mhCreates==oldCreates);
 attempted=false;failSig=-1;failCreate=mhCreates+1;const int enabled=mhEnables;assert(install()==0&&mhEnables==enabled&&mhRemoves==1);
 attempted=false;failCreate=-1;failEnable=mhEnables+1;assert(install()!=15);const int cp=copies;create(g_base+0x34d8c58,v);assert(copies==cp);
 moveAttempted=false;moveHooks=0;failEnable=-1;failSig=sigCalls+2;const int priorMoveHooks=mhCreates;
 assert(installMovement()==0&&mhCreates==priorMoveHooks); // unknown third signature enables none
 puts("PASS actual tutorial native lifecycle/movement: lazy signatures, unchanged args/results, dormant/deadline, busy/full/session, exact node lifetime, opaque context, per-path100ms, actor change, worker output");
}
'''.replace('case0x','case 0x').replace('@SUPPORT@',support.as_posix())
out=root/'build/tutorial-time-trace-check';out.mkdir(parents=True,exist_ok=True)
src=out/'actual.cpp';exe=out/'actual.exe';src.write_text(cpp)
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I',str(root/'mod/src'),str(src),'-o',str(exe)],check=True)
r=subprocess.run([str(exe)],capture_output=True,text=True,cwd=out);(out/'result.txt').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr,end='');raise SystemExit(r.returncode)
