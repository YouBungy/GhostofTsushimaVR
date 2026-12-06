#include "../mod/src/contact_audio_output.h"
#include <audioclient.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace contact_audio_output;
static unsigned checks;
static void check(bool ok,const char *name){
    ++checks;if(!ok){std::fprintf(stderr,"FAIL %s\n",name);std::exit(1);}
}
static Snapshot sample(std::initializer_list<const wchar_t*> games){
    Snapshot snap;snap.valid=true;snap.devices={L"Desktop",L"Headset",L"Mirror"};
    snap.systemDefault=L"Desktop";
    for(const auto *g:games)snap.game.push_back(g);
    std::sort(snap.game.begin(),snap.game.end());return snap;
}
static void policy(){
    Choice c;c.inspect(sample({}),1000,false);
    check(c.work(false,false)==Work::Wait,"wait briefly for native startup");
    c.inspect(sample({L"Headset"}),1450,false);
    check(c.work(false,false)==Work::Open && c.selected==L"Headset","explicit headset overrides Windows default");
    c.inspect(sample({L"Headset"}),4100,true);
    check(c.work(true,false)==Work::Keep,"stable endpoint has no audio rebuild");
    c.inspect(sample({L"Headset",L"Desktop"}),7000,true);
    check(c.work(true,true)==Work::Keep,"let an active sound finish");
    check(c.work(true,false)==Work::Close,"remove own voice before deciding between two sessions");
    c.inspect(sample({L"Desktop"}),7300,false);
    check(c.work(false,false)==Work::Open && c.selected==L"Desktop","genuine route change follows native process");
    c.inspect(sample({L"Headset",L"Desktop"}),10000,true);
    check(c.work(true,false)==Work::Close,"new secondary gets one independent check");
    c.inspect(sample({L"Headset",L"Desktop"}),10250,false);
    check(c.selected==L"Desktop","two genuine native sinks retain the established game route");
    c.inspect(sample({L"Headset",L"Desktop"}),14000,true);
    check(c.work(true,false)==Work::Keep,"persistent multi-output is not torn down each poll");
    c.inspect(sample({L"Headset",L"Desktop"}),42000,true);
    check(c.work(true,false)==Work::Close,"periodically resolve an ambiguous native sink again");
    Choice unknown;unknown.inspect(sample({L"Headset",L"Mirror"}),1000,false);
    check(unknown.device()==nullptr && unknown.work(false,false)==Work::Open,"ambiguous first route defers to Windows");
    Choice unplugged;unplugged.inspect(sample({L"Headset"}),1000,false);
    auto onlyDefault=sample({});onlyDefault.devices={L"Desktop"};unplugged.inspect(onlyDefault,4500,true);
    check(unplugged.work(true,false)==Work::Close,"disconnected explicit endpoint released");
    unplugged.inspect(onlyDefault,4800,false);
    check(!unplugged.device() && unplugged.work(false,false)==Work::Open,"unplugged headset cannot pin dead endpoint");
    Choice absent;absent.inspect({},1000,false);absent.inspect({},5000,false);
    check(absent.work(false,false)==Work::Open && !absent.device(),"Core Audio failure allows default after startup grace");
    check(absent.work(true,false)==Work::Keep,"unavailable observer cannot repeatedly retire default voice");
}
struct SilentStream{
    ComPtr<IAudioClient> client;
    ~SilentStream(){stop();}
    void stop(){if(client){client->Stop();client.Reset();}}
    bool start(IMMDeviceEnumerator *enumerator,const std::wstring &id){
        stop();ComPtr<IMMDevice> endpoint;
        if(FAILED(enumerator->GetDevice(id.c_str(),endpoint.GetAddressOf())) ||
           FAILED(endpoint->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,
                       reinterpret_cast<void**>(client.GetAddressOf()))))return false;
        WAVEFORMATEX *fmt=nullptr;if(FAILED(client->GetMixFormat(&fmt)))return false;
        GUID session{};CoCreateGuid(&session);
        const HRESULT hr=client->Initialize(AUDCLNT_SHAREMODE_SHARED,0,1000000,0,fmt,&session);
        CoTaskMemFree(fmt);if(FAILED(hr))return false;
        ComPtr<IAudioRenderClient> renderer;UINT32 frames=0;BYTE *data=nullptr;
        return SUCCEEDED(client->GetBufferSize(&frames)) && frames &&
               SUCCEEDED(client->GetService(__uuidof(IAudioRenderClient),reinterpret_cast<void**>(renderer.GetAddressOf()))) &&
               SUCCEEDED(renderer->GetBuffer(frames,&data)) &&
               SUCCEEDED(renderer->ReleaseBuffer(frames,AUDCLNT_BUFFERFLAGS_SILENT)) &&
               SUCCEEDED(client->Start());
    }
};
static Snapshot waitUntil(const std::wstring &present,const std::wstring &absent={}){
    Snapshot current;const auto expiry=GetTickCount64()+1800;
    do{
        current=observe(GetCurrentProcessId());
        if(Snapshot::contains(current.game,present) && (absent.empty() || !Snapshot::contains(current.game,absent)))break;
        Sleep(35);
    }while(GetTickCount64()<expiry);
    return current;
}
static void live(){
    const auto hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);if(FAILED(hr)){puts("SKIP Windows Core Audio COM unavailable");return;}
    {
        ComPtr<IMMDeviceEnumerator> e;
        auto all=observe(GetCurrentProcessId());
        bool available=SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,
          __uuidof(IMMDeviceEnumerator),reinterpret_cast<void**>(e.GetAddressOf())));
        SilentStream first,second;
        if(!available || all.devices.empty()){puts("SKIP live endpoint exercise: no active render endpoint");}
        else{
            std::stable_sort(all.devices.begin(),all.devices.end(),[&](const auto&a,const auto&b){
                return (a!=all.systemDefault)>(b!=all.systemDefault);
            });
            std::wstring firstId,secondId;
            for(const auto &id:all.devices)if(first.start(e.Get(),id)){firstId=id;break;}
            if(firstId.empty())puts("SKIP live endpoint exercise: device denied a silent render stream");
            else {
                auto current=waitUntil(firstId);
                check(Snapshot::contains(current.game,firstId),"native Windows sessions identify process and endpoint");
                auto foreign=observe(0x7ffffffe);
                check(foreign.game.empty(),"unrelated PID and system audio ignored");
                // The work item observes the identical native route without using the game's worker.
                static Monitor monitor;Work work=Work::Wait;const auto timeout=GetTickCount64()+6000;
                while(GetTickCount64()<timeout && work==Work::Wait){work=monitor.poll(GetTickCount64(),false,false);if(work==Work::Wait)Sleep(20);}
                check(work==Work::Open && monitor.device() && firstId==monitor.device(),"actual async resolver chooses the explicit session");
                for(const auto &id:all.devices)if(id!=firstId && second.start(e.Get(),id)){secondId=id;break;}
                if(!secondId.empty()){
                    auto both=waitUntil(secondId);
                    check(Snapshot::contains(both.game,firstId)&&Snapshot::contains(both.game,secondId),"native mixed process endpoints observed");
                    first.stop();auto changed=waitUntil(secondId,firstId);
                    check(!Snapshot::contains(changed.game,firstId)&&Snapshot::contains(changed.game,secondId),"stopped independent session removed while target remains");
                    Choice c;c.inspect(current,1000,false);c.inspect(both,3500,true);c.inspect(changed,3800,false);
                    check(c.selected==secondId,"real endpoint switch honored on independent rescan");
                }
                std::printf("Silent Windows sessions: %zu active render endpoints; tested explicit nondefault=%d, two devices=%d\n",all.devices.size(),firstId!=all.systemDefault,!secondId.empty());
            }
        }
    }
    CoUninitialize();
}
int main(int argc,char**argv){policy();if(argc>1 && !std::strcmp(argv[1],"--live"))live();std::printf("PASS %u audio output checks\n",checks);}

