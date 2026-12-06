#pragma once
#include <windows.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// XAudio2's null device means the Windows default. The game can explicitly
// route Wwise to a different endpoint. Observe its process-local audio sessions
// instead of matching headset names or changing Windows audio preferences.
namespace contact_audio_output {
using Microsoft::WRL::ComPtr;
struct Snapshot {
    bool valid=false;
    std::wstring systemDefault;
    std::vector<std::wstring> devices,game;
    static bool contains(const std::vector<std::wstring> &list,const std::wstring &id){
        return !id.empty() && std::find(list.begin(),list.end(),id)!=list.end();
    }
};
inline std::wstring idOf(IMMDevice *device){
    LPWSTR value=nullptr;
    if(!device || FAILED(device->GetId(&value)) || !value)return {};
    std::wstring id(value);CoTaskMemFree(value);return id;
}
inline bool hasGameStream(IMMDevice *device,DWORD pid){
    ComPtr<IAudioSessionManager2> manager;
    if(FAILED(device->Activate(__uuidof(IAudioSessionManager2),CLSCTX_ALL,nullptr,
        reinterpret_cast<void**>(manager.GetAddressOf()))))return false;
    ComPtr<IAudioSessionEnumerator> sessions;
    int count=0;
    if(FAILED(manager->GetSessionEnumerator(sessions.GetAddressOf())) ||
       FAILED(sessions->GetCount(&count)))return false;
    for(int i=0;i<count;++i){
        ComPtr<IAudioSessionControl> session;ComPtr<IAudioSessionControl2> details;
        AudioSessionState state=AudioSessionStateExpired;DWORD owner=0;
        if(SUCCEEDED(sessions->GetSession(i,session.GetAddressOf())) &&
           SUCCEEDED(session->GetState(&state)) && state==AudioSessionStateActive &&
           SUCCEEDED(session.As(&details)) && details->GetProcessId(&owner)==S_OK &&
           owner==pid && details->IsSystemSoundsSession()==S_FALSE)return true;
    }
    return false;
}
inline Snapshot observe(DWORD pid){
    Snapshot out;ComPtr<IMMDeviceEnumerator> devices;
    if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,
       __uuidof(IMMDeviceEnumerator),reinterpret_cast<void**>(devices.GetAddressOf()))))return out;
    ComPtr<IMMDeviceCollection> list;UINT count=0;
    if(FAILED(devices->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,list.GetAddressOf())) ||
       FAILED(list->GetCount(&count)))return out;
    ComPtr<IMMDevice> def;
    if(SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender,eConsole,def.GetAddressOf())))
        out.systemDefault=idOf(def.Get());
    for(UINT i=0;i<count;++i){
        ComPtr<IMMDevice> item;
        if(FAILED(list->Item(i,item.GetAddressOf())))continue;
        auto id=idOf(item.Get());if(id.empty())continue;
        out.devices.push_back(id);
        if(hasGameStream(item.Get(),pid))out.game.push_back(std::move(id));
    }
    std::sort(out.game.begin(),out.game.end());
    out.valid=true;return out;
}

enum class Work { Wait, Open, Keep, Close };
struct Choice {
    bool ready=false,clean=true;
    std::wstring selected,deviceAtOpen;
    std::vector<std::wstring> confirmedMultiple;
    uint64_t started=0,nextClean=0;
    void inspect(const Snapshot &s,uint64_t now,bool open){
        if(!started)started=now;
        if(!s.valid){if(!open && now-started>=3000){clean=false;ready=true;}return;}
        if(open){
            // Our own audio can make the old endpoint look active after Wwise
            // moves. Never decide between two sessions while our voice exists.
            const bool unplugged=!deviceAtOpen.empty() && !Snapshot::contains(s.devices,deviceAtOpen);
            const bool other=std::any_of(s.game.begin(),s.game.end(),
                [&](const std::wstring &id){return id!=deviceAtOpen;});
            if(unplugged || (other && (s.game!=confirmedMultiple || now>=nextClean))){
                clean=true;ready=false;
            }
            return;
        }
        clean=false;
        if(s.game.size()==1){
            selected=s.game.front();ready=true;
        }else if(s.game.size()>1){
            // If Wwise really uses two outputs, keep the last independently
            // observed route. At startup use Windows' policy when ambiguous.
            if(!Snapshot::contains(s.game,selected))selected.clear();
            ready=true;
        }else if(now-started>=3000){
            if(!Snapshot::contains(s.devices,selected))selected.clear();
            ready=true;
        }
        confirmedMultiple=s.game;nextClean=now+30000;
        deviceAtOpen=selected.empty()?s.systemDefault:selected;
    }
    const wchar_t *device() const{return selected.empty()?nullptr:selected.c_str();}
    Work work(bool open,bool playing)const{
        if(open)return clean && !playing?Work::Close:Work::Keep;
        return ready?Work::Open:Work::Wait;
    }
};
// Call from the existing collision worker, never a render or game tick. All
// MMDevice/COM calls take place on a separate Windows work item. At most one
// can exist and stale samples taken before the private voice closed are ignored.
class Monitor {
    SRWLOCK lock=SRWLOCK_INIT;
    Snapshot posted;unsigned jobGeneration=0,postedGeneration=0,generation=1;
    std::atomic<bool> busy{false},hasPost{false};
    uint64_t due=0;
    Choice choice;
    HMODULE lifetime=nullptr;
    static void CALLBACK scan(PTP_CALLBACK_INSTANCE instance,void *arg){
        auto *m=static_cast<Monitor*>(arg);const unsigned tag=m->jobGeneration;
        const HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        Snapshot s;if(SUCCEEDED(hr))s=observe(GetCurrentProcessId());
        if(SUCCEEDED(hr))CoUninitialize();
        if(m->lifetime)FreeLibraryWhenCallbackReturns(instance,m->lifetime);
        AcquireSRWLockExclusive(&m->lock);
        m->posted=std::move(s);m->postedGeneration=tag;m->hasPost.store(true,std::memory_order_release);
        ReleaseSRWLockExclusive(&m->lock);m->busy.store(false,std::memory_order_release);
    }
    bool schedule(){
        bool available=false;
        if(!busy.compare_exchange_strong(available,true,std::memory_order_acq_rel))return true;
        jobGeneration=generation;lifetime=nullptr;
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
              reinterpret_cast<LPCWSTR>(&scan),&lifetime) ||
           !TrySubmitThreadpoolCallback(scan,this,nullptr)){
            if(lifetime)FreeLibrary(lifetime);
            busy.store(false,std::memory_order_release);return false;
        }
        return true;
    }
public:
    const wchar_t* device()const{return choice.device();}
    Work poll(uint64_t now,bool open,bool playing){
        if(!choice.started)choice.started=now;
        if(hasPost.load(std::memory_order_acquire) && TryAcquireSRWLockExclusive(&lock)){
            const unsigned tag=postedGeneration;Snapshot result=std::move(posted);
            hasPost.store(false,std::memory_order_release);ReleaseSRWLockExclusive(&lock);
            if(tag==generation)choice.inspect(result,now,open);
        }
        Work work=choice.work(open,playing);
        if(work==Work::Close){
            ++generation;due=now+250;choice.clean=true;choice.ready=false;
            return work;
        }
        if(now>=due && !busy.load(std::memory_order_acquire)){
            due=now+(open?2500:600);
            if(!schedule())choice.inspect({},now,open);
        }
        return work;
    }
};
}

