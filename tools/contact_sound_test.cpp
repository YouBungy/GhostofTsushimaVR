#define WIN32_LEAN_AND_MEAN
#include "../mod/src/contact_sound.h"
#include <xapo.h>
#include <cassert>
#include <cstdio>
#include <array>
using contact_feedback::BatchGate;
using contact_feedback::Contact;
using contact_feedback::ImpactSound;
using contact_material::Kind;
using contact_sound::Point;

static bool closeEnough(float a, float b) { return std::fabs(a-b)<.0001f; }
static void physicalAudio() {
    BatchGate gate;
    auto hit=Contact{};
    hit.surface=42;
    hit.normal={0,0,1};
    hit.velocity={5,0,-1.2f};
    hit.surfaceVelocity={5,0,-.4f};
    hit.position={9,-3,.52f};
    hit.sound=Kind::Wood;
    ImpactSound sound{};
    auto tick=[&](uint64_t ms,const Contact *contact,unsigned count){
        return gate.stepAt(ms*1000000,1,true,true,contact,count,1.f,&sound);
    };
    tick(1000,nullptr,0);
    assert(tick(1012,&hit,1).milliseconds && sound.surface==42 && closeEnough(sound.speed,.8f));
    assert(sound.material==Kind::Wood && closeEnough(sound.position.z,.52f));
    assert(!tick(1012,&hit,1).milliseconds && !sound.surface);
    for (unsigned n=1;n<8;++n) { tick(1012+n*6,&hit,1); assert(!sound.surface); }
    Contact next=hit;
    next.surface=53;next.sound=Kind::Metal;next.handImpact=true;
    assert(!tick(1062,&next,1).milliseconds && sound.surface==53 && sound.hand);
    next.surface=54;next.velocity={3,0,-.4f}; // relative motion is tangential
    tick(1068,&next,1); assert(!sound.surface);
    next.surface=55;next.velocity={2,0,.7f};
    tick(1074,&next,1); assert(!sound.surface);
    tick(2000,nullptr,0);
    hit.motionKnown=false;hit.awaitingSecondSample=true;
    tick(2012,&hit,1);assert(!sound.surface);
    hit.motionKnown=true;hit.awaitingSecondSample=false;
    hit.velocity={};hit.position={10,2,3};
    tick(2024,&hit,1);
    assert(sound.surface==42 && closeEnough(sound.speed,.8f));
    assert(closeEnough(sound.position.x,9) && closeEnough(sound.position.y,-3) && closeEnough(sound.position.z,.52f));
    float lastBlade=0, lastPalm=0;
    for(float speed : {.5f,1.f,2.f,3.f,6.f,10.f,12.f,16.f}){
        const float blade=contact_material::impactGain(speed,false,1.f);
        const float palm=contact_material::impactGain(speed,true,1.f);
        assert(blade>lastBlade && blade<=1.f && palm>0 && palm<blade);
        assert(speed>12.f ? palm==lastPalm : palm>lastPalm);
        lastBlade=blade;lastPalm=palm;
    }
    assert(contact_material::impactGain(8.f,false,1.f)>2.f*contact_material::impactGain(3.f,false,1.f));
    assert(!contact_material::impactGain(.1f,true,1.f) && !contact_material::impactGain(2.f,false,0.f));
    assert(contact_material::fromNative(5,false)==Kind::Wood && contact_material::fromNative(7,false)==Kind::Wood);
    assert(contact_material::fromNative(3,false)==Kind::Metal && contact_material::fromNative(9,false)==Kind::Ground);
    assert(contact_material::fromNative(-1,false)==Kind::Generic && contact_material::fromNative(-1,true)==Kind::Ground);
    assert(contact_material::fromNative(6,false)==Kind::None);
    for(int native : {2,12,23}) assert(contact_material::fromNative(native,false)==Kind::Stone);
    bool occupied[contact_material::sampleCount]{};
    for(unsigned m=1;m<=contact_material::materialCount;++m) {
        for(bool hand : {false,true}) for(unsigned variant : {0u,1u}) {
            const auto index=contact_material::sampleIndex(Kind(m),hand,variant);
            assert(index<contact_material::sampleCount && !occupied[index]);
            occupied[index]=true;
        }
    }
    for(unsigned m=1;m<=contact_material::materialCount;++m)for(unsigned v:{0u,1u}){
        const auto i=contact_material::sampleIndex(Kind(m),false,v,true);
        assert(i<contact_material::sampleCount&&!occupied[i]);occupied[i]=true;
    }
    for(bool sample : occupied) assert(sample);
    assert(contact_material::sampleIndex(Kind::None,true,0)==contact_material::sampleCount);
    assert(closeEnough(contact_material::impactGain(8,false,.33f),.33f*contact_material::impactGain(8,false,1.f)));
    assert(contact_material::impactGain(20,false,.33f)==.33f);

    HANDLE ready=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    assert(ready);contact_sound::wake.store(ready);
    contact_sound::publish(0,sound,2100);
    contact_sound::publish(1,sound,2100);
    assert(contact_sound::pending[0].gain>0 && contact_sound::pending[1].gain==0);
    sound.hand=true;contact_sound::publish(1,sound,2100);
    assert(contact_sound::pending[1].gain>0 && contact_sound::pending[1].gain<contact_sound::pending[0].gain);
    // One moving hand can strike two objects in a worker interval. Each distinct
    // onset keeps the material and world position measured for that object.
    auto empty=[](){contact_sound::pending={};contact_sound::lastBlade={};};
    auto voices=[](){unsigned n=0;for(const auto &q:contact_sound::pending)n+=q.gain>0;return n;};
    for(bool handContact:{false,true})for(bool reverse:{false,true}){
        empty();const auto id=scabbard_pair::casingId(58);
        ImpactSound right{id+5,Kind::Wood,handContact,3.2f,{1,2,3},false};
        ImpactSound left{id+(handContact?130u:38u),handContact?Kind::Wood:Kind::Metal,handContact,3.1f,{1.008f,2,3},!handContact};
        contact_sound::publish(reverse?1:0,reverse?right:left,2800);
        contact_sound::publish(reverse?0:1,reverse?left:right,reverse?2792:2814);
        assert(voices()==1);
        contact_sound::publish(1,right,2840);assert(voices()==2);
        left.position.x+=.18f;contact_sound::publish(0,left,2844);assert(voices()==3);
    }
    contact_sound::lastPair[0]=contact_sound::lastPair[1]={};
    Contact blade{},palm{};
    blade.surface=77;blade.normal={1,0,0};blade.velocity={-8,0,0};blade.sound=Kind::Wood;blade.position={1,-1,0};
    palm=blade;palm.surface=82;palm.sound=Kind::Metal;palm.velocity={-3,0,0};palm.handImpact=true;palm.position={1,1,0};
    for(float level:{0.f,.10f,1.f})for(bool reverse:{false,true}){
        empty();contact_sound::bladeVolume.store(level);BatchGate mixed;ImpactSound first{},second{};
        mixed.stepAt(3000000000ull,2,true,true,nullptr,0,1.f,&first,&second);
        Contact points[]{reverse?palm:blade,reverse?blade:palm};
        const auto motor=mixed.stepAt(3011000000ull,2,true,true,points,2,1.f,&first,&second);
        assert(motor.amplitude==contact_feedback::impact(8.f).amplitude);
        if(level==1)assert(first.surface==77&&second.surface==82);
        else assert(first.surface==82 && second.surface==(level==0?0u:77u));
        for(const auto &s:{first,second})if(s.surface)contact_sound::publish(1,s,3011);
        assert(voices()==(level==0?1u:2u));bool handHeard=false,bladeHeard=false;
        for(const auto &q:contact_sound::pending)if(q.gain){
            if(q.hand){assert(q.material==Kind::Metal && q.position.y==1 && closeEnough(q.gain,contact_material::impactGain(3,true,1)));handHeard=true;}
            else{assert(q.material==Kind::Wood && q.position.y==-1 && closeEnough(q.gain,contact_material::impactGain(8,false,level)));bladeHeard=true;}}
        assert(handHeard && bladeHeard==(level>0));
        mixed.stepAt(3022000000ull,2,true,true,points,2,1.f,&first,&second);
        assert(!first.surface&&!second.surface);
    }
    empty();contact_sound::bladeVolume.store(1);
    BatchGate oneFace;ImpactSound first{},second{};Contact repeated[]{blade,blade,palm};repeated[1].velocity={-12,0,0};
    oneFace.stepAt(4000000000ull,3,true,true,nullptr,0,1,&first,&second);
    oneFace.stepAt(4011000000ull,3,true,true,repeated,3,1,&first,&second);
    assert(first.surface==77 && first.speed==12 && second.surface==82);
    contact_sound::publish(1,first,4011);contact_sound::publish(1,second,4019);assert(voices()==2);
    auto different=first;different.surface=90;different.material=Kind::Stone;different.position={0,1,0};
    contact_sound::publish(1,different,4020);
    contact_sound::publish(0,first,4023);contact_sound::publish(0,different,4023);
    assert(voices()==3); // shared steel heard once even with a second surface in between
    auto gentle=second;gentle.speed=.2f;contact_sound::publish(1,gentle,4024);assert(voices()==3);
    contact_sound::publish(0,second,4024);assert(voices()==4); // independent hand keeps a slot
    contact_sound::publish(1,gentle,4100);assert(voices()==4); // the expired primary was reusable
    assert(contact_sound::pending[1].time==4100);
    empty();
    // A resting/dragging palm and the other hand's new steel impact have
    // independent histories even when the controller samples share a timestamp.
    BatchGate sliding,striking;Contact drag=palm;drag.velocity={0,1.5f,0};drag.shownSlide=0;
    for(auto *gate:{&sliding,&striking})gate->stepAt(5000000000ull,4,true,true,nullptr,0,1,&first,&second);
    sliding.stepAt(5011000000ull,4,true,true,&drag,1,1,&first,&second);assert(!first.surface&&!second.surface&&!sliding.scrape);
    drag.shownSlide=1.5f;sliding.stepAt(5022000000ull,4,true,true,&drag,1,1,&first,&second);
    assert(sliding.scrape>0&&!first.surface&&!second.surface);
    striking.stepAt(5022000000ull,4,true,true,&blade,1,1,&first,&second);
    assert(first.surface==blade.surface&&!second.surface);contact_sound::publish(1,first,5022);assert(voices()==1);
    drag.shownSlide=0;sliding.stepAt(5033000000ull,4,true,true,&drag,1,1,&first,&second);
    assert(!sliding.scrape&&!first.surface&&!second.surface);
    empty();
    std::puts("Two independent materials at full, reduced and muted blade levels; shared steel, quiet rest and independent drag passed.");
    contact_sound::wake.store(nullptr);CloseHandle(ready);
    float head[16]={1,0,0,0,0,1,0,0,0,0,1,0,200,300,150,1}; // +X forward, +Y left, +Z up
    Point local{};
    assert(contact_sound::relative({4,2,2},head,100,local));
    assert(closeEnough(local.x,1) && closeEnough(local.y,.5f) && closeEnough(local.z,-2));
    head[0]=-1;head[5]=-1;
    assert(contact_sound::relative({4,2,2},head,100,local));
    assert(closeEnough(local.x,-1) && closeEnough(local.z,2));
}

