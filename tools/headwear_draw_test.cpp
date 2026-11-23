#include "../mod/src/headwear_draw.h"
#include <array>
#include <cassert>
#include <cstdio>
using namespace headwear_draw;
static constexpr uintptr_t base=0x10000,hero=0x18000,rec=base,bind=base+0x100,part=base+0x200,mesh=base+0x300;
static std::array<unsigned char,0x1000> memory;
template<class T>static void put(uintptr_t p,T value){std::memcpy(memory.data()+p-base,&value,sizeof value);}
static bool read(void*,uintptr_t p,void *out,size_t n){if(p<base||p-base>memory.size()||n>memory.size()-(p-base))return false;std::memcpy(out,memory.data()+p-base,n);return true;}
int main(){
 put(rec+8,uintptr_t(0x22000));put(rec+0x10,bind);put(rec+0x18,part);put(part,mesh);
 put(bind+0x68,hero);put(bind+0x20,hero+0x500);put(bind+8,uintptr_t(0x23000));put(bind+0x10,uintptr_t(0x24000));
 // Positive asset-derived hat ID; head/headwear share bones and palette here.
 put(mesh+0x50,headwear_ids::keys[0]);Binding identity;
 assert(snapshot(read,nullptr,rec,hero,identity)==Status::Headwear);
 assert(validate(read,nullptr,identity)==Status::Headwear);
 auto original=memory;std::array<unsigned char,0x70> privateCopy{};
 assert(privateBinding(identity,memory.data()+0x100,0x70,0x25000,0x26000,privateCopy.data()));
 assert(memory==original && field<uintptr_t>(privateCopy.data(),8)==0x25000 && field<uintptr_t>(privateCopy.data(),0x10)==0x26000);
 assert(!privateBinding(identity,memory.data()+0x100,0x70,0x25000,0x26000,memory.data()+0x100));
 auto rejected=identity;rejected.key=0x77d44908111fc626ULL;
 privateCopy.fill(0xa5);const auto unchanged=privateCopy;
 assert(!privateBinding(rejected,memory.data()+0x100,0x70,0x25000,0x26000,privateCopy.data()));
 assert(privateCopy==unchanged);
 rejected=identity;rejected.record=0;
 assert(!privateBinding(rejected,memory.data()+0x100,0x70,0x25000,0x26000,privateCopy.data()));
 assert(privateCopy==unchanged);
 put(bind+8,uintptr_t(0x27000));assert(validate(read,nullptr,identity)==Status::Changed);memory=original;
 put(bind+0x68,hero+0x100);assert(snapshot(read,nullptr,rec,hero,identity)==Status::Other);memory=original;
 // Real native head/beard IDs from the captured owned draw chain must NEVER
 // receive the hat palette, despite having the exact same hero/binding.
 for(uint64_t key:{0x77d44908111fc626ULL,0x553f272fd15580bdULL,0xba5583bc33da6bbeULL,0xf75e2aa67f632636ULL,0ULL,1ULL}){
  put(mesh+0x50,key);assert(snapshot(read,nullptr,rec,hero,identity)==Status::Other);
 }
 puts("Headwear draw identity: hat-only asset ID, native head/beard exclusions, owner/pose changes, private current+previous binding PASS");
}
