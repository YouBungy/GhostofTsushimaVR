#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cassert>
#include "../deps/minhook/include/MinHook.h"
#include "../mod/src/training_thrust.h"
using u8=uint8_t;using u32=uint32_t;using u64=uint64_t;
static u64 clockMs=1000;
static u64 testNow(){return clockMs;}
#define GetTickCount64 testNow
static void logf(const char*,...){}
static bool g_playFlat=true;static struct{int xr=0;}g_cfg;static u8 *g_base=nullptr;
static wchar_t g_dir[MAX_PATH]{};
static u8 heroObject[64]{},modelObject[64]{};
namespace fp{
 static u8* actor=heroObject;static int joints=634;
 static u8* heroPtr(){return actor;}
 static u8* findModel(u8*,int&,int&,int&count){count=joints;return modelObject;}
}
namespace avatar_rig{template<class R>static int knownHead(uintptr_t,int n,R){return n==634?78:0;}}
namespace vrin{constexpr u32 XB_Y=0x8000;}
static bool gv_safe_copy(void*d,const void*s,size_t n){memcpy(d,s,n);return true;}
static bool readable(const void*p,size_t){return p!=nullptr;}
static float rdF(const u8*p){float f;memcpy(&f,p,4);return f;}
struct Sig{const char *name;u32 rva;const char *pattern;};
static bool checkSig(const Sig&){return false;}
extern "C" MH_STATUS WINAPI MH_CreateHook(void*,void*,void**){assert(false);return MH_ERROR_MEMORY_ALLOC;}
extern "C" const char *WINAPI MH_StatusToString(MH_STATUS){return "fixture";}
#include "../mod/src/native_charge_probe.inc"
static bool passthroughPressed(void *c,int key,float window){assert(c==heroObject&&key==7&&window==.25f);return true;}
static bool passthroughHeld(void *c,int key){assert(c==heroObject&&key==7);return false;}
static u64 passthroughInfo(void *c,int key){assert(c==heroObject&&key==7);return 0x123456789abcdefULL;}
int main(){
 using namespace native_charge_probe;u8 state[16]{};
 command("100,6");assert(pending);assert(input(state));assert(*(uint16_t*)(state+4)==0x8000);
 clockMs=1099;assert(input(state));assert(*(uint16_t*)(state+4)==0x8000);
 clockMs=1100;assert(input(state));assert(*(uint16_t*)(state+4)==0);
 originalPressed=passthroughPressed;originalHeld=passthroughHeld;originalInfo=originalPeek=passthroughInfo;
 assert(pressed(heroObject,7,.25f));assert(!held(heroObject,7));
 assert(info(heroObject,7)==0x123456789abcdefULL&&peek(heroObject,7)==0x123456789abcdefULL);
 assert(inputReadCount==4);readAt(0x11,0,7,.25f,true);readAt(0x11,0,7,.25f,true);
 assert(inputReadCount==5&&inputReads[4].count==2&&inputReads[4].first==100&&inputReads[4].last==100);
 AcquireSRWLockExclusive(&lock);readAt(0x22,0,7,.25f,true);ReleaseSRWLockExclusive(&lock);
 assert(inputReadCount==5);install(); // unsupported signature is refused
 assert(!input(state));command("100,1");assert(!pending);
 clockMs=3100;assert(!input(state));command("100,1");assert(input(state));
 clockMs=5200;assert(input(state));assert(*(uint16_t*)(state+4)==0);
 assert(!input(state));command("100,1");assert(input(state));
 fp::actor=nullptr;assert(input(state));assert(*(uint16_t*)(state+4)==0);assert(!input(state));
 fp::actor=heroObject;fp::joints=655;command("100,1");assert(!pending);
 fp::joints=634;command("100,1");clockMs+=2001;assert(!input(state));assert(!pending);
 command("1,1");assert(!pending);command("100,99");assert(!pending);
 g_playFlat=false;command("100,1");assert(!pending);
 g_playFlat=true;
 // Fresh, private fixture directory. No game folder, settings or captures used.
 wchar_t temp[MAX_PATH]{};assert(GetTempPathW(MAX_PATH,temp));
 assert(GetTempFileNameW(temp,L"gcp",0,g_dir));
 assert(DeleteFileW(g_dir));assert(CreateDirectoryW(g_dir,nullptr));
 wchar_t path[MAX_PATH];swprintf(path,MAX_PATH,L"%ls\\training_charge_probe.txt",g_dir);
 FILE *f=_wfopen(path,L"w");assert(f);fputs("100,1",f);fclose(f);
 poll();assert(pending);assert(input(state));
 assert(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES);
 assert(RemoveDirectoryW(g_dir));
 puts("Flat charge probe: command consumption, finite press/release, stalled poll, actor/rig loss, stale command, bounds PASS");
}
