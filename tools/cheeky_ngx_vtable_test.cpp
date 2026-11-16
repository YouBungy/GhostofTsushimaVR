// The companion's NGX parameter interface must have NGX's (MSVC) slot order whatever compiler builds it:
// 0 Set(void*) 1 Set(D3D12) 2 Set(D3D11) 3 Set(int) 4 Set(unsigned) 5 Set(double) 6 Set(float) 7 Set(ull)
// 8 Get(void**) 9 Get(D3D12**) 10 Get(D3D11**) 11 Get(int*) 12 Get(unsigned*) 13 Get(double*) 14 Get(float*) 15 Get(ull*) 16 Reset.
// The afw1 companion (clang for MinGW, upstream declaration order) had them reversed inside each group: no resource was read
// and foveated DLSS never ran. Build with the upstream src directory on the include path.
#include "ngx_abi.hpp"
#include <cstdio>
using namespace cheeky::foveated_dlss;
static int last = -1;
struct Probe final : NgxParameters {
    void Set(const char*, unsigned long long) override { last = 7; }
    void Set(const char*, float) override { last = 6; }
    void Set(const char*, double) override { last = 5; }
    void Set(const char*, unsigned int) override { last = 4; }
    void Set(const char*, int) override { last = 3; }
    void Set(const char*, ID3D11Resource*) override { last = 2; }
    void Set(const char*, ID3D12Resource*) override { last = 1; }
    void Set(const char*, void*) override { last = 0; }
    NgxResult Get(const char*, unsigned long long*) const override { last = 15; return 1; }
    NgxResult Get(const char*, float*) const override { last = 14; return 1; }
    NgxResult Get(const char*, double*) const override { last = 13; return 1; }
    NgxResult Get(const char*, unsigned int*) const override { last = 12; return 1; }
    NgxResult Get(const char*, int*) const override { last = 11; return 1; }
    NgxResult Get(const char*, ID3D11Resource**) const override { last = 10; return 1; }
    NgxResult Get(const char*, ID3D12Resource**) const override { last = 9; return 1; }
    NgxResult Get(const char*, void**) const override { last = 8; return 1; }
    void Reset() override { last = 16; }
};
int main() {
    Probe p; NgxParameters *q = &p; void **vt = *(void ***)q; int bad = 0;
    typedef void (*Fn)(void *, const char *, void *);   // one pointer-sized argument is enough to see which slot answers
    for (int i = 0; i <= 16; i++) { last = -1; if (i == 5 || i == 6) continue;   // the floating-point Sets take their value in another register
        if (i == 16) ((void (*)(void *))vt[16])(q); else ((Fn)vt[i])(q, "x", nullptr);
        if (last != i) { printf("FAIL slot %d is function %d\n", i, last); bad++; } }
    last = -1; ((void (*)(void *, const char *, double))vt[5])(q, "x", 1.0); if (last != 5) { printf("FAIL slot 5 is function %d\n", last); bad++; }
    last = -1; ((void (*)(void *, const char *, float))vt[6])(q, "x", 1.0f); if (last != 6) { printf("FAIL slot 6 is function %d\n", last); bad++; }
    printf("Cheeky NGX parameter slot order: %d failures\n", bad); return bad ? 1 : 0;
}
