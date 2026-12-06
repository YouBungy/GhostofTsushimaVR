#include <cwchar>
#include "../mod/src/native_pair_lease.h"
#include <cassert>
#include <cstdio>
static GvShared s{};
int main(){
 s.texGen=1;GvNativePairWrite pair;
 for(int e=0;e<2;e++)for(int b=0;b<3;b++){s.slot[e][b].frame=100+2*b;s.slotEpoch[e][b]=7;}
 // A displayed eye and an older in-flight eye occupy different slots. The old
 // independent allocator could replace opposite halves of pending pairs.
 GvLeaseAtomic heldLeft{&s.imageLease[0]},heldRight{&s.imageLease[4]};
 assert(image_lease::claim(heldLeft,1,image_lease::Reader));
 assert(image_lease::claim(heldRight,1,image_lease::Reader));
 {GvWriteLease first(&s);assert(pair.first(first,0,7,106)==2);
  GvLeaseAtomic other{&s.imageLease[5]};assert(!image_lease::claim(other,1,image_lease::Reader));}
 assert(pair.pending==5); // first eye complete; second destination still reserved
 pair.boundary(&s,true,1,7,107);
 {GvWriteLease second(&s);assert(pair.second(second,1,7,107)==2);assert(pair.pending<0);}
 assert(s.imageLease[2]==0 && s.imageLease[5]==0);
 image_lease::release(heldLeft,1,image_lease::Reader);image_lease::release(heldRight,1,image_lease::Reader);
 // Oldest matching storage is reused, independent of round-robin positions.
 {GvWriteLease first(&s);assert(pair.first(first,1,7,108)==0);}
 {GvWriteLease wrong(&s);assert(pair.second(wrong,0,7,111)<0);} // missing second eye
 assert(s.imageLease[0]==0);
 {GvWriteLease first(&s);assert(pair.first(first,0,7,110)==0);}
 pair.boundary(&s,false,1,7,111);assert(s.imageLease[3]==0);
 {GvWriteLease first(&s);assert(pair.first(first,0,7,112)==0);}
 pair.cancel();
 // The reports show a complete pending pair disappearing between the metadata
 // read and the host's claim. Keep the oldest usable continuation when a
 // different complete destination is also writable (same-eye pair identity).
 s.nativeFgPace=2;s.nativeFgAccepted=(LONG64(uint64_t(7)<<32)|100);
 for(int e=0;e<2;++e)for(int b=0;b<3;++b){
    auto &slot=s.slot[e][b];slot.flags=GV_SLOT_NATIVE;slot.gen=1;slot.fence=1;slot.frame=100+2*b;
 }
 assert(image_lease::claim(heldLeft,1,image_lease::Reader));
 {GvWriteLease first(&s);assert(pair.first(first,0,7,106)==2);}pair.cancel();
 // A genuine previous gap still preserves the earliest one actually present.
 for(int e=0;e<2;++e){s.slot[e][1].frame=110;s.slot[e][2].frame=112;}
 {GvWriteLease first(&s);assert(pair.first(first,1,7,114)==2);}pair.cancel();
 // Only complete pairs from the active epoch can receive this preference.
 s.slot[1][1].frame=108;
 {GvWriteLease first(&s);assert(pair.first(first,0,7,114)==1);}pair.cancel();
 s.slot[1][1].frame=110;
 s.nativeFgAccepted=(LONG64(uint64_t(6)<<32)|100);
 {GvWriteLease first(&s);assert(pair.first(first,0,7,114)==1);}pair.cancel();
 s.nativeFgPace=0;s.nativeFgAccepted=(LONG64(uint64_t(7)<<32)|100);
 {GvWriteLease first(&s);assert(pair.first(first,0,7,114)==1);}pair.cancel();
 // No stalls when the preferred destination is the only writable pair.
 s.nativeFgPace=2;GvLeaseAtomic busy{&s.imageLease[5]};
 assert(image_lease::claim(busy,1,image_lease::Reader));
 {GvWriteLease first(&s);assert(pair.first(first,0,7,114)==1);}pair.cancel();
 image_lease::release(busy,1,image_lease::Reader);image_lease::release(heldLeft,1,image_lease::Reader);
 for(int e=0;e<2;++e)for(int b=0;b<3;++b)s.slot[e][b].frame=100+2*b;
 s.nativeFgPace=0;
 {GvWriteLease first(&s);assert(pair.first(first,0,7,112)==0);}
 // Generation replacement cannot release a new allocation's lease.
 s.texGen=2;s.imageLease[3]=(LONG64)image_lease::token(2,image_lease::Reader);
 pair.boundary(&s,true,1,7,113);assert(s.imageLease[3]==(LONG64)image_lease::token(2,image_lease::Reader));
 for(auto &l:s.imageLease)l=(LONG64)image_lease::token(2,image_lease::Reader);
 {GvWriteLease full(&s);assert(pair.first(full,0,8,114)<0 && full.index<0);}
 puts("Native pair buffers: paired reservation, interleaved readers, second-eye ownership, oldest reuse, gaps/context/generation/full refusal PASS");
}
