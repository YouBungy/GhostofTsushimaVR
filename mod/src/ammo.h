// ammo.h - GoTVR 0.22.66: which inventory item the bow / blowgun is shooting, learned from the game's own payment. Pure, self-tested.
// docs/OPEN_ISSUES_0_22_6x.md §3; flat research 0.22.66: the inventory table (Inv_Data 0x523D00(0x141CE05C8) + 8 + item * 4) holds the
// counts; a blowgun shot pays its dart through 0xCF8000 (item 9 = the poison dart, -1) ~140 ms after R2 is let go. The face button that picks
// the ammo type is not tied to a fixed item we know (the hallucination dart's index is not known), so the item is LEARNED: the payment that
// follows our own shot names it; choosing another ammo type forgets it (unknown again until the next shot). Unknown = -1 (the game decides).
#pragma once
#include <cstdint>

namespace ammo {
typedef unsigned long long u64;
static const int N_ITEMS = 48, ITEM_KUNAI = 15, ITEM_OIL = 18;
struct Learn {
    int item = -1; u64 shotAt = 0;
    static const u64 WINDOW_MS = 2500;
    void shot(u64 now) { shotAt = now ? now : 1; }
    // a payment of one of the hero's items: ours if it follows our shot closely and is not the kunai / the oil (paid by their own actions)
    bool paid(int it, int amount, u64 now) {
        if (!shotAt || amount != -1 || it < 0 || it >= N_ITEMS || it == ITEM_KUNAI || it == ITEM_OIL || now < shotAt || now - shotAt > WINDOW_MS) return false;
        item = it; shotAt = 0; return true; }
    void forget() { item = -1; shotAt = 0; }
    int count(const int *inv) const { if (item < 0 || !inv) return -1; const int n = inv[item]; return n < 0 ? -1 : n; } };

static inline bool selfTest() {
    bool ok = true; int inv[N_ITEMS] = {}; inv[9] = 4; inv[15] = 3; inv[0] = 9;
    { Learn l; ok &= l.count(inv) == -1; ok &= !l.paid(9, -1, 1000); ok &= l.count(inv) == -1; }                 // no shot of ours: nothing learned
    { Learn l; l.shot(1000); ok &= l.paid(9, -1, 1140); ok &= l.item == 9 && l.count(inv) == 4; }                // our shot, its payment: learned
    { Learn l; l.shot(1000); ok &= !l.paid(15, -1, 1100) && !l.paid(18, -1, 1100); ok &= l.item == -1; }         // a kunai / the oil is never the ammo
    { Learn l; l.shot(1000); ok &= !l.paid(9, -1, 1000 + Learn::WINDOW_MS + 1); ok &= l.item == -1; }           // too late: not ours
    { Learn l; l.shot(1000); ok &= !l.paid(9, 5, 1100) && !l.paid(9, -2, 1100); ok &= l.item == -1; }           // a refill / another amount: not a shot
    { Learn l; l.shot(1000); l.paid(9, -1, 1100); ok &= !l.paid(0, -1, 1200); ok &= l.item == 9; }              // one payment per shot
    { Learn l; l.shot(1000); l.paid(9, -1, 1100); l.forget(); ok &= l.count(inv) == -1; }                       // another ammo type chosen: unknown again
    { Learn l; l.shot(1000); ok &= !l.paid(-1, -1, 1100) && !l.paid(N_ITEMS, -1, 1100); }                       // out of the table
    { Learn l; l.shot(1000); l.paid(0, -1, 1100); inv[0] = 0; ok &= l.count(inv) == 0; }                        // none left: 0, not unknown
    return ok; }
} // namespace ammo
