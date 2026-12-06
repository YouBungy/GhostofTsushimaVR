// 30 Nov: a learned "fully drawn" bow pose is believed only when it can be a drawn bow (mod/src/bow_full_check.h).
// The numbers are the two entries of the owner's gotvr_bow_draw.txt of 29 Nov 20:05: the long bow (sound) and the half bow (learned 390 ms after the
// rein follower had put the bow's joints 0, 1, 4, 8 over the saddle).
#include "bow_full_check.h"
#include <cstdio>
#include <cstring>
static int fails = 0; static void c(bool ok, const char *what) { if (!ok) { fails++; printf("FAIL: %s\n", what); } }
static const float longRest[9][3] = {{0.0f, 0.0f, 0.0f}, {0.565261304f, 0.0733456537f, -7.99999952f}, {-2.67971992f, -0.863521338f, -32.5144768f}, {-22.8459911f, -4.35093117f, -73.4067459f}, {-23.631897f, -2.91574621f, -0.00312805176f}, {0.565261304f, 0.0733456537f, 7.99999952f}, {0.929969788f, -0.992510319f, 62.6211739f}, {-22.7153854f, -5.19433403f, 116.96022f}, {-23.4337463f, -2.90383577f, 0.000244140625f}};
static const float longFull[9][3] = {{0.0f, 0.0f, 0.0f}, {-0.17792213f, 0.0118619036f, -8.0182972f}, {-13.7996874f, -0.360990942f, -28.6744251f}, {-47.1735382f, -1.19982195f, -59.923439f}, {-76.7454834f, -1.57707977f, 7.27868652f}, {1.31272376f, 0.0115806283f, 7.91211176f}, {-5.06131363f, -0.533725441f, 62.1690521f}, {-31.9043236f, -1.48977852f, 115.159897f}, {-76.7145691f, -1.58482099f, 7.09772491f}};
static const float halfRest[9][3] = {{0.0f, 0.0f, 0.0f}, {0.541534305f, -0.00714855036f, -8.00197315f}, {-2.89872551f, -0.0286725685f, -36.8386307f}, {-22.5651474f, -0.0438758731f, -73.3293915f}, {-22.6050339f, 0.0179747865f, 0.250541687f}, {0.598457992f, 0.00624927366f, 7.99791861f}, {-0.330158234f, 0.0312195662f, 36.8500061f}, {-22.042984f, 0.0790637061f, 73.4868164f}, {-22.6102448f, 0.0176919736f, -0.0909576416f}};
static const float halfBad[9][3] = {{-61.0516434f, -43.782589f, -31.1246071f}, {-60.0224152f, -43.6399994f, -39.0738564f}, {-10.1124249f, -1.22920358f, -34.7341423f}, {-35.6704826f, -4.45218134f, -67.2109375f}, {-68.6207886f, -47.6087265f, -46.2067375f}, {0.0953720212f, 0.00141070783f, 8.01971245f}, {-12.6247959f, -1.652578f, 33.880249f}, {-43.7072525f, -5.67483664f, 62.7143784f}, {-68.6501007f, -47.5821381f, -46.4440689f}};
static void put(const float p[9][3], float m[9][16]) { memset(m, 0, sizeof(float) * 9 * 16); for (int q = 0; q < 9; q++) { m[q][0] = m[q][5] = m[q][10] = m[q][15] = 1.0f; for (int k = 0; k < 3; k++) m[q][12 + k] = p[q][k]; } }
int main() {
    float r[9][16], f[9][16]; int j = -9; float cm = 0;
    put(longRest, r); put(longFull, f);
    c(bow_full_check::why(r, f, 9, 53.6271f, 1.0f, &j, &cm) == 0, "the owner's long bow entry is believed");
    c(bow_full_check::why(r, f, 9, 53.6271f, 1.0f) == 0, "... with no out pointers too");
    { float r2[9][16], f2[9][16]; for (int q = 0; q < 9; q++) for (int k = 0; k < 16; k++) { r2[q][k] = r[q][k] * (k >= 12 && k < 15 ? 2.5f : 1.0f); f2[q][k] = f[q][k] * (k >= 12 && k < 15 ? 2.5f : 1.0f); }
      c(bow_full_check::why(r2, f2, 9, 53.6271f, 2.5f) == 0, "the same bow in other units (2.5 per cm)"); }
    put(halfRest, r); put(halfBad, f);
    c(bow_full_check::why(r, f, 9, 80.8952f, 1.0f, &j, &cm) == 1 && j == 0 && cm > 80.0f && cm < 82.0f, "the owner's half bow entry: the grip 81 cm from its rest place - not believed");
    // the same entry with the grip put back: the limb base beside it (joint 1) is still 81 cm away - as far as the string
    for (int k = 0; k < 3; k++) f[0][12 + k] = r[0][12 + k];
    { const int w = bow_full_check::why(r, f, 9, 80.8952f, 1.0f, &j, &cm); c(w == 4 && j == 1, "... and with the grip put back: the limb base beside it, 81 cm away (rule 4)"); }
    for (int k = 0; k < 3; k++) f[1][12 + k] = r[1][12 + k];
    { const int w = bow_full_check::why(r, f, 9, 80.8952f, 1.0f, &j, &cm); c(w == 5 && (j == 4 || j == 8) && cm > 40.0f, "... and with that put back too: the string went 46 cm along the bow (rule 5)"); }
    // a sound half bow: the rest pose, the string 55 cm straight back, the tips in by a quarter of it
    put(halfRest, r); put(halfRest, f); f[4][12] -= 55.0f; f[8][12] -= 55.0f; f[3][12] -= 14.0f; f[3][14] += 9.0f; f[7][12] -= 14.0f; f[7][14] -= 9.0f; f[2][12] -= 5.0f; f[6][12] -= 5.0f;
    c(bow_full_check::why(r, f, 9, 55.0f, 1.0f) == 0, "a drawn half bow is believed");
    { float g[9][16]; memcpy(g, f, sizeof g); g[0][13] += 2.0f; c(bow_full_check::why(r, g, 9, 55.0f, 1.0f, &j) == 1 && j == 0, "the grip 2 cm off: rule 1"); }
    { float g[9][16]; memcpy(g, f, sizeof g); c(bow_full_check::why(r, g, 9, 70.0f, 1.0f) == 2, "the string said to be 70 cm back when it is 55: rule 2"); }
    { float g[9][16]; memcpy(g, f, sizeof g); g[3][12] -= 30.0f; c(bow_full_check::why(r, g, 9, 55.0f, 1.0f, &j) == 3 && j == 3, "a tip 44 cm in with the string 55 back: rule 3"); }
    { float g[9][16]; memcpy(g, f, sizeof g); g[1][13] += 20.0f; c(bow_full_check::why(r, g, 9, 55.0f, 1.0f, &j) == 4 && j == 1, "the limb base 20 cm off (it is 8 cm from the grip): rule 4"); }
    c(bow_full_check::why(nullptr, f, 9, 55.0f, 1.0f) != 0 && bow_full_check::why(r, f, 1, 55.0f, 1.0f) != 0 && bow_full_check::why(r, f, 9, 0.5f, 1.0f) != 0 && bow_full_check::why(r, f, 9, 55.0f, 0.0f) != 0, "nothing to check: not believed");
    { float g[9][16]; memcpy(g, f, sizeof g); g[5][12] = NAN; c(bow_full_check::why(r, g, 9, 55.0f, 1.0f) != 0, "a pose with a number that is not one: not believed"); }
    c(strlen(bow_full_check::text(1)) > 5 && strlen(bow_full_check::text(4)) > 5, "each rule has its words");
    printf(fails ? "%d FAILED\n" : "bow_full_check: all passed\n", fails); return fails ? 1 : 0; }
