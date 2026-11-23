#pragma once
#include <atomic>
#include <chrono>
#include "contact_service.h"

// Optional physical hand/weapon constraints. Both default off; acquisition and
// pose work remain inactive unless a requested feature has a supported adapter.
namespace contact_control {
// Shared by pose requests and native acquisition. GetTickCount64 can put two
// distinct 90/120Hz poses in the same ~16ms bucket; it is only a logging clock.
inline uint64_t nowNs(){
    const auto value=std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    return value>0?uint64_t(value):0;
}
static contact_service::Service service;
static std::atomic<bool> enabled{false},hands{false},weapons{false};
static std::atomic<uint64_t> requests{0},missing{0},solved{0},moved{0},refused{0};
// Last integration boundary, sampled by the worker (no logging in pose jobs).
static std::atomic<unsigned> stage{0};
}
