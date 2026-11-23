// Real production settings/hook adapter, with private INI and native-call stubs.
// Does not launch a game, touch owner settings, or install a hook.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
#include <cwchar>
#include <cstdint>
using u8=uint8_t;using u64=uint64_t;
static u8 *g_base=nullptr;
static wchar_t g_dir[MAX_PATH]{};
static bool g_playFlat=false;
static struct {int xr=4;}g_cfg;
static bool readable(const void *p,size_t n){
    MEMORY_BASIC_INFORMATION m{};
    return p&&VirtualQuery(p,&m,sizeof m)&&m.State==MEM_COMMIT&&
        !(m.Protect&(PAGE_NOACCESS|PAGE_GUARD))&&n<=uintptr_t(m.BaseAddress)+m.RegionSize-uintptr_t(p);
}
static void logf(const char*,...){}
static constexpr int MH_OK=0;
static int hooks=0,hookResult=0;
static int nativeQuery(u8*,unsigned,unsigned,const float*,const void*,u8**,unsigned,u8*){return 0;}
static int MH_CreateHook(void*,void*,void**out){++hooks;if(!hookResult)*out=(void*)nativeQuery;return hookResult;}
static const char *MH_StatusToString(int){return "fixture";}
namespace fp {static u8 *heroPtr(){return nullptr;}}
#include "../mod/src/contact_native.h"
static std::string contents(const wchar_t *path){
    FILE *f=_wfopen(path,L"rb");assert(f);std::string result;char text[128];size_t n;
    while((n=fread(text,1,sizeof text,f)))result.append(text,n);fclose(f);return result;
}
int main(){
    wchar_t cwd[MAX_PATH],ini[MAX_PATH];assert(GetCurrentDirectoryW(MAX_PATH,cwd));
    swprintf(g_dir,MAX_PATH,L"%ls\\contact-settings-%lu",cwd,GetCurrentProcessId());
    assert(CreateDirectoryW(g_dir,nullptr));swprintf(ini,MAX_PATH,L"%ls\\gotvr.ini",g_dir);
    constexpr u8 signature[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    std::vector<u8> image(0x594000);g_base=image.data();memcpy(g_base+0x593cf0,signature,sizeof signature);
    const auto run=[&](const char *options,bool hands,bool weapons,bool active,int expectedHooks){
        FILE *f=_wfopen(ini,L"wb");assert(f);
        fprintf(f,"; private fixture only\r\n[gotvr]\r\nunknown_key=keep\r\nfp_hand_up_cm=12.5\r\n%s",options);fclose(f);
        const auto before=contents(ini);contact_native::init();
        assert(contact_control::hands==hands&&contact_control::weapons==weapons&&contact_control::enabled==active);
        assert(hooks==expectedHooks&&contents(ini)==before);
    };
    run("",false,false,false,0); // defaults do no native work and write nothing
    run("hand_collisions=1\r\n",true,false,true,1);
    run("weapon_collisions=1\r\n",false,true,true,1); // shared detour reused
    run("hand_collisions=1\r\nweapon_collisions=1\r\n",true,true,true,1);
    run("hand_collisions=0\r\nweapon_collisions=0\r\n",false,false,false,1);
    g_playFlat=true;run("hand_collisions=1\r\nweapon_collisions=1\r\n",false,false,false,1);g_playFlat=false;
    g_cfg.xr=0;run("weapon_collisions=1\r\n",false,false,false,1);g_cfg.xr=4;
    contact_native::original=nullptr;image[0x593cf0]=0;
    run("hand_collisions=1\r\n",false,false,false,1); // unsupported exe fails closed
    memcpy(g_base+0x593cf0,signature,sizeof signature);hookResult=1;
    run("weapon_collisions=1\r\n",false,false,false,2);assert(!contact_native::original);
    hookResult=0;run("weapon_collisions=1\r\n",false,true,true,3);
    puts("contact settings: off defaults, independent options, shared hook, mode/signature/failure gates and byte-preserved INI PASS");
}
