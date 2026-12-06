// Run the actual November readback, removal and VM field routines on inert data.
// LoadLibraryEx maps the image without executing startup. No scene or GPU.
#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <cassert>
using u8=unsigned char; using u64=uint64_t;
static u8 *g_base;
struct Sig { const char* name; unsigned rva; const char* pattern; };
static bool checkSig(Sig s){
  const char* c=s.pattern;auto p=g_base+s.rva;
  while(*c){char* next;auto b=strtoul(c,&next,16);if(c==next || *p++!=b)return false;c=next;}
  return true;
}
static bool readable(const void* p,size_t n){return p&&n;}
namespace fp::frozen_render_pose {
static bool katanaRead(uintptr_t p,void* out,size_t n){
  SIZE_T done=0;return ReadProcessMemory(GetCurrentProcess(),(void*)p,out,n,&done) && done==n;
}}
namespace game_layout { static bool updated=true; }
namespace cbt::gtr::r6{
using FnH=void(*)(u8*,u8**);
static bool bfxReady(){return false;}
static bool bfxIsTpl(u8*,u64){return false;}
static u8* bfxFindIn(u8*,u64,int,void*){return nullptr;}
static constexpr int RVA_TPL_MAKE=0xced930;
static void bfxReleaseAt(u8**){assert(false);}
}
#include "blade_native_wipe.inc"
template<class T> void put(u8* base,int off,T value){memcpy(base+off,&value,sizeof value);}
static u8 actor[0x100]{},fx[0x80]{},*ref=fx;
static int spawnCount=0;
static u8* fakeSpawn(u8*,int n){assert(n==0);++spawnCount;return actor;}
static bool strong(u8*){return false;}
int wmain(int argc,wchar_t** argv){
  assert(argc==2);
  g_base=(u8*)LoadLibraryExW(argv[1],nullptr,DONT_RESOLVE_DLL_REFERENCES);
  assert(g_base);
  using namespace native_wipe;
  assert(ready());
  alignas(16) u8 item[0x600]{},def[0xa0]{},groups[0x50]{},scope[0xb0]{},schema[0x88]{},desc[24]{},iface[24]{},entry[24]{},storage[0x15f8]{},component[0x300]{};
  u64 bits=0x89;
  put(item,0x20,scope);put(item,0x28,def);put(item,0x4f0,&bits);put(item,0x2e8,component);
  put(def,0x90,groups);put(def,0x98,1);put(groups,12,(unsigned short)2);put(groups,14,(unsigned short)3);
  put(groups,0x40,groupKey);put(groups,0x48,groups);
  put(scope,0x20,schema);put(scope,0x78,storage);put(scope,0x90,(unsigned short)sizeof storage);
  put(schema,0x18,desc);put(schema,0x20,1);put(schema,0x68,iface);put(iface,0,entry);put(iface,8,1);
  put(entry,0,itemClass);put(desc,0,dirtyKey);put(desc,8,0xb60);put(desc,12,1);
  const auto blade=uintptr_t(item);
  auto &flag=storage[0xb60];flag=1;storage[0xb61]=0xad;storage[0xb5f]=0xba;
  assert(dirtyField(blade)==&flag);State before{};assert(inspect(blade,before)&&before.dirty&&!before.removed);
  g_base[0x1cf535b]=1;put(g_base,0x14ace68,1.0f);
  int count=0;auto fire=[&](uintptr_t b){assert(b==blade && bits==0x8d);++count;return true;};
  auto first=apply(blade,fire);
  assert(first.result==Result::Changed && first.flagCleared && first.spray && count==1 && !flag && bits==0x8d);
  assert(storage[0xb61]==0xad && storage[0xb5f]==0xba);
  assert(apply(blade,fire).result==Result::Clean && count==1);
  // The stock re-staining path reopens this group without touching adjacent bits.
  reinterpret_cast<void(*)(uintptr_t,u64)>(g_base+0x587700)(blade,groupKey);
  assert(bits==0x89);flag=1;
  assert(apply(blade,fire).spray && count==2 && !flag);
  g_base[0x1cf535b]=0;bits&=~4ull;flag=1;
  assert(!apply(blade,fire).spray && count==2 && !flag && bits==0x8d);
  flag=1;put(groups,0x40,u64(0));
  assert(apply(blade,fire).result==Result::Unavailable && flag && count==2);
  put(groups,0x40,groupKey);put(item,0x4f0,uintptr_t(0));
  assert(apply(blade,fire).result==Result::Unavailable && flag);
  put(item,0x4f0,&bits);put(desc,8,0x15f8);
  assert(!dirtyField(blade));put(desc,8,0xb60);put(desc,12,3);
  assert(!dirtyField(blade));
  // Real script SPAWN wrapper, synthetic object factory and script handle.
  // The factory must be called exactly once with the native default argument.
  alignas(16) u8 tpl[16]{},vt[0x1c8]{},objvt[0x40]{};
  put(tpl,0,vt);put(vt,0x1c0,fakeSpawn);put(actor,0x50,&ref);
  put(fx,0,objvt);put(objvt,0x28,strong);put(fx,8,1);
  u8* handle=nullptr;
  reinterpret_cast<void(*)(u8*,u8**)>(g_base+0xced930)(tpl,&handle);
  assert(handle==fx && spawnCount==1 && *(int*)(fx+8)==2);
  game_layout::updated=false;
  assert(apply(blade,fire).result==Result::Unavailable);
  puts("PASS retail group lookup, removal, bit readback, typed one-byte VM field, clean repeat, re-blood, blood disabled, unavailable group, wrong field type, scope bounds, version guard. Real SPAWN passed with a simulated factory. No image rendered.");
}