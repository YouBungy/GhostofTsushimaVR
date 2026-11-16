#include <windows.h>
#include <cstdio>
int main() {
    LARGE_INTEGER f{},start{},now{}; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&start);
    auto last=GetTickCount64(); long long prior=start.QuadPart; int zero=0, count=0; unsigned long long largest=0;
    for(int i=1;i<=90;i++) {
        const auto target=start.QuadPart+f.QuadPart*i/90;
        do { YieldProcessor(); QueryPerformanceCounter(&now); } while(now.QuadPart<target);
        const auto tick=GetTickCount64(),delta=tick-last; last=tick;
        if(!delta)zero++; if(delta>largest)largest=delta;
        if(now.QuadPart>prior)count++; prior=now.QuadPart;
    }
    std::printf("90 Hz clock probe: coarse zero steps %d/90, largest %llu ms; QPC positive steps %d/90\n",zero,largest,count);
}
