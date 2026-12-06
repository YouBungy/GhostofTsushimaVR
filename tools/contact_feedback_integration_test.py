"""Execute the actual contact-to-controller publication functions; no game needed."""
import argparse
import re
from pathlib import Path
import subprocess

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler', type=Path, required=True)
p.add_argument('--output', type=Path)
a = p.parse_args()
root = Path(__file__).resolve().parents[1]
out = a.output or root / 'build/contact-feedback-integration'
out.mkdir(parents=True, exist_ok=True)
source = (root / 'mod/src/vrinput.h').read_text(encoding='utf-8')

def function(name):
    match = re.search(r'static\s+\w+\s+' + re.escape(name) + r'\([^;{]*\)\s*\{', source)
    assert match, name
    start = match.start()
    body = source.index('{', start)
    depth = 1
    end = body + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]

code = r'''
#include "contact_feedback.h"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
using u64=uint64_t;using u32=uint32_t;
int contactFeedbackLock;
void AcquireSRWLockShared(int*){} void ReleaseSRWLockShared(int*){}
void AcquireSRWLockExclusive(int*){} void ReleaseSRWLockExclusive(int*){}
contact_feedback::BatchGate contactGate[2];
contact_feedback::Envelope contactPending[2],contactFloor[2],contactScrape[2];
bool contactCancel[2]{};
struct Shared {float hapLevel[2]{};} shared,*S=&shared;
float ordinary[2]{};
struct Sent{int hand;float amplitude;u32 ms;};std::vector<Sent> sent;
void pulse(int h,float amp,u32 ms,bool,bool,bool){sent.push_back({h,amp,ms});}
'''
code += function('contactLevelAt')
code += '\nfloat hapLevelAt(int h,u64 t){return fmaxf(ordinary[h],contactLevelAt(h,t));}\n'
code += function('contactFeedbackFrame') + '\n' + function('contactFeedbackTick')
code += r'''
int main(){
 using namespace contact_feedback;
 const bool allowed[2]{true,true};
 Contact skin{101,{-1,.7f,0},{},{1,0,0}},blade=skin;
 skin.handImpact=skin.handDrag=true;
 const u64 t=1000000000ull;
 contactFeedbackFrame(0,1000,1,true,true,nullptr,0,t);
 contactFeedbackFrame(1,1000,1,true,true,nullptr,0,t);
 contactFeedbackTick(1000,allowed);
 contactFeedbackFrame(0,1010,1,true,true,&skin,1,t+10000000);
 contactFeedbackFrame(1,1010,1,true,true,&blade,1,t+10000000);
 contactFeedbackTick(1010,allowed);
 assert(sent.size()==2&&sent[0].amplitude==sent[1].amplitude*.5f);
 // The real production caller reaches the vendor deadband at sub-ms samples.
 contactFeedbackFrame(0,1010,1,true,true,&skin,1,t+10200000);
 contactFeedbackFrame(1,1010,1,true,true,&blade,1,t+10200000);
 assert(contactGate[0].scrape==0&&contactGate[1].scrape==0);
 const auto pulseCount=sent.size();
 for(u64 now=1020;now<=1250;now+=10){
   contactFeedbackFrame(0,now,1,true,true,&skin,1,now*1000000);
   contactFeedbackFrame(1,now,1,true,true,&blade,1,now*1000000);
   contactFeedbackTick(now,allowed);
 }
 assert(sent.size()==pulseCount); // no impact spam while dragging
 assert(shared.hapLevel[0]>.02f&&shared.hapLevel[0]<shared.hapLevel[1]);
 // Existing stronger game feedback dominates, rather than stacking.
 ordinary[0]=.8f;contactFeedbackTick(1260,allowed);
 assert(shared.hapLevel[0]==.8f);ordinary[0]=0;
 // A pinned controller may move: only the resolved surface sliding counts.
 skin.shownSlide=blade.shownSlide=0;
 contactFeedbackFrame(0,1270,1,true,true,&skin,1,1270000000);
 contactFeedbackFrame(1,1270,1,true,true,&blade,1,1270000000);
 contactFeedbackTick(1270,allowed);
 assert(shared.hapLevel[0]==0&&shared.hapLevel[1]==0);
 assert(sent.size()==pulseCount);
 // One simultaneous accepted batch produces the hardest single event.
 contactFeedbackFrame(0,1300,1,true,true,nullptr,0,1300000000);
 contactFeedbackFrame(0,1400,1,true,true,nullptr,0,1400000000);
 Contact corner[2]{skin,blade};corner[0].surface=103;corner[1].surface=104;
 contactFeedbackFrame(0,1410,1,true,true,corner,2,1410000000);
 contactFeedbackTick(1410,allowed);
 assert(sent.size()==pulseCount+1&&sent.back().amplitude==impact(1).amplitude);
 contactFeedbackFrame(0,1410,1,true,true,corner,2,1410000000);
 contactFeedbackTick(1411,allowed);assert(sent.size()==pulseCount+1);
 // Refused/stale/disabled contact cancels only collision feedback.
 ordinary[0]=.7f;
 contactFeedbackFrame(0,1420,1,false,true,corner,2,1420000000);
 contactFeedbackTick(1420,allowed);
 assert(shared.hapLevel[0]==.7f&&!contactGate[0].have);
 contactFeedbackFrame(0,1430,2,true,true,corner,2,1430000000);
 contactFeedbackTick(1430,allowed);assert(sent.size()==pulseCount+1);
 // HIGGS's pinned event loop selects the last event, which would mask a
 // stronger earlier contact. Our batch deliberately preserves max strength
 // regardless of query order, then the motor mixes rather than adds levels.
 for(int order=0;order<2;++order){
   const u64 now=2000+400*order;
   contactFeedbackFrame(0,now,3+order,true,true,nullptr,0,now*1000000);
   Contact simultaneous[2]{blade,skin};
   simultaneous[0].surface=201;simultaneous[1].surface=202;
   if(order)std::swap(simultaneous[0],simultaneous[1]);
   ordinary[0]=order?.8f:0.f;
   const auto n=sent.size();
   contactFeedbackFrame(0,now+10,3+order,true,true,simultaneous,2,(now+10)*1000000);
   contactFeedbackTick(now+10,allowed);
   assert(sent.size()==n+(order?0:1));
   if(!order)assert(sent.back().amplitude==impact(1).amplitude);
   assert(shared.hapLevel[0]==(order?.8f:impact(1).amplitude));
 }
 puts("Actual contactFeedbackFrame/Tick: upstream smoothing, palm/item weights, quiet rest, single onset, no stacking, cancellation PASS");
}
'''
cpp = out / 'contact_feedback_integration.cpp'
exe = out / 'contact_feedback_integration.exe'
cpp.write_text(code, encoding='utf-8')
cc = a.compiler / 'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(cc), '-std=c++17', '-O2', '-static', '-I'+str(root/'mod/src'), str(cpp), '-o', str(exe)], check=True)
subprocess.run([str(exe)], check=True)
