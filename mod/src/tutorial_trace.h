#pragma once
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cstring>

// Explicit, temporary observation only. Callback producers never wait or write
// files. A hard record cap bounds even a pathological native action burst.
namespace tutorial_trace {
enum Kind : uint32_t { Pad=1, Clock, Launch, Stop, Plan, Outcome, Target };
struct Record {
    uint64_t ms=0, owner=0, rig=0, id=0, object=0,sampleAt=0;
    uint32_t frame=0, epoch=0, kind=0, flags=0;
    float data[32]{};
    uint32_t words[10]{};
};
struct RawInput {
    bool valid=false,live=false;
    uint32_t active=0,buttons[2]{};
    uint64_t samples=0,age=0,readAt=0;
    float axes[4]{};
};
static thread_local RawInput raw;
static constexpr uint32_t capacity=4096;
static Record ring[capacity];
static SRWLOCK lock=SRWLOCK_INIT;
static std::atomic<uint64_t> until{0},from{0},dropped{0};
static uint32_t read=0,write=0,total=0;
static std::atomic<uint32_t> serial{0};
static uint64_t lastPad=0,lastClock=0;
static uint64_t plannedEnd=0,firstSample=0,lastSample=0;
static uint32_t stopReason=0; // 1 manual,2 deadline,3 backwards clock
static std::atomic<bool> pending{false};
static Record previousPad;
static bool active(uint64_t now) {const auto end=until.load();return end && now>=from.load() && now<end;}
static bool active(){return until.load()!=0 && active(GetTickCount64());}
static bool arm(uint64_t now,int ms) {
    AcquireSRWLockExclusive(&lock);
    if(ms==0){until=0;stopReason=1;ReleaseSRWLockExclusive(&lock);return true;}
    if(pending || ms<0 || !now){ReleaseSRWLockExclusive(&lock);return false;}
    if(ms>30000)ms=30000;
    if(now>UINT64_MAX-(uint64_t)ms){ReleaseSRWLockExclusive(&lock);return false;}
    read=write=total=0;lastPad=lastClock=0;dropped=0;++serial;pending=true;
    firstSample=lastSample=0;stopReason=0;from=now;plannedEnd=now+(uint64_t)ms;until=plannedEnd;
    ReleaseSRWLockExclusive(&lock);return true;
}
static bool push(const Record &r,uint32_t expectedSession=0) {
    if(!active(r.ms))return false;
    if(!TryAcquireSRWLockExclusive(&lock)){dropped.fetch_add(1);return false;}
    bool accepted=false;
    if(active(r.ms) && (!expectedSession || expectedSession==serial.load())) {
        const uint64_t previous=r.kind==Pad?lastPad:r.kind==Clock?lastClock:0;
        const uint64_t period=r.kind==Pad?20:r.kind==Clock?100:0;
        const bool samePad=r.kind!=Pad || (r.owner==previousPad.owner && r.rig==previousPad.rig && r.epoch==previousPad.epoch && r.flags==previousPad.flags && r.words[3]==previousPad.words[3]);
        if(samePad && previous && r.ms>=previous && r.ms-previous<period) {}
        else if(total>=capacity || write-read>=capacity)dropped.fetch_add(1);
        else {ring[write++%capacity]=r;++total;accepted=true;if(!firstSample || r.ms<firstSample)firstSample=r.ms;if(r.ms>lastSample)lastSample=r.ms;
            if(r.kind==Pad){lastPad=r.ms;previousPad=r;}if(r.kind==Clock)lastClock=r.ms;}
    }
    ReleaseSRWLockExclusive(&lock);return accepted;
}
static void event(Kind kind,uint64_t owner,uint64_t rig,uint32_t frame,uint32_t epoch,
                  uint64_t id,uint64_t object,int code=0) {
    if(!active())return;
    Record r{};r.ms=GetTickCount64();r.owner=owner;r.rig=rig;r.frame=frame;r.epoch=epoch;
    r.kind=kind;r.id=id;r.object=object;r.words[0]=(uint32_t)code;push(r);
}
// Worker removes bounded batches; completion is reported even when input stops.
struct Batch {uint32_t count=0,session=0,accepted=0,reason=0;uint64_t lost=0,start=0,planned=0,first=0,last=0;bool finished=false;};
static Batch take(uint64_t now,Record *out,uint32_t max) {
    Batch b{};AcquireSRWLockExclusive(&lock);
    if(pending){const auto end=until.load();if(end && (now>=end || now<from.load())){stopReason=now<from.load()?3u:2u;until=0;}
        b.session=serial;
        while(read<write && b.count<max)out[b.count++]=ring[read++%capacity];
        if(!until.load() && read==write){b.finished=true;b.accepted=total;b.lost=dropped.load();b.reason=stopReason;b.start=from.load();b.planned=plannedEnd;b.first=firstSample;b.last=lastSample;pending=false;}}
    ReleaseSRWLockExclusive(&lock);return b;
}
} // namespace tutorial_trace
