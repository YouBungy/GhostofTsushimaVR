#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>

// Private tutorialtrace schema, not a shared-memory/gameplay contract. Include
// tutorial_trace.h first. Values are opaque observations, never a lesson gate.
namespace tutorial_time_trace {
enum : uint32_t { Create=8, Unlink=9, Reset=10, Move=11, Walk=12, Dispatch=13, ExpectedHooks=15, ExpectedMoveHooks=7 };
enum : uint32_t { ArgsValid=1, Scripted=2, NodeValid=4 };
static uint32_t install();
static uint32_t installMovement();
static uint32_t hookMask();
static uint32_t moveHookMask();
struct NativeNodePrefix {
    uint64_t actor;
    uint32_t born,token;
    float values[4];
};
static_assert(sizeof(NativeNodePrefix)==32,"verified native scale node prefix");
struct ScriptContext {
    uint32_t session=0,caller=0;
    uint64_t context=0,args=0;
};
static thread_local ScriptContext script;
struct Observation { tutorial_trace::Record row{}; uint32_t session=0; };
static bool sameSession(uint32_t session,uint64_t now) {
    return session && session==tutorial_trace::serial.load() && tutorial_trace::active(now);
}
static bool publish(const Observation &o) {
    // A native call may span stop/drain/re-arm. The queue rechecks this session
    // under its own lock, after this quick refusal, without holding native calls.
    return sameSession(o.session,GetTickCount64()) && tutorial_trace::push(o.row,o.session);
}
static void nodeFields(Observation &o,const NativeNodePrefix &n,uint64_t node) {
    o.row.flags=(o.row.flags&~ArgsValid)|NodeValid;o.row.id=n.token;o.row.object=node;
    o.row.words[2]=n.born;bool finite=true;for(float v:n.values)finite=finite&&std::isfinite(v);
    if(finite){o.row.flags|=ArgsValid;std::memcpy(o.row.data,n.values,sizeof n.values);}
    else std::memset(o.row.data,0,sizeof n.values);
}
}
