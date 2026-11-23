// Which release counts as older than the running launcher (src/update_order.h). Portable: g++ -std=c++17 tests/update_order_test.cpp
#include "../src/update_order.h"
#include <cstdio>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
int main() {
    using namespace update;
    CHECK(buildNumber("build-5") == 5 && buildNumber("build-120") == 120 && buildNumber("build-0") == 0);
    CHECK(buildNumber("") == -1 && buildNumber("build-") == -1 && buildNumber("build-5a") == -1 && buildNumber("v0.22.236_1") == -1 && buildNumber("Build-5") == -1 && buildNumber("build-1234567890123") == -1);
    CHECK(isoEpoch("1970-01-01T00:00:00Z") == 0);                       // below the accepted years: not read
    CHECK(isoEpoch("2026-11-19T00:13:26Z") == 1795047206);               // build-5's time on GitHub
    CHECK(isoEpoch("2024-02-29T12:00:00Z") == 1709208000 && isoEpoch("2024-03-01T00:00:00Z") - isoEpoch("2024-02-28T00:00:00Z") == 2 * 86400);
    CHECK(isoEpoch("2026-11-19 00:13:26Z") == 0 && isoEpoch("2026-11-19T00:13:26") == 0 && isoEpoch("2026-13-19T00:13:26Z") == 0 && isoEpoch("2026-11-19T00:13:26+01:00") == 0 && isoEpoch("") == 0);
    CHECK(compileEpoch("Nov 22 2026 21:05:19") == isoEpoch("2026-11-22T21:05:19Z") && compileEpoch("Jan  1 2027 00:00:00") == isoEpoch("2027-01-01T00:00:00Z"));
    CHECK(compileEpoch(nullptr) == 0 && compileEpoch("garbage") == 0 && compileEpoch("Xyz 22 2026 21:05:19") == 0);
    const long long built = isoEpoch("2026-11-22T21:05:19Z");
    // numbered against numbered: the numbers decide, whatever the clocks say
    CHECK(olderRelease("build-7", "build-5", 0, "2030-01-01T00:00:00Z"));
    CHECK(!olderRelease("build-5", "build-7", built, "2020-01-01T00:00:00Z"));
    CHECK(!olderRelease("build-5", "build-5", built, "2026-11-19T00:13:26Z"));   // same number, other file: offered (repair)
    // a launcher that is not a release: by time (the owner's case - built 22 Nov, newest release build-5 of 19 Nov)
    CHECK(olderRelease("", "build-5", built, "2026-11-19T00:13:26Z"));
    CHECK(!olderRelease("", "build-6", built, "2026-11-23T10:00:00Z"));          // a release made after this build is an update
    // nothing to go by: not called older (offered as before)
    CHECK(!olderRelease("", "build-5", 0, "2026-11-19T00:13:26Z"));
    CHECK(!olderRelease("", "build-5", built, "") && !olderRelease("", "build-5", built, "yesterday"));
    CHECK(olderRelease("v0.22.236_1", "build-5", built, "2026-11-19T00:13:26Z") && !olderRelease("v0.22.236_1", "build-5", built, "2026-12-01T00:00:00Z"));
    printf(fails ? "%d FAILED\n" : "PASS: release order - build numbers, release time against build time, unreadable input\n", fails);
    return fails ? 1 : 0;
}
