// Actual adapter lifecycle against a versioned C export boundary; no GPU/game.
#include "../mod/src/cheeky_runtime_adapter.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <cmath>

// Drive the real startup path with an installed but optional companion.
// Count attempted loads before a first rendered frame can send commands.
static struct {int xr=4;} g_cfg;
static bool g_playFlat=false;
static const wchar_t *g_dir=L"fixture";
static int foveated=0, requestedFg=0, loads=0;
static void fixtureLog(const char*,...) {}
static UINT setting(const wchar_t*,const wchar_t* key,int fallback,const wchar_t*){
    if(!wcscmp(key,L"foveated_dlss"))return foveated;
    if(!wcscmp(key,L"vr_frame_generation"))return requestedFg;
    return fallback;
}
static HMODULE countLoad(const wchar_t*,HANDLE,DWORD){++loads;return nullptr;}
#define GetPrivateProfileIntW setting
#define GetFileAttributesW(path) FILE_ATTRIBUTE_NORMAL
#define LoadLibraryExW countLoad
#define GetModuleHandleW(name) nullptr
#define logf fixtureLog
#include "../mod/src/render_addons.h"
#undef logf
#undef GetModuleHandleW
#undef LoadLibraryExW
#undef GetFileAttributesW
#undef GetPrivateProfileIntW
static void check(bool ok,const char* why){if(!ok){printf("FAIL %s\n",why);exit(1);}}
static int starts=0,frames=0,commands=0,stops=0;
static void* lastDevice=nullptr;static void* lastQueue=nullptr;
extern "C" __declspec(dllexport) bool CheekyRuntime_Start(const cheeky_runtime::Start* in){
 check(in && in->size==56 && in->abi==1 && in->renderer==1 && in->host==1,"ABI and standalone D3D12 identity");
 check(!in->device && !in->queue,"start does not invent graphics");
 check(!wcscmp(in->config_directory,L"fixture"),"same companion configuration directory");
 ++starts;*in->attachment=73;return true;
}
extern "C" __declspec(dllexport) void CheekyRuntime_Tick(uint64_t id,uint32_t renderer,void* device,void* queue){
 check(id==73 && renderer==1,"attachment preserved");++frames;lastDevice=device;lastQueue=queue;
}
extern "C" __declspec(dllexport) bool CheekyRuntime_Command(uint64_t id,const char* command){check(id==73 && !strcmp(command,"fixture-command"),"unmodified command");++commands;return true;}
extern "C" __declspec(dllexport) bool CheekyRuntime_Snapshot(char* out,uint32_t bytes){if(bytes<3)return false;strcpy(out,"{}");return true;}
extern "C" __declspec(dllexport) void CheekyRuntime_Detach(uint64_t id){check(id==73,"detach attachment");++stops;}
int main(){
 for(requestedFg=0;requestedFg<=3;++requestedFg){
    render_addons::start(g_dir);
    check(loads==0 && !render_addons::ready && !render_addons::cfg.foveated,"disabled Cheeky never loaded before first frame");
    check(render_addons::cfg.frameGen==requestedFg,"independent frame generation setting retained");
 }
 foveated=1;
 render_addons::start(g_dir);
 check(loads==1 && render_addons::cfg.foveated,"enabled companion still requested at startup");
 puts("PASS disabled Cheeky skips startup interception for every frame generation choice");
 cheeky_runtime::Adapter a;char out[8]{};int dev=0,queue=0;
 check(!a.start(nullptr,L"fixture") && !a.send("fixture-command") && !a.state(out,sizeof out),"unavailable runtime does nothing");
 a.frame(&dev,&queue);check(frames==0,"no frame before attach");
 check(a.start(GetModuleHandleW(nullptr),L"fixture"),"attach");
 check(!a.start(GetModuleHandleW(nullptr),L"fixture") && starts==1,"no duplicate owner");
 check(a.send("fixture-command") && commands==1 && a.state(out,sizeof out) && !strcmp(out,"{}"),"settings API");
 a.frame(&dev,&queue);check(frames==1 && lastDevice==&dev && lastQueue==&queue,"uses caller graphics exactly");
 a.frame(&dev,nullptr);check(frames==2 && !lastDevice && !lastQueue,"missing queue pauses");
 a.frame(nullptr,&queue);check(frames==3 && !lastDevice && !lastQueue,"missing device pauses");
 a.frame(&dev,&queue);check(frames==4 && lastDevice==&dev && lastQueue==&queue,"resume real device");
 a.stop();a.stop();a.frame(&dev,&queue);check(stops==1 && frames==4 && !a.send("fixture-command"),"detach idempotent and rejects stale work");
 puts("PASS Cheeky runtime ABI, real graphics forwarding, pause/resume and single ownership");
}
