// GoTVR 30 Nov 2026 (owner: "CAN YOU TAKE ATTACK DATA FROM MY PREVIOUS LOGS AND TESTERS LOGS ... SO I DONT HAVE TO GO BACK AND RECORD IT ALL").
// The time from the game's first ask about an attack to its blow reaching the blade, per attack id: the middle value of every blocked / parried blow
// found in 121 logs (the owner's runs of 24 - 30 Nov and four testers' reports; tools/harvest_blow_times.py). 72 blows could be tied to an attack
// id - a log names the id only in its first 400 "GTR CONTACT" lines. The mod starts from this table; what a player learns is added on top
// (<profile>\gotvr_blow_times.txt) and wins. Format: id, ms, how many blows, shortest, longest.
#pragma once
#include <cstdint>
namespace blow_times {
struct Seed { uint64_t atk; uint32_t ms; uint16_t n; uint16_t lo, hi; };
static const Seed kSeed[] = {
    {0x5aaff71d1cecac23ull, 1163, 24, 609, 1828},   // NORMAL
    {0xb345122913721651ull, 453, 10, 328, 484},   // BLUE
    {0x106e482002d3befcull, 281, 5, 250, 375},   // NORMAL
    {0x0f63b228c3a264beull, 1242, 4, 250, 1296},   // NORMAL
    {0xf6aebc0e00d5a4eeull, 734, 4, 328, 2094},   // BLUE
    {0xf6aebc2dfcb7f457ull, 938, 3, 563, 1110},   // BLUE
    {0xffe30e78a41b80e5ull, 1250, 3, 1109, 1250},   // NORMAL
    {0x49faee564ec1fd21ull, 937, 2, 875, 1000},   // NORMAL
    {0x5aaff71d1cecac24ull, 296, 2, 281, 312},   // NORMAL
    {0xbf16eb16256c842eull, 703, 2, 250, 1156},   // NORMAL
    {0xc4b659a45f69b3e3ull, 1007, 2, 812, 1203},   // NORMAL
    {0xfd122cd1c707964aull, 1218, 2, 1218, 1219},   // NORMAL
    {0x064111584b308e49ull, 562, 1, 562, 562},   // NORMAL
    {0x106e482002d3befdull, 406, 1, 406, 406},   // NORMAL
    {0x70651e10836d1840ull, 766, 1, 766, 766},   // NORMAL
    {0x7e88ad9d1225b3bbull, 407, 1, 407, 407},   // NORMAL
    {0xb345122913721652ull, 437, 1, 437, 437},   // NORMAL
    {0xb3f5932736da4073ull, 375, 1, 375, 375},   // NORMAL
    {0xb764a48a46d5c49full, 265, 1, 265, 265},   // NORMAL
    {0xdbf00989836b4b59ull, 250, 1, 250, 250},   // NORMAL
    {0xfd1e7087d2beb7d4ull, 1484, 1, 1484, 1484},   // NORMAL
};
static const int kSeedN = (int)(sizeof kSeed / sizeof kSeed[0]);
// First-query clock. Verified game and tester logs only; 61 distinct logs,
// 64 attributed impacts. Kept separate from earlier estimates for migration.
static constexpr Seed kVerified[] = {
    {0x0f63b228c3a264beull, 1219, 2, 1156, 1282},
    {0x106e482002d3befcull, 281, 6, 250, 375},
    {0x106e482002d3befdull, 406, 1, 406, 406},
    {0x49faee564ec1fd21ull, 937, 2, 875, 1000},
    {0x5aaff71d1cecac23ull, 1218, 23, 860, 1828},
    {0x5aaff71d1cecac24ull, 304, 2, 297, 312},
    {0x70651e10836d1840ull, 766, 1, 766, 766},
    {0xb345122913721651ull, 453, 10, 375, 765},
    {0xb345122913721652ull, 969, 2, 969, 969},
    {0xb3f5932736da4073ull, 1453, 3, 1079, 2172},
    {0xb764a48a46d5c49full, 812, 1, 812, 812},
    {0xdbf00989836b4b59ull, 250, 1, 250, 250},
    {0xf6aebc0e00d5a4eeull, 734, 2, 688, 781},
    {0xf6aebc2dfcb7f457ull, 750, 4, 468, 1110},
    {0xfd1e7087d2beb7d4ull, 1484, 1, 1484, 1484},
    {0xffe30e78a41b80e5ull, 1250, 3, 1109, 1750},
};
}
