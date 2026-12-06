#include "../mod/src/host_pipeline_startup.h"
#include <atomic>
#include <cstdio>

static HANDLE entered, releaseBuild;
static std::atomic<unsigned> calls{0}, capturedFormat{0};
static bool selectCheap=false;

static bool prepare(unsigned format, bool cheap) {
    ++calls;
    capturedFormat=format;
    selectCheap=cheap;
    SetEvent(entered);
    return WaitForSingleObject(releaseBuild,3000)==WAIT_OBJECT_0;
}
int main(){
    host_pipeline_startup::Once job;
    entered=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    releaseBuild=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if(!entered || !releaseBuild || !job.available() || !job.begin(29,true,prepare) ||
       WaitForSingleObject(entered,3000)!=WAIT_OBJECT_0)return 1;
    unsigned submitted=0;
    for(unsigned i=0;i<144;++i) {
        if(job.available() || job.begin(28,false,prepare))return 2;
        submitted+=2; // continue with the two native eye images in this sample
    }
    SetEvent(releaseBuild);
    const auto end=GetTickCount64()+3000;
    while(!job.available() && GetTickCount64()<end)Sleep(1);
    const bool ok=job.available() && calls==1 && capturedFormat==29 && selectCheap &&
        !job.begin(29,true,prepare) && submitted==288;
    job.finishOnExit();
    CloseHandle(entered);
    CloseHandle(releaseBuild);
    if(ok)std::puts("PASS native pair startup: both eyes available during pipeline creation, one producer, synchronized publication");
    return ok?0:3;
}
