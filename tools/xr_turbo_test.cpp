// Exercise the production Windows handoff with an ordered fake runtime. Real
// events make the early-publication case independent of machine speed.
#include "../mod/src/xr_turbo.h"
#include <cassert>
#include <cstdio>
using namespace xr_turbo;
struct Runtime {
    HANDLE endEntered=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    HANDLE sampled=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    DWORD mainThread=GetCurrentThreadId();
    int waits=0,begins=0,ends=0,publications=0;
    bool render=true,fail=false;
    void begin(const Ticket& t) { assert(t.result==XR_SUCCESS); assert(t.state.predictedDisplayTime==(begins+1)*10); ++begins; }
    void end(bool overlap) {
        assert(GetCurrentThreadId()==mainThread && begins==ends+1);
        if(overlap) { SetEvent(endEntered); assert(WaitForSingleObject(sampled,3000)==WAIT_OBJECT_0); }
        ++ends;
    }
    void wait(Ticket& t) {
        ++waits;
        t.result=fail?XR_ERROR_RUNTIME_FAILURE:XR_SUCCESS;
        t.state.predictedDisplayTime=waits*10;
        t.state.predictedDisplayPeriod=10;
        t.state.shouldRender=render?XR_TRUE:XR_FALSE;
    }
    static void sample(Ticket& t,XrTime previous,void* user) {
        auto& rt=*static_cast<Runtime*>(user);
        assert(GetCurrentThreadId()!=rt.mainThread);
        assert(WaitForSingleObject(rt.endEntered,3000)==WAIT_OBJECT_0);
        rt.wait(t);
        if(usable(t,previous)) {
            t.target=t.state.predictedDisplayTime+2;t.origin=7;t.publishedUs=1;++rt.publications;
        }
        SetEvent(rt.sampled);
    }
    ~Runtime() { CloseHandle(endEntered); CloseHandle(sampled); }
};
int main() {
    for(int mask=0;mask<16;++mask)
        assert(gameplay(mask&1,mask&2,mask&4,mask&8)==(mask==7));
    Pipeline pipeline; Runtime rt;Ticket frame;
    assert(!pipeline.start(true,0) && !pipeline.take(frame));
    rt.wait(frame);rt.begin(frame);rt.end(false);
    assert(pipeline.open(Runtime::sample,&rt));
    assert(!pipeline.start(false,frame.state.predictedDisplayTime));
    rt.wait(frame);rt.begin(frame);
    assert(pipeline.start(true,frame.state.predictedDisplayTime));
    assert(!pipeline.start(true,frame.state.predictedDisplayTime)); // never two concurrent waits
    rt.end(true);pipeline.join();
    assert(!pipeline.start(true,20)); // allocator deferral retains the next wait
    assert(pipeline.take(frame) && !pipeline.take(frame));
    assert(rt.publications==1 && frame.state.predictedDisplayTime==30);
    assert(publicationCurrent(frame,true,true,32,7));
    assert(!publicationCurrent(frame,false,true,32,7));
    assert(!publicationCurrent(frame,true,false,32,7));
    assert(!publicationCurrent(frame,true,true,33,7));
    assert(!publicationCurrent(frame,true,true,32,8));
    rt.begin(frame);rt.render=false;
    assert(pipeline.start(true,30));rt.end(true);pipeline.join();
    assert(pipeline.take(frame) && !frame.publishedUs && !frame.state.shouldRender);
    rt.begin(frame);rt.end(false);
    assert(rt.waits==4 && rt.begins==4 && rt.ends==4 && rt.publications==1);
    rt.render=true;rt.wait(frame);rt.begin(frame);
    assert(pipeline.start(true,50));rt.end(true);pipeline.join();
    assert(failed(pipeline.pending(),XR_SUCCESS,50,250000)); // PiOpenXR-like stall
    assert(!failed(pipeline.pending(),XR_SUCCESS,50,11000));
    assert(failed(pipeline.pending(),XR_ERROR_TIME_INVALID,50,100));
    assert(failed(pipeline.pending(),XR_SUCCESS,60,100));
    assert(pipeline.suspend() && !pipeline.suspend());
    assert(!pipeline.start(true,50) && pipeline.take(frame)); // shutdown still owns one frame
    rt.begin(frame);rt.end(false);
    assert(rt.waits==rt.begins && rt.ends==rt.begins);
    TimingHealth health;Ticket slow;slow.state.predictedDisplayPeriod=10000000;slow.publishedUs=12001;
    assert(!health.observe(slow,0,10000,22000) && !health.observe(slow,0,10000,22000));
    assert(health.observe(slow,0,10000,22000));
    health={};for(int i=0;i<119;++i)assert(!health.observe(slow,0,10000,12500));
    assert(health.observe(slow,0,10000,12500));slow.publishedUs=5000;assert(!health.observe(slow,0,10000,10100));
    slow.result=XR_SUCCESS;slow.state.predictedDisplayTime=slow.waitedAfter=10;assert(badPrediction(slow));
    ++slow.state.predictedDisplayTime;assert(!badPrediction(slow));
    pipeline.reset();rt.wait(frame);rt.begin(frame);
    rt.fail=true;assert(pipeline.start(true,70));rt.end(true);pipeline.join();
    assert(pipeline.take(frame) && frame.result==XR_ERROR_RUNTIME_FAILURE && !frame.publishedUs);
    pipeline.suspend();rt.fail=false;rt.wait(frame); // first ordinary wait after a failure
    assert(frame.state.predictedDisplayTime==90 && !pipeline.start(true,90));
    pipeline.close();assert(!pipeline.start(true,90));
    std::puts("PASS Turbo: real threaded overlap, single-use timing, synchronous fallback, focus/origin, hidden frames, frame-gen exclusion, failed wait and shutdown");
}
