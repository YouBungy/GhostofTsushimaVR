#include "../mod/src/training_thrust.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
 using namespace training_thrust;
 Context child{10,5,true},adult{10,6,false},reused{10,6,true},other{11,5,true};
 Request r;
 assert(!r.begin(adult,1000));assert(r.begin(child,1000,40));
 assert(!r.begin(child,1100)); // another stroke cannot extend a held Y forever
 assert(r.inputAt==1040 && holdMs>=400 && holdMs<1500);
 assert(r.holding(child,1040+holdMs-1));assert(!r.holding(child,1040+holdMs));
 assert(r.current(child,1040+holdMs)); // duplicate-hit lifetime must NOT lock out the next heavy
 assert(!r.launch(child,1200,0x9600081c23bec5caULL));
 assert(!r.duplicate(child,1600,10,piercingHit,false));
 assert(r.launch(child,1650,piercingAction));
 assert(r.duplicate(child,1700,10,piercingHit,false));
 assert(r.duplicate(child,1700,10,0x150cf80d26dc7608ULL,false));
 assert(!r.duplicate(child,1700,10,0x150cf80d26dc7607ULL,false));
 assert(!r.duplicate(adult,1700,10,0x150cf80d26dc7608ULL,false));
 assert(!r.duplicate(child,1700,10,0x150cf80d26dc7608ULL,true));
 assert(!r.duplicate(child,1700,10,piercingHit,true)); // physical contact remains
 assert(!r.duplicate(child,1700,11,piercingHit,false));
 assert(!r.duplicate(child,1700,10,0x522baba1b8c7943cULL,false));
 for(auto c:{adult,reused,other})assert(!r.duplicate(c,1700,10,piercingHit,false));
 assert(!r.duplicate(child,2800,10,piercingHit,false));
 assert(!r.duplicate(child,999,10,piercingHit,false));
 assert(r.begin(reused,1900));assert(!r.launched);
 Request missed;assert(missed.begin(child,2000));missed.inputSerial=31;
 assert(!missed.retireMiss(child,2100,31)); // no cancellation during preparation
 assert(missed.launch(child,2450,piercingAction));
 assert(!missed.retireMiss(adult,2460,31));assert(!missed.retireMiss(child,2460,30));
 assert(missed.retireMiss(child,2460,31));assert(missed.begin(child,2470));
 Tap tap;tap.begin(child,12,3000,3090);
 assert(!tap.release(child,3016,12)); // never drop Y before native acknowledgment
 assert(!tap.launch(child,2999,12,Tap::startAction));
 assert(!tap.launch(child,3016,12,piercingAction));
 assert(!tap.launch(adult,3016,12,Tap::startAction));
 assert(tap.launch(child,3016,12,Tap::startAction));
 assert(tap.release(child,3017,12)); // no remaining 74-ms hold
 assert(!tap.release(child,3017,13)); // a new thrust/defensive press owns input now
 assert(!tap.release(reused,3017,12));assert(!tap.release(other,3017,12));
 assert(!tap.release(child,3090,12));
 tap.begin(child,13,3200,3290);assert(!tap.release(child,3216,13));
 assert(tap.launch(child,3289,13,Tap::startAction)); // slow native tick still gets its edge
 tap.begin(child,14,3300,3390);
 assert(!tap.launch(adult,3310,14,Tap::secondStartAction));
 assert(!tap.launch(reused,3310,14,Tap::secondStartAction));
 assert(!tap.launch(other,3310,14,Tap::secondStartAction));
 assert(!tap.launch(child,3299,14,Tap::secondStartAction));
 assert(!tap.launch(child,3390,14,Tap::secondStartAction));
 assert(!tap.launch(child,3310,15,Tap::secondStartAction));
 assert(!tap.launch(child,3310,14,Tap::secondStartAction+1));
 assert(tap.launch(child,3310,14,Tap::secondStartAction));
 assert(tap.release(child,3311,14));
 assert(!tap.launch(child,3312,14,Tap::secondStartAction));
 // Exact post-launch native preparation, including failed layout/signature reads.
 uint8_t action[0x140]{},definition[0x20]{};
 constexpr uintptr_t base=0x140000000ULL;
 const uint8_t sig[]={0x0f,0x57,0xc0,0x0f,0x2f,0xc8,0x73,0x08,0xf3,0x0f,0x10,0x0d,0x80,0xdf,0x9a,0x00};
 auto put=[](void *p,const auto &v){std::memcpy(p,&v,sizeof v);};
 put(action,base+0x1215428);put(action+0x38,child.hero);
 put(action+0x28,(uintptr_t)definition);put(definition+0x18,Tap::startAction);put(action+0x138,1.f);
 bool failRead=false,badSig=false;
 auto read=[&](uintptr_t p,void *d,size_t n){
     if(failRead)return false;
     if(p==base+0x9ee6e0){assert(n==sizeof sig);std::memcpy(d,sig,n);if(badSig)((uint8_t*)d)[0]^=1;return true;}
     if((p>=(uintptr_t)action && p+n<=(uintptr_t)action+sizeof action) ||
        (p>=(uintptr_t)definition && p+n<=(uintptr_t)definition+sizeof definition)){std::memcpy(d,(void*)p,n);return true;}
     return false;
 };
 Request prep;assert(prep.begin(child,4000,40));prep.inputSerial=27;
 auto tryAt=[&](Context c,uint64_t t,uint64_t serial){return prepare(prep,c,t,serial,(uintptr_t)action,base,read);};
 assert(!tryAt(child,4039,27));assert(!tryAt(child,4040,28));
 for(auto c:{adult,reused,other})assert(!tryAt(c,4040,27));
 assert(!tryAt(child,4040+holdMs,27));
 failRead=true;assert(!tryAt(child,4040,27));failRead=false;
 badSig=true;assert(!tryAt(child,4040,27));badSig=false;
 put(action+0x38,other.hero);assert(!tryAt(child,4040,27));put(action+0x38,child.hero);
 put(definition+0x18,piercingAction);assert(!tryAt(child,4040,27));put(definition+0x18,Tap::startAction);
 put(definition+0x18,Tap::secondStartAction);assert(!tryAt(child,4040,27));put(definition+0x18,Tap::startAction);
 put(action+0x138,1.5f);assert(!tryAt(child,4040,27));put(action+0x138,1.f);
 put(action,base+0x1215420);assert(!tryAt(child,4040,27));put(action,base+0x1215428);
 assert(!prep.prepared);assert(tryAt(child,4040,27));assert(!tryAt(child,4041,27));
 assert(prep.begin(reused,6000));assert(!prep.prepared&&!prep.inputSerial);
 puts("Training thrust: charged native input, no repeat extension, native-only duplicate, owner/epoch/expiry PASS");
}
