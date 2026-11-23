#include <cwchar>
#include <cstdio>
#include "gotvr_shared.h"
static_assert(GV_VERSION==48,"review origin layout when changing shared protocol");
static_assert(offsetof(GvShared,slotLocalOrigin)==6592,"v46 fields must not move");
static_assert(offsetof(GvShared,wuiLocalOrigin)==6616,"world UI origin tail");
static_assert(offsetof(GvShared,uiPanelLocalOrigin)==6628,"panel origin tail");
static_assert(offsetof(GvShared,armLocalOrigin)==6632,"wrist origin tail");
static_assert(sizeof(GvShared)==6688,"shared origin layout size/alignment");
int main(){std::puts("LOCAL origin shared layout: PASS (v48, origin offsets preserved, 6688 bytes)");}
