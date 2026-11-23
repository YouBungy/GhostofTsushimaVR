#pragma once
namespace training_cinematic {
// Native child-training scenes use Jin mode 6 without a registered activity.
// This is input/equipment ownership only: never change the camera or turn mode 9
// into a cutscene. Keep adult paths and deliberate flat play untouched.
inline bool active(int rigKind,bool playFlat,bool enabled,bool standoff,
                   int nativeMode,bool appliedCinematic) {
    return rigKind==634 && !playFlat && enabled && !standoff &&
           (nativeMode==6 || appliedCinematic);
}
}
