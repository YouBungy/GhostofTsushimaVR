// 29 Nov 23:05 (owner: "WELL OBVIOUSLY CHANGE THE BOW BEING OUT ON HORSEBACK COUNTING AS THE SWORD OUT").
// His 23:0x log: 16 ms after "BOW: bow taken" in the saddle, "the game's own sword is OUT (it is the one shown in your hand) - joint 637 is 53 cm
// from where the game parks it ... your katana sheathed". It stayed "out" the 15 s the bow was up; 6.3 s in, the joint passing the scabbard read as
// "the game is putting its own sword away by itself" (Jin hidden and muted for it), and the put-away learner took the riding bow's action for the
// sword's put-away. The game has not drawn: its riding bow pose moves the joint the mod watches.
// The rule: in the saddle, the bow up (and afterMs after it, while the joint goes back), your katana sheathed, and no draw asked of the game since
// the bow came up - that joint leaving its park is not a draw. A sword that was already out before the bow came up is left to the rules there are
// (the game puts it away itself and that is hidden as always) - unless it went "out" in the beforeMs before the bow was first seen: the same pose.
// Pure, self-tested (tools/bow_not_sword_test.cpp). The glue is in gameSwordScan (gotvr.cpp).
#pragma once
#include <cstdint>
namespace bow_not_sword {
struct Track {
    uint64_t bowAt = 0, bowFrom = 0;   // the bow last seen up; since when it has been up (this time)
    // gd: the joint reads as "drawn" now. wasGd / outSince: it did on the last pose, and since when. Returns true: it is the bow's pose, not a draw.
    bool step(bool gd, bool wasGd, uint64_t outSince, bool bowUp, bool riding, bool katanaSheathed, uint64_t drawAskedAt, uint64_t now,
              uint64_t afterMs = 1500, uint64_t beforeMs = 500) {
        if (bowUp) { if (!bowAt || now < bowAt || now - bowAt > afterMs) bowFrom = now; bowAt = now; }
        if (!gd || !riding || !katanaSheathed || !bowAt || now < bowAt || now - bowAt > afterMs) return false;
        if (drawAskedAt && drawAskedAt >= bowFrom) return false;                 // you drew: the game's sword coming out is real
        if (!wasGd) return true;
        return outSince && outSince + beforeMs >= bowFrom; }                     // "out" only since the bow (or the half second before it)
};
} // namespace bow_not_sword
