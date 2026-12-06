#pragma once
#include <windows.h>
#include <xaudio2.h>
#include <atomic>
#include <array>
#include <cstdint>
#include <cstring>
#include "contact_feedback.h"
#include "contact_audio_output.h"
#include "scabbard_contact_id.h"

// Pose and geometry workers only signal events. The audio worker owns the
// endpoint, resources and voices, including slow driver startup.
namespace contact_sound {
struct Wave { const BYTE *samples=nullptr; UINT32 bytes=0; };
inline bool readWave(const BYTE *p, size_t n, Wave &out) {
    out={};
    if (!p || n<12 || memcmp(p,"RIFF",4) || memcmp(p+8,"WAVE",4)) return false;
    const auto word=[](const BYTE *at){uint16_t v;memcpy(&v,at,2);return v;};
    const auto dword=[](const BYTE *at){uint32_t v;memcpy(&v,at,4);return v;};
    const size_t size=dword(p+4);
    if (size!=n-8) return false;
    bool pcm=false;
    for(size_t pos=12;pos+8<=n;){
        const auto *chunk=p+pos;
        const size_t bytes=dword(chunk+4);pos+=8;
        if(bytes>n-pos)return false;
        if(!memcmp(chunk,"fmt ",4)&&bytes>=16)
            pcm=word(p+pos)==1 && word(p+pos+2)==1 && dword(p+pos+4)==24000 &&
                dword(p+pos+8)==48000 && word(p+pos+12)==2 && word(p+pos+14)==16;
        if(!memcmp(chunk,"data",4)&&pcm && bytes && bytes%2==0){
            out={p+pos,UINT32(bytes)};return true;
        }
        pos+=bytes+(bytes&1);
    }
    return false;
}
using Point=contact_feedback::Vec3;
using Listener=bool(*)(float *,float &);
static Listener listener=nullptr;
// Game listener rows are forward, left and up. Windows HRTF uses right, up,
// backwards. Collision points are in metres and listener positions in game units.
inline bool relative(Point world,const float *head,float units,Point &local){
    if(!head||!contact_feedback::finite(world)||!std::isfinite(units)||units<=0)return false;
    const Point delta{world.x-head[12]/units,world.y-head[13]/units,world.z-head[14]/units};
    const auto axis=[&](unsigned i){return delta.x*head[i]+delta.y*head[i+1]+delta.z*head[i+2];};
    local={-axis(4),axis(8),-axis(0)};
    return contact_feedback::finite(local);
}
// Public ABI of the Windows HRTF position interface. llvm-mingw ships XAudio2
// but not hrtfapoapi.h. The trailing methods aren't called through this view.
struct HrtfPositionControl : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE SetSourcePosition(const Point*)=0;
};
static constexpr GUID hrtfId={0x15b3cd66,0xe9de,0x4464,{0xb6,0xe6,0x2b,0xc3,0xcf,0x63,0xd4,0x55}};
struct HrtfInit {const void *distanceDecay,*directivity;};
struct Queued { contact_material::Kind material=contact_material::Kind::None; bool hand=false; float gain=0; uint64_t time=0; Point position{}; bool scabbard=false; };
static SRWLOCK lock=SRWLOCK_INIT;
// Reserve one entry per hand; the two remaining entries are shared. The
// four queued onsets fit the four source voices without allocating on a pose job.
static std::array<Queued,4> pending{};
inline bool timely(const Queued &q,uint64_t now){
    return q.gain>0 && now>=q.time && now-q.time<=70;
}
inline bool enqueue(int side,const Queued &hit){
    Queued *weakest=&pending[side];
    for(unsigned i:{unsigned(side),2u,3u}){
        auto &slot=pending[i];
        if(!slot.gain || (hit.time>=slot.time && hit.time-slot.time>70)){slot=hit;return true;}
        if(slot.gain<weakest->gain)weakest=&slot;
    }
    if(weakest->gain>=hit.gain)return false;
    *weakest=hit;return true;
}
struct BladeImpact { uint64_t surface=0,time=0; Point position{}; };
static std::array<BladeImpact,4> lastBlade{};
struct PairImpact {uint64_t pair=0,time=0;int side=0;Point position{};};
static PairImpact lastPair[2]; // Independent hand-on-casing and steel-on-casing episodes.
inline bool sameBladeImpact(const BladeImpact &last,const contact_feedback::ImpactSound &hit,uint64_t now){
    if (hit.hand || hit.scabbard || last.surface!=hit.surface || now<last.time || now-last.time>16) return false;
    const float x=last.position.x-hit.position.x,y=last.position.y-hit.position.y,z=last.position.z-hit.position.z;
    return x*x+y*y+z*z<=.005f*.005f;
}
static std::atomic<HANDLE> wake{nullptr};
using contact_material::bladeVolume;
static void publish(int side,const contact_feedback::ImpactSound &hit,uint64_t now){
    const HANDLE signal=wake.load(std::memory_order_acquire);
    if (!signal || side<0 || side>1 || !hit.surface || hit.material==contact_material::Kind::None) return;
    const float gain=contact_material::audibleGain(hit.speed,hit.hand)*(hit.scabbard?.8f:1.f);
    if (gain<=.001f || !contact_feedback::finite(hit.position) || !TryAcquireSRWLockExclusive(&lock)) return;
    // A two-handed grip can report the same physical blade contact to both motors.
    const uint64_t pair=scabbard_pair::acousticPair(side,hit.surface,hit.hand,hit.scabbard);
    auto &other=lastPair[hit.hand?1:0];
    const float dx=hit.position.x-other.position.x,dy=hit.position.y-other.position.y,dz=hit.position.z-other.position.z;
    const uint64_t apart=now>=other.time?now-other.time:other.time-now;
    const bool paired=pair && other.pair==pair && other.side!=side && apart<=24 &&
        dx*dx+dy*dy+dz*dz<=.04f*.04f;
    const bool duplicate=paired || (!hit.hand && std::any_of(lastBlade.begin(),lastBlade.end(),
        [&](const BladeImpact &prior){return sameBladeImpact(prior,hit,now);}));
    const bool queued=!duplicate && enqueue(side,{hit.material,hit.hand,gain,now,hit.position,hit.scabbard});
    if(queued && pair)other={pair,now,side,hit.position};
    else if(paired)other={};
    if(queued && !hit.hand && !hit.scabbard){
        std::move_backward(lastBlade.begin(),lastBlade.end()-1,lastBlade.end());
        lastBlade.front()={hit.surface,now,hit.position};
    }
    ReleaseSRWLockExclusive(&lock);
    if(queued)SetEvent(signal);
}
struct Player {
    HMODULE library=nullptr,spatialLibrary=nullptr;
    using CreateApo=HRESULT (WINAPI *)(const HrtfInit*,IUnknown**);
    struct Voice {IXAudio2SourceVoice *source=nullptr;IXAudio2SubmixVoice *bus=nullptr;
        HrtfPositionControl *position=nullptr;Point at{};uint64_t until=0;float gain=0;};
    IXAudio2 *engine=nullptr;
    IXAudio2MasteringVoice *mix=nullptr;
    Voice voices[4]{};
    bool active=false;
    Wave clips[contact_material::sampleCount]{};
    unsigned variant[2][contact_material::materialCount]{};
    uint64_t retry=0;
    bool com=false;
    void close(){
        for(auto &v:voices){
            if(v.source)v.source->DestroyVoice();
            if(v.bus)v.bus->DestroyVoice();
            if(v.position)v.position->Release();
            v={};
        }
        active=false;
        if(mix){mix->DestroyVoice();mix=nullptr;}
        if(engine){engine->Release();engine=nullptr;}
        if(spatialLibrary){FreeLibrary(spatialLibrary);spatialLibrary=nullptr;}
        if(library){FreeLibrary(library);library=nullptr;}
        if(com){CoUninitialize();com=false;}
    }
    bool attachSpatial(Voice &v,CreateApo create){
        if(!create)return false;
        HrtfInit init{};IUnknown *apo=nullptr;
        if(FAILED(create(&init,&apo))||!apo)return false;
        const auto query=apo->QueryInterface(hrtfId,reinterpret_cast<void**>(&v.position));
        XAUDIO2_EFFECT_DESCRIPTOR effect{apo,TRUE,2};
        XAUDIO2_EFFECT_CHAIN effects{1,&effect};
        const bool ok=SUCCEEDED(query)&&SUCCEEDED(engine->CreateSubmixVoice(&v.bus,1,48000,0,0,nullptr,&effects));
        apo->Release();
        if(!ok){if(v.position)v.position->Release();v.position=nullptr;return false;}
        XAUDIO2_SEND_DESCRIPTOR send{0,v.bus};XAUDIO2_VOICE_SENDS sends{1,&send};
        if(SUCCEEDED(v.source->SetOutputVoices(&sends)))return true;
        v.position->Release();v.position=nullptr;v.bus->DestroyVoice();v.bus=nullptr;return false;
    }
    bool initialize(HMODULE module,const wchar_t *device=nullptr){
        const HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        com=SUCCEEDED(hr);
        if(FAILED(hr)&&hr!=RPC_E_CHANGED_MODE)return false;
        library=LoadLibraryExW(L"xaudio2_9.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!library)return false;
        auto create=reinterpret_cast<decltype(&XAudio2Create)>(GetProcAddress(library,"XAudio2Create"));
        // The headphone spatializer processes 1024-frame blocks at 48 kHz.
        if(!create || FAILED(create(&engine,0x8000u,XAUDIO2_DEFAULT_PROCESSOR)) ||
           FAILED(engine->CreateMasteringVoice(&mix,2,48000,0,device,nullptr,AudioCategory_GameEffects)))return false;
        spatialLibrary=LoadLibraryExW(L"HrtfApo.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        const auto createApo=spatialLibrary?reinterpret_cast<CreateApo>(GetProcAddress(spatialLibrary,"CreateHrtfApo")):nullptr;
        WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=1;format.nSamplesPerSec=24000;
        format.wBitsPerSample=16;format.nBlockAlign=2;format.nAvgBytesPerSec=48000;
        for(auto &voice:voices){
            if(FAILED(engine->CreateSourceVoice(&voice.source,&format,0,1,nullptr,nullptr,nullptr))||FAILED(voice.source->Start()))return false;
            attachSpatial(voice,createApo);
        }
        for(unsigned i=0;i<contact_material::sampleCount;++i){
            HRSRC resource=FindResourceW(module,MAKEINTRESOURCEW(251+i),MAKEINTRESOURCEW(10));
            if(!resource)return false;
            auto data=LoadResource(module,resource);
            if(!data||!readWave(static_cast<const BYTE*>(LockResource(data)),SizeofResource(module,resource),clips[i]))return false;
        }
        return true;
    }
    bool locate(Voice &v,const float *head,float units){
        Point at;if(!relative(v.at,head,units,at))return false;
        if(v.position)return SUCCEEDED(v.position->SetSourcePosition(&at)) && SUCCEEDED(v.source->SetVolume(v.gain));
        // Systems without the headphone spatializer retain stereo direction and distance.
        const float distance=std::sqrt(at.x*at.x+at.y*at.y+at.z*at.z);
        const float pan=std::clamp(at.x/std::max(distance,.05f),-1.f,1.f);
        const float pair[]{std::sqrt(.5f*(1-pan)),std::sqrt(.5f*(1+pan))};
        return SUCCEEDED(v.source->SetOutputMatrix(mix,1,2,pair)) &&
               SUCCEEDED(v.source->SetVolume(v.gain/std::max(1.f,distance)));
    }
    void play(const Queued &q,const float *head,float units){
        const unsigned material=unsigned(q.material);
        if(!material || material>contact_material::materialCount)return;
        unsigned &next=variant[q.hand?0:1][material-1];
        const auto &clip=clips[contact_material::sampleIndex(q.material,q.hand,next,q.scabbard)];
        for(auto &voice:voices){
            XAUDIO2_VOICE_STATE state{};voice.source->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if(state.BuffersQueued)continue;
            XAUDIO2_BUFFER buf{};buf.Flags=XAUDIO2_END_OF_STREAM;buf.AudioBytes=clip.bytes;buf.pAudioData=clip.samples;
            voice.at=q.position;voice.gain=q.gain;
            if(!locate(voice,head,units))return;
            if(!active && FAILED(engine->StartEngine()))return;
            active=true;
            if(SUCCEEDED(voice.source->SubmitSourceBuffer(&buf))){
                voice.until=q.time+clip.bytes/48+55;++next;
            }
            return;
        }
    }
};
static Player player;
static contact_audio_output::Monitor output;
static std::atomic<bool> primed{false},stopping{false};
static void warm(HMODULE module,uint64_t now){
    using contact_audio_output::Work;
    const Work next=output.poll(now,player.engine!=nullptr,player.active);
    if (next==Work::Close) { player.close(); return; }
    if (next!=Work::Open || now<player.retry) return;
    if (!player.initialize(module,output.device())) { player.close(); player.retry=now+10000; return; }
    player.engine->StopEngine();
}
static void service(uint64_t now){
    decltype(pending) events{};
    AcquireSRWLockExclusive(&lock);
    events=pending;pending={};
    ReleaseSRWLockExclusive(&lock);
    // Give a louder accepted impact the first available source voice.
    std::sort(events.begin(),events.end(),[](const Queued &a,const Queued &b){
        return a.gain==b.gain?a.time<b.time:a.gain>b.gain;
    });
    if(!events.front().gain&&!player.active)return;
    float head[16]{},units=0;
    const bool haveHead=listener && listener(head,units);
    bool playing=false;
    if(player.active){
        for(auto &v:player.voices)if(v.until>now){
            playing=true;
            if(haveHead)player.locate(v,head,units);
            else v.source->SetVolume(0);
        }
        if(!playing){player.engine->StopEngine();player.active=false;}
    }
    if(!haveHead)return;
    for(auto &e:events){
        if(!timely(e,now) || now<player.retry)continue;
        if(!player.engine)return;
        // Device creation can be slow on first use. Discard an expired hit.
        if(GetTickCount64()-e.time<=70)player.play(e,head,units);
    }
}
// No audio device calls run on the collision geometry worker. While a clip is
// ringing, update its bearing as the head turns. On idle, only catch changes to
// the game's audio endpoint. No periodic wakeup is needed before the first geometry.
static DWORD WINAPI run(void *context){
    auto module=static_cast<HMODULE>(context);
    const HANDLE event=wake.load(std::memory_order_acquire);
    while (!stopping.load(std::memory_order_acquire)) {
        const DWORD interval=!primed.load(std::memory_order_acquire)?INFINITE:
                             (player.active?16u:(player.engine?2500u:250u));
        const DWORD result=WaitForSingleObject(event,interval);
        if (result==WAIT_FAILED || stopping.load(std::memory_order_acquire)) break;
        const uint64_t now=GetTickCount64();
        if (primed.load(std::memory_order_acquire)) warm(module,now);
        service(now);
    }
    player.close();
    return 0;
}
static void start(HMODULE module){
    if (!module || wake.load(std::memory_order_acquire)) return;
    HANDLE event=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    if (!event) return;
    wake.store(event,std::memory_order_release);
    HANDLE thread=CreateThread(nullptr,0,run,module,0,nullptr);
    if (thread) CloseHandle(thread);
    else { wake.store(nullptr,std::memory_order_release); CloseHandle(event); }
}
static void geometryReady(){
    const HANDLE event=wake.load(std::memory_order_acquire);
    if (event && !primed.exchange(true,std::memory_order_acq_rel)) SetEvent(event);
}
static void stop(){
    stopping.store(true,std::memory_order_release);
    const HANDLE event=wake.load(std::memory_order_acquire);
    if (event) SetEvent(event);
}
}
