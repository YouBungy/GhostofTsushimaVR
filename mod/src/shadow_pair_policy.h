#pragma once
namespace shadow_pair {
inline void invalidate(bool (&mask)[2], bool (&companion)[2], int& previousEye) {
    mask[0]=mask[1]=companion[0]=companion[1]=false;
    previousEye=-1;
}
// A temporal shadow mask and its companion are one history sample. Never
// restore only one after startup, a cut, or a resource-generation change.
template<class RestoreMask, class RestoreCompanion>
bool restore(bool maskReady, bool companionReady, bool motionReady,
             RestoreMask mask, RestoreCompanion companion) {
    if (!maskReady || !companionReady || !motionReady) return false;
    mask();
    companion();
    return true;
}
}
