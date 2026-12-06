#include <windows.h>
#include <cassert>
#include <cstdio>
#include "../mod/src/swapchain_queue.h"
#include "../mod/src/gpu_fault.h"
struct State {CRITICAL_SECTION cs;HANDLE ready,done;};
static DWORD WINAPI competing(void* arg){auto& s=*static_cast<State*>(arg);SetEvent(s.ready);
    swapchain_queue::PresentScope scope(s.cs,true);SetEvent(s.done);return 0;}
int main(){
    for(UINT interval=0;interval<=4;++interval) {
        assert(swapchain_queue::presentInterval(interval,0,true,true)==0);
        assert(swapchain_queue::presentInterval(interval,DXGI_PRESENT_ALLOW_TEARING,true,true)==0);
        assert(swapchain_queue::presentInterval(interval,DXGI_PRESENT_TEST,true,true)==interval);
        assert(swapchain_queue::presentInterval(interval,0,false,true)==interval);
        assert(swapchain_queue::presentInterval(interval,0,true,false)==interval);
    }
    State s{};InitializeCriticalSection(&s.cs);
    s.ready=CreateEventW(nullptr,TRUE,FALSE,nullptr);s.done=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    HANDLE worker=nullptr;
    {swapchain_queue::PresentScope outer(s.cs,true);
        {swapchain_queue::PresentScope nested(s.cs,true);} // Present -> Present1 recursion.
        worker=CreateThread(nullptr,0,competing,&s,0,nullptr);assert(worker);
        assert(WaitForSingleObject(s.ready,2000)==WAIT_OBJECT_0);
        assert(WaitForSingleObject(s.done,30)==WAIT_TIMEOUT); // Cannot rotate mid-copy.
    }
    assert(WaitForSingleObject(s.done,2000)==WAIT_OBJECT_0);
    assert(WaitForSingleObject(worker,2000)==WAIT_OBJECT_0);
    CloseHandle(worker);CloseHandle(s.ready);CloseHandle(s.done);DeleteCriticalSection(&s.cs);
    assert(!gpu_fault::previousFailed(nullptr));assert(!gpu_fault::previousFailed("ordinary clean launch"));
    assert(!gpu_fault::previousFailed("GPU FAULT CAPTURE: previous access-denied crash"));
    assert(gpu_fault::previousFailed("[123] D3D12 DEVICE REMOVED: reason 0x887a002b\r\n"));
    assert(gpu_fault::previousFailed("GPU FAULT: reason=0x887a002b at=native Present"));
    puts("PASS: VR desktop VSync off, flat/unrelated/probe intervals preserved, competing presenter excluded, recursive Present1 accepted, previous-fault capture gate");
}
