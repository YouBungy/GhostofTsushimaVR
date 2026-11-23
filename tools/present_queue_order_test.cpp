#include "../mod/src/swapchain_queue.h"
#include <cstdio>
#include <cstdlib>
static void check(bool ok,const char* what){if(!ok){std::printf("FAIL %s\n",what);std::exit(1);}}
#define HR(x) check(SUCCEEDED(x),#x)
int main(){
    ID3D12Device* device=nullptr;HR(D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&device)));
    D3D12_COMMAND_QUEUE_DESC desc{};ID3D12CommandQueue *game=nullptr,*present=nullptr;
    HR(device->CreateCommandQueue(&desc,IID_PPV_ARGS(&game)));HR(device->CreateCommandQueue(&desc,IID_PPV_ARGS(&present)));
    ID3D12Fence *gameGate=nullptr,*presentGate=nullptr,*published=nullptr,*consumed=nullptr;
    HR(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&gameGate)));
    HR(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&presentGate)));
    HR(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&published)));
    HR(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&consumed)));
    swapchain_queue::ProducerOrder order;check(order.configure(game,device),"same-device producer");
    HR(game->Wait(gameGate,1));HR(order.before(present));HR(present->Wait(presentGate,1));
    HR(present->Signal(published,1));HR(order.after(present,published,1));HR(game->Signal(consumed,1));
    HANDLE first=CreateEventW(nullptr,FALSE,FALSE,nullptr),second=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    check(first&&second,"events");HR(published->SetEventOnCompletion(1,first));HR(consumed->SetEventOnCompletion(1,second));
    // Releasing the present gate alone cannot bypass pending game writes.
    HR(presentGate->Signal(1));check(WaitForSingleObject(first,100)==WAIT_TIMEOUT,"capture waits for game");
    HR(gameGate->Signal(1));check(WaitForSingleObject(second,3000)==WAIT_OBJECT_0,"first handover completes");
    HR(order.before(present));HR(present->Wait(presentGate,2));HR(present->Signal(published,2));
    HR(order.after(present,published,2));HR(game->Signal(consumed,2));HR(consumed->SetEventOnCompletion(2,second));
    check(WaitForSingleObject(second,100)==WAIT_TIMEOUT,"game reuse waits for capture");
    HR(presentGate->Signal(2));check(WaitForSingleObject(second,3000)==WAIT_OBJECT_0,"reverse handover completes");
    HR(order.before(game));HR(order.after(game,published,2));check(SUCCEEDED(device->GetDeviceRemovedReason()),"device healthy");
    order.clear();CloseHandle(first);CloseHandle(second);
    consumed->Release();published->Release();presentGate->Release();gameGate->Release();present->Release();game->Release();device->Release();
    puts("PASS game-to-present readiness, present-to-game reuse, same-queue fast path (real D3D12 queues)");return 0;
}
