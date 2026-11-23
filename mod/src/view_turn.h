#pragma once
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

// Camera compensation and explicit player turns are one publication. A render
// must never combine the hold after a snap with the turn total before that snap.
// Camera bleed changes only hold; manual/assisted turns change both together.
namespace view_turn {
struct Snapshot { float hold=0,turn=0; };
inline float wrap(float angle) {
    angle=std::fmod(angle,360.f);
    if(angle>180.f)angle-=360.f;
    if(angle< -180.f)angle+=360.f;
    return angle;
}
class State {
    static_assert(sizeof(Snapshot)==sizeof(uint64_t));
    static_assert(std::atomic<uint64_t>::is_always_lock_free,
                  "Rendering requires a lock-free turn snapshot");
    std::atomic<uint64_t> bits{0};
    static uint64_t pack(Snapshot p){uint64_t v;std::memcpy(&v,&p,sizeof v);return v;}
    static Snapshot unpack(uint64_t v){Snapshot p;std::memcpy(&p,&v,sizeof p);return p;}
public:
    Snapshot read()const{return unpack(bits.load());}
    void setHold(float hold){
        if(!std::isfinite(hold))return;
        uint64_t old=bits.load();
        for(;;){auto next=unpack(old);next.hold=wrap(hold);
            if(bits.compare_exchange_weak(old,pack(next)))return;}
    }
    void add(float delta,bool playerTurn){
        if(!std::isfinite(delta))return;
        delta=wrap(delta);uint64_t old=bits.load();
        for(;;){auto next=unpack(old);next.hold=wrap(next.hold+delta);
            if(playerTurn)next.turn=wrap(next.turn+delta);
            if(bits.compare_exchange_weak(old,pack(next)))return;}
    }
    // Setup/restoration for isolated tests. Gameplay resets only hold: clearing
    // turn would make already-published body/hand poses replay an old turn.
    void restore(Snapshot value){
        if(std::isfinite(value.hold)&&std::isfinite(value.turn))bits.store(pack(value));
    }
};
}
