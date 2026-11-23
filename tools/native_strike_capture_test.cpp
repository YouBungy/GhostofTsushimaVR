#define NOMINMAX
#include <windows.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cassert>
#include <vector>
#include <utility>
#include <direct.h>
using u8=unsigned char;using u32=unsigned int;using u64=unsigned long long;
static bool g_playFlat=true;static std::atomic<u32> g_renderEpoch{7};static wchar_t g_dir[MAX_PATH];
static u8 *g_base=(u8*)0x140000000ull;
static std::vector<std::pair<const u8*,size_t>> memory;
static bool readable(const void *p,size_t n){for(auto m:memory)if((uintptr_t)p>=(uintptr_t)m.first && n<=m.second && (uintptr_t)p-(uintptr_t)m.first<=m.second-n)return true;return false;}
static void logf(const char*,...){}
namespace fp {static u8 *hero=nullptr;static u8 *heroPtr(){return hero;}static int classId(const u8 *p){return *(const int*)p;}}
#include "../mod/src/native_strike_capture.inc"
int main(){
    using namespace native_strike_capture;
    alignas(8) u8 hero[0x8000]{},target[0x2000]{},record[0x120]{},def[0xb0]{},messageBytes[0x120]{},component[0x1000]{},block[0x800]{};
    u8 *holder=def;u64 tags[2]={123,456};fp::hero=hero;*(int*)target=14;
    for(auto p:{std::make_pair(hero,sizeof hero),std::make_pair(target,sizeof target),std::make_pair(record,sizeof record),std::make_pair(def,sizeof def),std::make_pair(messageBytes,sizeof messageBytes)})memory.push_back(p);
    memory.push_back({(u8*)&holder,sizeof holder});memory.push_back({(u8*)tags,sizeof tags});
    memory.push_back({component,sizeof component});memory.push_back({block,sizeof block});
    *(int*)component=24;*(u8**)(hero+0x408)=block;*(u8**)(block+0x238)=component;
    *(u8**)(record+0x60)=*(u8**)(record+0x78)=component;
    *(u64*)(record+0x68)=*(u64*)(component+0x318)=0x200000000ull;*(u64*)record=(u64)g_base+0x1234;
    *(u8**)(record+0x48)=target;*(u8**)(record+0x58)=hero;*(u8***)(record+0x50)=&holder;
    *(u64**)(record+0xf0)=tags;*(int*)(record+0xf8)=2;*(u64*)(record+0x80)=0x123;
    *(u64*)(def+0x88)=0x123;*(float*)(target+0x1974)=100;
    *(u8**)(messageBytes+0x48)=hero;*(u32*)(messageBytes+0x90)=0x41;*(float*)(messageBytes+0x94)=-20;
    enabled=false;{Scope s(record,false);}assert(queueWrite==0 && !current);
    enabled=true;{Scope s(record,true);}assert(queueWrite==0 && !current);
    g_playFlat=false;{Scope s(record,false);}assert(queueWrite==0);g_playFlat=true;
    *(int*)(record+0xf8)=33;{Scope s(record,false);}assert(queueWrite==0);*(int*)(record+0xf8)=2;
    action(Launch,hero,(u8*)0x123000,0xc558a731906f1fe0ull);
    {Scope s(record,false);message(target,messageBytes);*(float*)(target+0x1974)=80;
        // Stop during delivery: the record must retain the action at hit entry.
        action(Stop,hero,(u8*)0x123000,0xc558a731906f1fe0ull);
    }
    assert(queueWrite==3 && !current);
    const auto e=queue[2];assert(e.kind==Hit && e.healthOk && e.actorStable && e.messages==1 && e.healthBefore==100 && e.healthAfter==80);
    assert(e.actionsOk && e.activeCount==1 && e.activeId[0]==0xc558a731906f1fe0ull);
    assert(e.definitionOk && e.tagsCount==2 && e.tags[1]==456);
    assert(e.bindingOk && e.componentSlot==0x238 && e.object68InComponent && e.object68Offset==0x318 && e.recordVtableRva==0x1234);
    memset(def,0,sizeof def);tags[1]=0;assert(*(u64*)(e.definition+0x88)==0x123 && e.tags[1]==456);
    {Scope outer(record,false);{Scope synthetic(record,true);message(target,messageBytes);}assert(outer.e.messages==0);message(target,messageBytes);assert(outer.e.messages==1);}
    assert(!current);
    {Scope s(record,false);message(target,messageBytes);message(target,messageBytes);}assert(queue[(queueWrite-1)%256].messages==2);
    {Scope s(record,false);++g_renderEpoch;}assert(!queue[(queueWrite-1)%256].actorStable && !queue[(queueWrite-1)%256].healthOk);
    // Loss is explicit and never overwrites an unconsumed record.
    while(queueWrite-queueRead<256)push(Event{});const auto first=queue[0];push(Event{});assert(dropped==1 && queue[0].sequence==first.sequence);
    wchar_t cwd[MAX_PATH];GetCurrentDirectoryW(MAX_PATH,cwd);
    swprintf(g_dir,MAX_PATH,L"%ls\\native-strike-fixture-%lu-%llu",cwd,GetCurrentProcessId(),GetTickCount64());
    assert(!_wmkdir(g_dir));wchar_t ini[MAX_PATH];swprintf(ini,MAX_PATH,L"%ls\\gotvr.ini",g_dir);
    assert(WritePrivateProfileStringW(L"gotvr",L"debug_heavy_stab_capture",L"1",ini));init();assert(enabled && output[0]);
    while(queueRead<queueWrite)drain();
    FILE *f=_wfopen(output,L"rb");assert(f);char line[12000];int lines=0,hits=0;
    while(fgets(line,sizeof line,f)){++lines;hits+=strstr(line,"\"kind\":3")!=nullptr;assert(!strstr(line,"nan"));}fclose(f);
    assert(lines>256 && hits==4);
    printf("native strike capture: pointer ownership, native-only, nested delivery, entry action snapshot, ambiguity, actor epoch, overflow and disk output PASS\n");
}
