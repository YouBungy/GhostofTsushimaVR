#pragma once
#include <cstdint>
#include <cstring>

// Resolve-3 experiment controls. Explicit masks also belong in the rendered
// image cache key: a live toggle must not reuse an image from the old policy.
namespace afw_live {
enum Bit : uint32_t {
    ThinWorld=1u<<17, ColumnFill=1u<<18, DiagonalFill=1u<<19,
    MovingOwn=1u<<20, ForegroundLastResort=1u<<21,
    EdgeRefine=1u<<22, WorldDetailSeeds=1u<<23, MovingWorld=1u<<24,
    TransparentFresh=1u<<25, FreshEarlyExit=1u<<26, RescueMissOnly=1u<<27,
    RowContinuation=1u<<28, StaleCenterEarlyExit=1u<<29,
    WorldColorFootprint=1u<<30,  // world shading excludes hand-marked bilinear colour taps
    FreshHandOwns=1u<<31         // a held "world" sample lying ON the fresh image's drawn hand is the old hand: rejected
};
struct Entry { const char* key; uint32_t bit; bool defaultOn; };
inline constexpr Entry entries[] = {
    {"afw_r3_thin_world",ThinWorld,true},
    {"afw_r3_column_fill",ColumnFill,false},
    {"afw_r3_diagonal_fill",DiagonalFill,false},
    {"afw_r3_moving_own",MovingOwn,false},
    {"afw_r3_foreground_last",ForegroundLastResort,false},
    {"afw_r3_edge_refine",EdgeRefine,true},
    {"afw_r3_world_detail",WorldDetailSeeds,true},
    {"afw_r3_moving_world",MovingWorld,true},
    {"afw_r3_transparent_fresh",TransparentFresh,true},
    {"afw_r3_fresh_early",FreshEarlyExit,true},
    {"afw_r3_rescue_miss_only",RescueMissOnly,false},
    {"afw_r3_row_continuation",RowContinuation,true},
    {"afw_r3_stale_center_early",StaleCenterEarlyExit,true},   // exact: the centre is part of the minimum, so 14 depth reads are skipped with the same result
    {"afw_r3_world_color_footprint",WorldColorFootprint,true},
    {"afw_r3_fresh_hand_owns",FreshHandOwns,true},
};
struct Policy {
    // Zero enables every experiment. To reproduce the installed225/99
    // policy, additionally disable the later RowContinuation correction.
    uint32_t disabled=ColumnFill|DiagonalFill|MovingOwn|ForegroundLastResort|RescueMissOnly;
    bool enabled(uint32_t bit) const { return !(disabled&bit); }
    bool set(const char* key,int value) {
        if(!key || (value!=0 && value!=1))return false;
        for(const auto& e:entries)if(!std::strcmp(key,e.key)) {
            if(value)disabled&=~e.bit;else disabled|=e.bit;return true;
        }
        return false;
    }
};
}
