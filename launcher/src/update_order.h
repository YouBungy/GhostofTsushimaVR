// Is the newest release on GitHub older than the launcher that is running? (owner, 22 Nov 2026: "obviously skip an older release")
// The update check used to compare checksums only, so a launcher newer than the published one was told an update was out, and
// taking it put the older release in its place.
//  - Releases are numbered by the release workflow (build-N). Between two numbered builds the numbers decide: a lower number is older.
//    The same number with a different file is still offered (it repairs a changed or damaged file).
//  - A launcher that is not a release (built by hand, no number) is compared by time: when it was built against when the release
//    was published ("published" in latest.json, UTC). A release published before this launcher was built is older.
//  - Anything that cannot be read (no time, an unknown tag form) is not called older: the release is offered as before.
// No Windows headers here: tests/update_order_test.cpp runs anywhere.
#pragma once
#include <string>
#include <cstdio>

namespace update {

// "build-12" -> 12; anything else -> -1
inline long long buildNumber(const std::string &tag) {
    if (tag.size() < 7 || tag.size() > 15 || tag.compare(0, 6, "build-") != 0) return -1;
    long long n = 0;
    for (size_t i = 6; i < tag.size(); ++i) { if (tag[i] < '0' || tag[i] > '9') return -1; n = n * 10 + (tag[i] - '0'); }
    return n;
}

// Days from 1970-01-01 to a proleptic Gregorian date (Howard Hinnant's days_from_civil).
inline long long daysFromCivil(long long y, unsigned m, unsigned d) {
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}

// "2026-11-19T00:13:26Z" (UTC, as tools/ci_release.sh writes it) -> seconds since 1970; 0 when it is not that form.
inline long long isoEpoch(const std::string &s) {
    int Y = 0, M = 0, D = 0, h = 0, m = 0, sec = 0; char z = 0;
    if (s.size() != 20 || std::sscanf(s.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d%c", &Y, &M, &D, &h, &m, &sec, &z) != 7 || z != 'Z') return 0;
    if (Y < 2020 || Y > 2200 || M < 1 || M > 12 || D < 1 || D > 31 || h < 0 || h > 23 || m < 0 || m > 59 || sec < 0 || sec > 60) return 0;
    return daysFromCivil(Y, (unsigned)M, (unsigned)D) * 86400 + h * 3600 + m * 60 + sec;
}

// __DATE__ " " __TIME__ ("Nov 22 2026 21:05:19") -> seconds since 1970, read as UTC (a build machine's own zone is at most a day off).
inline long long compileEpoch(const char *dateTime) {
    char mon[4] = {0}; int D = 0, Y = 0, h = 0, m = 0, sec = 0;
    if (!dateTime || std::sscanf(dateTime, "%3s %d %d %d:%d:%d", mon, &D, &Y, &h, &m, &sec) != 6) return 0;
    static const char names[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    int M = 0; for (int i = 0; i < 12; ++i) if (mon[0] == names[i * 3] && mon[1] == names[i * 3 + 1] && mon[2] == names[i * 3 + 2]) M = i + 1;
    if (!M || Y < 2020 || Y > 2200 || D < 1 || D > 31) return 0;
    return daysFromCivil(Y, (unsigned)M, (unsigned)D) * 86400 + h * 3600 + m * 60 + sec;
}

// currentTag: this launcher's release tag ("" when it is not a release). builtAt: when this launcher was built (0 = not known).
inline bool olderRelease(const std::string &currentTag, const std::string &latestTag, long long builtAt, const std::string &published) {
    const long long mine = buildNumber(currentTag), theirs = buildNumber(latestTag);
    if (mine >= 0 && theirs >= 0) return theirs < mine;
    const long long at = isoEpoch(published);
    return builtAt > 0 && at > 0 && at < builtAt;
}

} // namespace update
