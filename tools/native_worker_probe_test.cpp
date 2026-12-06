#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d12.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cassert>
#include "../mod/src/game_layout.h"
#include "../mod/src/game_layout.h"
#include "../deps/minhook/include/MinHook.h"
using u8=uint8_t;using u32=uint32_t;using u64=uint64_t;
static u8 *g_base=nullptr;
struct Sig{const char *name;u32 rva;const char *pattern;};
static bool checkSig(const Sig&){return false;}
static void logf(const char*,...){}
static bool gv_safe_copy(void *d,const void *s,size_t n){if(!s)return false;memcpy(d,s,n);return true;}
static bool readable(const void *p,size_t){return p!=nullptr;}
namespace afwt{static u64 now=1000;static u64 us(){return now;}}
static unsigned creates=0,queues=0,applies=0;static int failCreate=-1,failQueue=-1;
static void *created[3]{},*queued[3]{};
extern "C" MH_STATUS WINAPI MH_CreateHook(void *target,void*,void **original){
    const int i=int(creates++);assert(i<3);created[i]=target;
    if(i==failCreate)return MH_ERROR_MEMORY_ALLOC;
    *original=target;return MH_OK;
}
extern "C" MH_STATUS WINAPI MH_QueueEnableHook(void *target){
    const int i=int(queues++);assert(i<3);queued[i]=target;
    return i==failQueue?MH_ERROR_NOT_CREATED:MH_OK;
}
extern "C" MH_STATUS WINAPI MH_ApplyQueued(){++applies;return MH_OK;}
extern "C" MH_STATUS WINAPI MH_EnableHook(void*){assert(false&&"do not suspend threads for each queue method");return MH_ERROR_NOT_INITIALIZED;}
extern "C" const char *WINAPI MH_StatusToString(MH_STATUS){return "fixture";}
#include "../mod/src/native_worker_probe.inc"
static unsigned forwarded=0;
static auto *queue=reinterpret_cast<ID3D12CommandQueue*>(0x123000);
static auto *fence=reinterpret_cast<ID3D12Fence*>(0x456000);
static ID3D12CommandList *lists[2]={reinterpret_cast<ID3D12CommandList*>(0x111000),reinterpret_cast<ID3D12CommandList*>(0x222000)};
static void STDMETHODCALLTYPE originalSubmit(ID3D12CommandQueue*q,UINT n,ID3D12CommandList*const*p){assert(q==queue&&n==2&&p==lists);++forwarded;}
static HRESULT STDMETHODCALLTYPE originalFence(ID3D12CommandQueue*q,ID3D12Fence*f,UINT64 n){assert(q==queue&&f==fence&&n==0x123456789abcdefULL);++forwarded;return E_FAIL;}
static void originalMarker(void *p,unsigned k,unsigned f){assert(p==queue&&k==2&&f==11);++forwarded;}
static void originalPost(void *p){assert(p==queue);++forwarded;}
static unsigned char packet[80]{};static bool dispatchResult=false;
static bool originalDispatch(void *p,const void *data){assert(p==queue&&data==packet);++forwarded;afwt::now+=6000;return dispatchResult;}
int main(){
 namespace p=native_worker_probe;
 p::originalSubmit=originalSubmit;p::originalSignal=originalFence;p::originalWait=originalFence;
 p::originalMarker=originalMarker;p::originalPost=originalPost;
 p::submit(queue,2,lists);assert(p::signal(queue,fence,0x123456789abcdefULL)==E_FAIL);
 assert(p::wait(queue,fence,0x123456789abcdefULL)==E_FAIL);p::marker(queue,2,11);p::post(queue);
 assert(forwarded==5&&!p::active&&p::head==0); // unrelated callers never acquire a worker frame
 p::originalDispatch=originalDispatch;
 assert(!p::dispatchAt(GV_RVA(0x50a0dd),queue,packet)&&!p::active); // exact caller outside a worker frame is ignored
 p::current={};p::active=true;dispatchResult=true;
 assert(p::dispatchAt(GV_RVA(0x50a0dd)+1,queue,packet)&&p::current.calls[p::AppDispatch]==0);
 assert(p::dispatchAt(GV_RVA(0x50a0dd),queue,packet)&&p::current.calls[p::AppDispatch]==1&&p::current.time[p::AppDispatch]==6000);
 dispatchResult=false;
 assert(!p::dispatchAt(GV_RVA(0x50a0dd),queue,packet)&&p::current.calls[p::AppDispatch]==2&&p::current.time[p::AppDispatch]==12000);
 assert(forwarded==9);p::active=false;
 p::current={};p::current.start=1000;p::active=true;p::add(p::Execute,12000);p::finish(20000);
 assert(p::head==0&&!p::active&&p::frames==1); // ordinary frames never log
 p::current={};p::current.start=1000;p::current.frame=42;p::active=true;
 p::add(p::Execute,22000);p::add(p::Present,3000);p::finish(27000);
 assert(p::head==1&&p::rows[0].frame==42&&p::rows[0].time[p::Execute]==22000&&p::rows[0].calls[p::Present]==1);
 for(unsigned i=0;i<64;++i){p::current.start=1000;p::active=true;p::finish(30000);}
 assert(p::head==64&&p::dropped==1); // full buffer drops observation, never work
 AcquireSRWLockExclusive(&p::rowsLock);p::active=true;p::finish(30000);ReleaseSRWLockExclusive(&p::rowsLock);
 assert(p::dropped==2&&!p::active); // a busy reader cannot stall the worker
 // Application thread Present is observable WITHOUT worker TLS. Account for
 // mod-before/native separately; refuse invalid clock ordering and never block.
 p::PresentFrame present{1000,3000,20999,10,77,123};
 p::finishPresent(present);assert(p::presents==1&&p::presentHead==0&&!p::active);
 present.end=21000;p::finishPresent(present);
 assert(p::presents==2&&p::presentHead==1&&p::presentRows[0].frame==77&&p::presentRows[0].tid==123);
 assert(p::presentRows[0].nativeStart-p::presentRows[0].start==2000&&p::presentRows[0].end-p::presentRows[0].nativeStart==18000);
 present.nativeStart=999;p::finishPresent(present);assert(p::presents==2&&p::presentHead==1);
 present.nativeStart=22000;p::finishPresent(present);assert(p::presents==2&&p::presentHead==1);
 present.nativeStart=3000;
 for(unsigned i=0;i<64;++i)p::finishPresent(present);
 assert(p::presentHead==64&&p::presentDropped==1);
 AcquireSRWLockExclusive(&p::presentLock);p::finishPresent(present);ReleaseSRWLockExclusive(&p::presentLock);
 assert(p::presentDropped==2&&!p::active);
 p::install();assert(!p::installed); // unsupported binary does not install
 void *targets[3]={(void*)0x10,(void*)0x20,(void*)0x30},*hooks[3]{};
 void *originals[3]{};void **slots[3]={&originals[0],&originals[1],&originals[2]};
 for(int fail=-1;fail<3;++fail){
     creates=queues=applies=0;failCreate=fail;failQueue=-1;
     p::queueHooks(targets,hooks,slots);
     assert(creates==3&&queues==unsigned(fail<0?3:2)&&applies==1);
     unsigned at=0;for(int i=0;i<3;++i){assert(created[i]==targets[i]);if(i!=fail)assert(queued[at++]==targets[i]);}
 }
 creates=queues=applies=0;failCreate=-1;failQueue=1;p::queueHooks(targets,hooks,slots);
 assert(creates==3&&queues==3&&applies==1);
 puts("Worker timing probe: passthrough, app-dispatch and independent Present attribution, caller exclusion, bounded nonblocking output, signature refusal and batch activation PASS");
}