struct StereoEnergy { double left=0,right=0; };
static StereoEnergy render(contact_sound::Player::CreateApo create,Point position,float gain){
    contact_sound::HrtfInit init{};
    IUnknown *object=nullptr;
    HRESULT hr=create(&init,&object);
    assert(SUCCEEDED(hr) && object);
    auto *apo=static_cast<IXAPO*>(object);
    contact_sound::HrtfPositionControl *control=nullptr;
    assert(SUCCEEDED(apo->QueryInterface(contact_sound::hrtfId,reinterpret_cast<void**>(&control))));
    assert(SUCCEEDED(control->SetSourcePosition(&position)));
    WAVEFORMATEX mono{};
    mono.wFormatTag=WAVE_FORMAT_IEEE_FLOAT;mono.nChannels=1;mono.nSamplesPerSec=48000;
    mono.wBitsPerSample=32;mono.nBlockAlign=4;mono.nAvgBytesPerSec=192000;
    auto stereo=mono;stereo.nChannels=2;stereo.nBlockAlign=8;stereo.nAvgBytesPerSec*=2;
    XAPO_LOCKFORPROCESS_BUFFER_PARAMETERS inFormat{&mono,1024},outFormat{&stereo,1024};
    hr=apo->LockForProcess(1,&inFormat,1,&outFormat);
    if(FAILED(hr)) std::fprintf(stderr,"HRTF format 0x%08lx\n",static_cast<unsigned long>(hr));
    assert(SUCCEEDED(hr));
    std::array<float,1024> input{};
    std::array<float,2048> output{};
    StereoEnergy energy;
    unsigned random=1234;
    for(unsigned block=0;block<12;++block){
        for(auto &v:input){random=random*1664525u+1013904223u;v=gain*(int(random>>16)-32768)/32768.f;}
        XAPO_PROCESS_BUFFER_PARAMETERS in{input.data(),XAPO_BUFFER_VALID,1024},out{output.data(),XAPO_BUFFER_SILENT,1024};
        apo->Process(1,&in,1,&out,TRUE);
        if(block<3) continue; // exclude startup interpolation
        assert(out.BufferFlags==XAPO_BUFFER_VALID && out.ValidFrameCount==1024);
        for(unsigned i=0;i<1024;++i){energy.left+=output[2*i]*output[2*i];energy.right+=output[2*i+1]*output[2*i+1];}
    }
    apo->UnlockForProcess();control->Release();apo->Release();
    return energy;
}
// Optional live endpoint check. All samples pass through a muted mastering voice.
static bool mutedGraph(HMODULE module){
    contact_sound::Player audio;
    if(!audio.initialize(module)){ audio.close();return false; }
    assert(SUCCEEDED(audio.mix->SetVolume(0)));
    audio.engine->StopEngine();
    unsigned spatial=0;
    for(const auto &v:audio.voices) if(v.position) ++spatial;
    float head[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    const auto t=GetTickCount64();
    contact_sound::Queued impact{Kind::Wood,false,.4f,t,{1,-.4f,-.5f}};
    audio.play(impact,head,100);
    assert(audio.active && audio.voices[0].until>t);
    head[0]=-1;head[5]=-1;
    assert(audio.locate(audio.voices[0],head,100));
    float masterVolume=1;audio.mix->GetVolume(&masterVolume);assert(masterVolume==0);
    XAUDIO2_VOICE_STATE state{};
    for(unsigned i=0;i<100 && !state.SamplesPlayed;++i){
        Sleep(5);audio.voices[0].source->GetState(&state,0);
    }
    std::printf("Muted production XAudio device: %u headphone spatial voices, %llu real source samples consumed\n",
                spatial,static_cast<unsigned long long>(state.SamplesPlayed));
    assert(state.SamplesPlayed>0);
    audio.close();return true;
}
int main(int argc,char **argv){
    physicalAudio();
    const auto module=GetModuleHandleW(nullptr);
    std::array<uint64_t,contact_material::sampleCount> fingerprints{};
    for(unsigned i=0;i<contact_material::sampleCount;++i){
        HRSRC res=FindResourceW(module,MAKEINTRESOURCEW(251+i),MAKEINTRESOURCEW(10));assert(res);
        auto *data=static_cast<const BYTE*>(LockResource(LoadResource(module,res)));
        const auto bytes=SizeofResource(module,res);
        contact_sound::Wave wave;
        assert(contact_sound::readWave(data,bytes,wave) && wave.bytes>=960 && wave.bytes<48000);
        assert(!contact_sound::readWave(data,bytes-1,wave));
        uint64_t hash=1469598103934665603ull;
        for(unsigned j=0;j<bytes;++j) hash=(hash^data[j])*1099511628211ull;
        for(unsigned j=0;j<i;++j) assert(fingerprints[j]!=hash);
        fingerprints[i]=hash;
    }
    std::puts("30 distinct PCM material sounds, physical onset at contact, volume, duplicate/recovery prevention and world-space head turns: PASS");
    HMODULE lib=LoadLibraryExW(L"HrtfApo.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!lib){std::puts("Windows spatial effect unavailable on this system.");return 0;}
    auto create=reinterpret_cast<contact_sound::Player::CreateApo>(GetProcAddress(lib,"CreateHrtfApo"));assert(create);
    HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);assert(SUCCEEDED(hr));
    const auto left=render(create,{-1,0,0},.3f),right=render(create,{1,0,0},.3f);
    const auto tap=render(create,{1,0,0},contact_material::impactGain(3.f,false,1.f));
    const auto strike=render(create,{1,0,0},contact_material::impactGain(8.f,false,1.f));
    const auto farRight=render(create,{4,0,0},.3f);
    assert(farRight.right>0 && farRight.right<right.right*.5);

    assert(left.left>1.25*left.right && right.right>1.25*right.left && tap.right>0);
    const double ratio=std::sqrt(strike.right/tap.right);
    const double expected=contact_material::impactGain(8.f,false,1.f)/contact_material::impactGain(3.f,false,1.f);
    assert(ratio>2.0 && std::fabs(ratio-expected)<.025);
    std::printf("Actual Windows headphone renderer: left impact L/R %.2f, right impact R/L %.2f; 8 vs 3 m/s collision produces %.3fx amplitude\n",
                left.left/left.right,right.right/right.left,ratio);
    std::printf("Stationary world source from 1m to 4m: %.3fx amplitude\n",std::sqrt(farRight.right/right.right));
    CoUninitialize();FreeLibrary(lib);
    if(argc>1 && !std::strcmp(argv[1],"--silent-device")) assert(mutedGraph(module));
}
