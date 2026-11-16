#include <cwchar>
#include "../mod/src/gotvr_shared.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
static GvShared storage{};
static GvShared *S=&storage;
static int texGen=1;
struct Fence {uint64_t completed=0;uint64_t GetCompletedValue(){return completed;}} fence;
static Fence *ownFence=&fence;
#include "../mod/src/host_image_leases.inc"
int main(){
 using namespace borrowed_images;
 S->texGen=1;
 begin();for(unsigned i=0;i<GV_TEXCOUNT;++i)assert(take(i));
 use(0,true);use(3,true);retire();
 assert(owns(0)&&owns(3));
 for(unsigned i : {1u,2u,4u,5u}) {
  assert(!owns(i));GvLeaseAtomic a{&S->imageLease[i]};
  assert(image_lease::claim(a,1,image_lease::Writer));
  assert(image_lease::release(a,1,image_lease::Writer));
 }
 submitted(7);
 // Pick a different pair next frame, before the old GPU work completes.
 begin();assert(take(1)&&take(4));use(1,true);use(4,true);retire();
 assert(owns(0)&&owns(3)); // old in-flight reads must not become writable
 GvLeaseAtomic old{&S->imageLease[0]};assert(!image_lease::claim(old,1,image_lease::Writer));
 fence.completed=7;retire();assert(!owns(0)&&!owns(3));assert(owns(1)&&owns(4));
 submitted(9);abandon();assert(owns(1)&&owns(4));
 fence.completed=9;abandon();assert(!owns(1)&&!owns(4));
 puts("PASS host leases: unused candidates released before GPU submission, selected/in-flight reads protected, shutdown waits for completion");
}
