"""29 Nov: the arrow's velocity is never mistaken for another vector in the projectile (the owner's crash after a shot with bow_zero_m).

Compiles the real findVel / arrowVel text of mod/src/gotvr.cpp natively and runs it on an arrow laid out as the owner's log showed it."""
import argparse, pathlib, subprocess, sys
root = pathlib.Path(__file__).resolve().parents[1]
ap = argparse.ArgumentParser(); ap.add_argument('--compiler', type=pathlib.Path); a = ap.parse_args()
cxx = str(a.compiler / 'clang++.exe') if a.compiler else 'g++'
src = (root / 'mod/src/gotvr.cpp').read_text(encoding='utf-8', errors='replace')
b = src.index('static int findVel(const u8 *p, size_t len'); e = src.index('static std::atomic<u64> nGwAimed', b)
code = r'''
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstddef>
typedef unsigned char u8;
''' + src[b:e] + r'''
static int fails = 0; static void check(bool ok, const char *w) { if (!ok) { fails++; printf("FAIL: %s\n", w); } }
static void put(u8 *p, int o, const float *d, float l) { float *v = (float *)(p + o); v[0] = d[0] * l; v[1] = d[1] * l; v[2] = d[2] * l; }
int main() {
    const float d[3] = {-0.04f, -0.9951f, -0.09f}; alignas(16) static u8 a[0x1000];
    // the owner's arrow: ten times the way to the 25 m sight-in point at +0x74 (25000 units), the velocity (130 m/s) at +0x1E0, the kept speed at +0x650
    memset(a, 0, sizeof a); put(a, 0x74, d, 25000.0f); put(a, 0x1E0, d, 13000.0f); *(float *)(a + 0x650) = 13000.0f;
    check(findVel(a, sizeof a, d, 2000.0f, 40000.0f, -1) == 0x74, "the old scan alone takes +0x74 (the fault this test is about)");
    check(arrowVel(a, sizeof a, d, 2000.0f, 40000.0f, -1) == 0x1E0, "the arrow's velocity is +0x1E0, not the vector at +0x74");
    check(arrowVel(a, sizeof a, d, 2000.0f, 40000.0f, 0x74) == 0x1E0, "a wrongly learned +0x74 is not trusted");
    // the velocity somewhere else: found only because its length is the kept launch speed
    memset(a, 0, sizeof a); put(a, 0x74, d, 25000.0f); put(a, 0x2A0, d, 13000.0f); *(float *)(a + 0x650) = 13000.0f;
    check(arrowVel(a, sizeof a, d, 2000.0f, 40000.0f, -1) == 0x2A0, "another offset is taken only when its length is the kept launch speed");
    // no kept speed readable and nothing at the known offset: nothing is scaled
    memset(a, 0, sizeof a); put(a, 0x74, d, 25000.0f); put(a, 0x2A0, d, 13000.0f);
    check(arrowVel(a, sizeof a, d, 2000.0f, 40000.0f, -1) == -1, "no kept speed and nothing at +0x1E0: none (the game's full power), never a guess");
    // no kept speed readable but the velocity at the known offset: taken
    memset(a, 0, sizeof a); put(a, 0x74, d, 25000.0f); put(a, 0x1E0, d, 13000.0f);
    check(arrowVel(a, sizeof a, d, 2000.0f, 40000.0f, -1) == 0x1E0, "no kept speed: the known offset still serves");
    // a vector at the known offset that is NOT the kept speed (10 % off): refused, and the scan finds nothing equal to it
    memset(a, 0, sizeof a); put(a, 0x1E0, d, 11700.0f); *(float *)(a + 0x650) = 13000.0f;
    check(arrowVel(a, sizeof a, d, 2000.0f, 40000.0f, -1) == -1, "a length 10 % off the kept speed is not the velocity");
    // a short object (the older self-test's 0x400 bytes): no kept speed in reach
    alignas(16) static u8 s[0x400]; memset(s, 0, sizeof s); put(s, 0x1E0, d, 13000.0f);
    check(arrowVel(s, sizeof s, d, 2000.0f, 40000.0f, -1) == 0x1E0, "a short object: the known offset, no read past its end");
    printf("%s: bow arrow velocity (%d failures)\n", fails ? "FAIL" : "PASS", fails); return fails != 0;
}
'''
out = root / 'build/tests/bow-arrow-velocity'; out.mkdir(parents=True, exist_ok=True)
cpp = out / 'test.cpp'; cpp.write_text(code, encoding='utf-8'); exe = out / 'test.exe'
subprocess.run([cxx, '-std=c++17', '-O2', '-Wall', str(cpp), '-o', str(exe)], check=True)
sys.exit(subprocess.run([str(exe)]).returncode)
