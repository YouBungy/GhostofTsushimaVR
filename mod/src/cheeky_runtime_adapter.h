// Cheeky's public runtime ABI v1. GoTVR already owns graphics discovery: use
// the real game device/queue instead of the standalone host's dummy devices.
#pragma once
#include <windows.h>
#include <cstdint>
#include <cstddef>
namespace cheeky_runtime {
struct Start {
    uint32_t size=sizeof(Start), abi=1;
    const wchar_t* config_directory=nullptr;
    uint32_t renderer=1; // D3D12; null graphics intentionally pause processing.
    void* device=nullptr;
    void* queue=nullptr;
    uint64_t* attachment=nullptr;
    uint32_t host=1; // standalone settings/log identity, not UEVR's FG backend.
};
static_assert(sizeof(Start)==56 && offsetof(Start,device)==24 && offsetof(Start,attachment)==40,
              "Cheeky runtime ABI v1 (x64)");
struct Adapter {
    using StartFn=bool (*)(const Start*);
    using TickFn=void (*)(uint64_t,uint32_t,void*,void*);
    using CommandFn=bool (*)(uint64_t,const char*);
    using SnapshotFn=bool (*)(char*,uint32_t);
    using DetachFn=void (*)(uint64_t);
    uint64_t attachment=0;
    TickFn tick=nullptr;
    CommandFn command=nullptr;
    SnapshotFn snapshot=nullptr;
    DetachFn detach=nullptr;
    bool start(HMODULE runtime,const wchar_t* directory) {
        if(attachment || !runtime || !directory || !*directory)return false;
        auto begin=(StartFn)GetProcAddress(runtime,"CheekyRuntime_Start");
        tick=(TickFn)GetProcAddress(runtime,"CheekyRuntime_Tick");
        command=(CommandFn)GetProcAddress(runtime,"CheekyRuntime_Command");
        snapshot=(SnapshotFn)GetProcAddress(runtime,"CheekyRuntime_Snapshot");
        detach=(DetachFn)GetProcAddress(runtime,"CheekyRuntime_Detach");
        if(!begin || !tick || !command || !snapshot || !detach)return false;
        Start input;input.config_directory=directory;input.attachment=&attachment;
        if(!begin(&input) || !attachment){attachment=0;return false;}
        return true;
    }
    bool send(const char* text) const {return attachment && command && command(attachment,text);}
    bool state(char* out,uint32_t bytes) const {return attachment && snapshot && snapshot(out,bytes);}
    // Caller owns both COM references throughout this frame callback. No
    // polling, independent device, swapchain, or overlay command list is made.
    void frame(void* device,void* queue) const {
        if(attachment && tick)tick(attachment,1,device && queue ? device : nullptr,device && queue ? queue : nullptr);
    }
    void stop() {if(attachment && detach)detach(attachment);attachment=0;}
};
}
