#pragma once
#include "prologue_targeting.h"
namespace prologue_targeting_game {
static uintptr_t enterScript(uintptr_t context,uint32_t caller);
static void leaveScript(uintptr_t previous);
static prologue_targeting::Creation beforeCreate(uintptr_t manager,const float *values);
static void created(uintptr_t manager,const prologue_targeting::Creation &before,int token);
static void unlink(uintptr_t manager,uintptr_t node);
static void reset(uintptr_t manager);
static void tick();
static uint64_t generation();    // the targeting lesson, or any frozen scene (29 Nov): the body and the katana follow tracking
static uint64_t exactLesson();   // the targeting lesson's own script only: its reach and raw-stroke rule
}
