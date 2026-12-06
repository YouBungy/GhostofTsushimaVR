"""Replay short scheduling stalls through the shipping non-AFW frame cap."""
import argparse
from pathlib import Path
import subprocess
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--output',type=Path,default=ROOT/'build/frame-cap-cadence-check')
p.add_argument('--source',type=Path,default=ROOT/'mod/src/gotvr.cpp')
a=p.parse_args();s=a.source.read_text();start=s.index('static void capPace(int fps) {');end=s.index('\n// 0.18.64',start)
cpp=r'''
#include <cstdio>
#include <cstdlib>
#include <algorithm>
using u64=unsigned long long;using LONGLONG=long long;using UINT=unsigned;using HMODULE=void*;
#define WINAPI
struct LARGE_INTEGER {LONGLONG QuadPart;};
static LONGLONG clockUs=1000000;
static void QueryPerformanceFrequency(LARGE_INTEGER* p){p->QuadPart=1000000;}
static void QueryPerformanceCounter(LARGE_INTEGER* p){p->QuadPart=clockUs;}
static void Sleep(unsigned ms){clockUs+=ms*1000;}
static void YieldProcessor(){clockUs+=10;}
static void* LoadLibraryW(const wchar_t*){return nullptr;}
static void* GetProcAddress(void*,const char*){return nullptr;}
static u64 g_capWaits,g_capWaitUs,g_busyUs,g_busyN,g_drUs,g_drN;
''' + s[start:end] + r'''
static void check(bool ok,const char* what){if(!ok){printf("FAIL %s\n",what);std::exit(1);}}
int main(){
 capPace(90);auto prior=clockUs;
 clockUs+=25000;capPace(90);check(clockUs-prior==25000,"late frame must not gain another full-period wait");prior=clockUs;
 clockUs+=2000;capPace(90);check(clockUs-prior>=11111,"short stall must not permit catch-up frames 2 ms apart");prior=clockUs;
 for(int i=0;i<100;++i){clockUs+=4000;capPace(90);check(clockUs-prior>=11111&&clockUs-prior<11250,"stable cadence after a short stall");prior=clockUs;}
 clockUs+=2000000;capPace(90);check(clockUs-prior==2000000,"load stall does not add another delay");
 prior=clockUs;capPace(0);check(clockUs==prior,"uncapped mode does not wait");
 puts("PASS actual cap cadence: short/long stalls, no catch-up burst, stable 90 Hz, uncapped mode");
}
'''
a.output.mkdir(parents=True,exist_ok=True);src=a.output/'check.cpp';exe=a.output/'check.exe';src.write_text(cpp)
subprocess.run([str(a.compiler),'-std=c++17','-O2','-static',str(src),'-o',str(exe)],check=True)
result=subprocess.run([str(exe)],capture_output=True,text=True)
(a.output/'result.txt').write_text(result.stdout+result.stderr);print(result.stdout+result.stderr,end='');raise SystemExit(result.returncode)
