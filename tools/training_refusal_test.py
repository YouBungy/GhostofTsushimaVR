"""Compile actual child HitScope and bounded worker refusal drain with fake I/O."""
from pathlib import Path
import argparse
import subprocess

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp')
a=p.parse_args()
s=a.source.read_text(encoding='utf-8')
start=s.index('struct RefusalReceipt {')
receipt=s[start:s.index('static training_thrust::Context context();',start) if 'static training_thrust::Context context();' in s[start:] else s.index('static void cancel()',start)]
start=s.index('struct HitScope {',s.index('namespace trainingNative {'))
scope=s[start:s.index('\n};',start)+3]
code=r'''
#include "training_contact.h"
#include "training_lifecycle.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstdarg>
#include <cstring>
using u8=unsigned char;using u32=uint32_t;using u64=uint64_t;
static u64 clockNow=1100;static u64 GetTickCount64(){return clockNow;}
static int lock=0;static bool busy=false,hook=false;static int lines=0;
static void AcquireSRWLockExclusive(int*){assert(!lock);lock=1;}
static void ReleaseSRWLockExclusive(int*){assert(lock==1);lock=0;}
static bool TryAcquireSRWLockShared(int*){if(busy)return false;assert(!lock);lock=1;return true;}
static void ReleaseSRWLockShared(int*){assert(lock==1);lock=0;}
static void logf(const char*,...){assert(!hook&&!lock);++lines;}
static bool readable(const void *p,size_t){return p!=nullptr;}
alignas(8) static u8 record[0x90]{};
static bool gv_safe_copy(void *dest,const void *source,size_t size){
 const auto begin=(uintptr_t)record, at=(uintptr_t)source;
 if(at<begin || at-begin>sizeof record || size>sizeof record-(at-begin))return false;
 std::memcpy(dest,source,size);return true;
}
struct Serial {
 u64 value=25;unsigned reads=0;bool changeOnSecond=false;
 u64 load(){++reads;if(changeOnSecond&&reads==2)++value;return value;}
 Serial& operator=(u64 v){value=v;reads=0;changeOnSecond=false;return *this;}
};
namespace vrin {static Serial nForced;}
static training_thrust::Context c{0x10000,7,true};
static training_thrust::Context context(){return c;}
static training_contact::Gate contactGate;
static training_lifecycle::Trace lifecycle;
static training_thrust::Context inputOwner=c;
static u64 inputSerial=25;static int inputKind=0;
static bool nativeSwordRecord(u8 *rec,const training_thrust::Context &,u32 *stage=nullptr){const bool ok=training_contact::attack(0,*(u64*)(rec+0x80));if(stage)*stage=ok?0:5;return ok;}
static u64 inputDeniedSerial=0;
static bool nativeHit=false,ownsHit=false,acceptedHit=false,feedbackGiven=false,injecting=false;
static uintptr_t nativeTarget=0;
ACTUAL_RECEIPT
ACTUAL_SCOPE
static void attempt(u64 id,uintptr_t target=0x20000){
 std::memset(record,0,sizeof record);
 *(uintptr_t*)(record+0x58)=c.hero;*(uintptr_t*)(record+0x48)=target;*(u64*)(record+0x80)=id;
 hook=true;{HitScope scope(record);}hook=false;assert(!lock);
}
int main(){
 constexpr u64 light=0x74bf02936aeeeb48ULL;
 assert(contactGate.arm(c,1000,0x20000,900,25,0));
 // Model a worker forcePress between the attempted serial and any accidental reload.
 vrin::nForced.changeOnSecond=true;
 attempt(0x1234);assert(vrin::nForced.reads==1&&refusalReceipt.serial==25);
 assert(refusalReceipt.total==1&&refusalReceipt.reason==32);
 vrin::nForced=25;
 assert(inputDeniedSerial==0&&!contactGate.consumed&&lines==0); // unrelated producer cannot poison a pending hit
 drainRefusals(1100);assert(lines==0);
 busy=true;drainRefusals(4000);assert(lines==0&&!lock);
 busy=false;drainRefusals(4000);assert(lines==1&&!contactGate.consumed);
 drainRefusals(4100);drainRefusals(6100);assert(lines==1);
 vrin::nForced=26;inputSerial=26;attempt(light);assert(refusalReceipt.reason==16&&lines==1&&inputDeniedSerial==26); // actual early wooden sword contact
 // Reader cannot publish a partial receipt while the native lock is busy.
 busy=true;drainRefusals(6200);assert(lines==1);busy=false;
 drainRefusals(6200);assert(lines==2);
 vrin::nForced=25;inputSerial=25;attempt(light,0x30000);
 assert(refusalReceipt.reason==4&&inputDeniedSerial!=25&&!contactGate.consumed);
 attempt(light);assert(contactGate.consumed&&refusalReceipt.total==3);
 attempt(light);assert(refusalReceipt.reason==1&&inputDeniedSerial!=25);
 const auto total=refusalReceipt.total;
 c.training=false;attempt(light);assert(refusalReceipt.total==total);c.training=true;
 injecting=true;attempt(light);assert(refusalReceipt.total==total);injecting=false;
 for(unsigned i=0;i<100;++i){clockNow=9000+i*2100;attempt(light);drainRefusals(clockNow);}
 assert(lines==32&&!lock&&contactGate.consumed);
 assert(!ownsHit&&!nativeHit&&!acceptedHit&&!feedbackGiven&&nativeTarget==0);
 puts("PASS actual training refusal receipt: exact reason/serial, no native-hook I/O, busy-lock refusal, bounded worker drain, adult/injected and gameplay unchanged");
}
'''.replace('ACTUAL_RECEIPT',receipt).replace('ACTUAL_SCOPE',scope)
out=root/'build/training-refusal-check';out.mkdir(parents=True,exist_ok=True)
cpp=out/'actual.cpp';cpp.write_text(code,encoding='utf-8');exe=out/'actual.exe'
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I',str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
