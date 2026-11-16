// Offline tests for the gotvr.ini patcher (runs on Linux against COPIES of real INIs).
#include "../src/ini.h"
#include <cstdio>
#include <fstream>
#include <sstream>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)
static std::string slurp(const char *p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static std::string val(const std::string &t, const char *k) { auto s = ini::read(t); auto it = s.keys.find(k); return it == s.keys.end() ? "<none>" : it->second[0].value; }

int main(int argc, char **argv) {
    for (int a = 1; a < argc; ++a) {
        std::string t = slurp(argv[a]);
        CHECK(!t.empty());
        ini::Section s = ini::read(t);
        if (!s.found) continue; // the patch checks below need a [gotvr] file
        printf("%s: %zu keys in [gotvr], newline %s\n", argv[a], s.order.size(), ini::newlineOf(t) == "\r\n" ? "CRLF" : "LF");
        // [controls] keys must not leak into [gotvr]
        ini::Section c = ini::read(t, "controls");
        for (auto &k : c.order) if (s.keys.count(k)) printf("  note: %s is in both sections\n", k.c_str());
        // 1. no-op patch (same values) changes nothing
        auto r0 = ini::patch(t, {{"xr", val(t, "xr")}, {"render_size", val(t, "render_size")}});
        CHECK(r0.ok && r0.text == t && r0.changed.empty());
        // 2. one change -> exactly that line differs, everything else byte-identical
        std::string old = val(t, "render_size");
        std::string nv = old == "2560" ? "2304" : "2560";
        auto r1 = ini::patch(t, {{"render_size", nv}});
        CHECK(r1.ok); CHECK(val(r1.text, "render_size") == nv);
        CHECK(r1.text.size() == t.size() - old.size() + nv.size());
        size_t p = t.find("\nrender_size=" + old);
        CHECK(p != std::string::npos);
        CHECK(r1.text.substr(0, p) == t.substr(0, p));
        CHECK(r1.text.substr(p + 13 + nv.size()) == t.substr(p + 13 + old.size()));
        // all other keys unchanged
        ini::Section s1 = ini::read(r1.text);
        for (auto &k : s.order) if (k != "render_size") CHECK(s1.keys[k][0].value == s.keys[k][0].value);
        // 3. revert gives back the original bytes
        auto r2 = ini::patch(r1.text, {{"render_size", old}});
        CHECK(r2.ok && r2.text == t);
        // 4. missing key appended inside [gotvr] (before [controls]) with the file's newline style
        auto r3 = ini::patch(t, {{"launcher_test_key", "1"}});
        CHECK(r3.ok && r3.appended.size() == 1);
        CHECK(val(r3.text, "launcher_test_key") == "1");
        CHECK(ini::read(r3.text, "controls").keys.count("launcher_test_key") == 0);
        CHECK(r3.text.find("launcher_test_key=1" + ini::newlineOf(t)) != std::string::npos);
        CHECK(r3.text.size() == t.size() + 19 + ini::newlineOf(t).size());
        // 5. mode change: three keys at once
        auto r4 = ini::patch(t, {{"xr", "4"}, {"vr_same_frame", "1"}, {"vr_afw", "0"}});
        CHECK(r4.ok && val(r4.text, "vr_same_frame") == "1" && val(r4.text, "vr_afw") == "0");
        // 6. invalid values rejected
        CHECK(!ini::patch(t, {{"xr", "4\r\nevil=1"}}).ok);
        CHECK(!ini::patch(t, {{"bad key", "1"}}).ok);
    }
    // 7. duplicates rejected; case-insensitive; LF file; no trailing newline; values with spaces around '='
    std::string d = "; c\n[GoTVR]\nXR = 2\nfoo=1\nfoo=2\n\n[controls]\nxr=9";
    CHECK(val(d, "xr") == "2");
    auto rd = ini::patch(d, {{"foo", "3"}});
    CHECK(!rd.ok && rd.code == "duplicate");
    auto rx = ini::patch(d, {{"xr", "4"}});
    CHECK(rx.ok && rx.text == "; c\n[GoTVR]\nXR =4\nfoo=1\nfoo=2\n\n[controls]\nxr=9");
    auto ra = ini::patch(d, {{"bar", "1"}});
    CHECK(ra.ok && ra.text == "; c\n[GoTVR]\nXR = 2\nfoo=1\nfoo=2\nbar=1\n\n[controls]\nxr=9");
    std::string e = "[gotvr]\r\nxr=4";
    auto re = ini::patch(e, {{"vr_afw", "1"}});
    CHECK(re.ok && re.text == "[gotvr]\r\nxr=4\r\nvr_afw=1\r\n");
    CHECK(!ini::patch("[other]\nx=1\n", {{"xr", "1"}}).ok);
    // 8. entries(): sections, comments, topics, duplicate counts
    {
        std::string x = "; head\n[gotvr]\n; ==========\n; MODE\n; ==========\n; help for xr\nxr=4\n\nfoo=1\nfoo=2\n[controls]\n; ctl help\nxr=9\n";
        auto es = ini::entries(x);
        CHECK(es.size() == 3);
        CHECK(es[0].section == "gotvr" && es[0].key == "xr" && es[0].value == "4" && es[0].comment == "help for xr" && es[0].topic == "MODE");
        CHECK(es[1].key == "foo" && es[1].count == 2 && es[1].comment.empty());
        CHECK(es[2].section == "controls" && es[2].value == "9" && es[2].comment == "ctl help" && es[2].topic.empty());
        auto rc = ini::patch(x, {{"xr", "8"}}, "controls");
        CHECK(rc.ok && val(rc.text, "xr") == "4" && ini::read(rc.text, "controls").keys["xr"][0].value == "8");
    }
    for (int a = 1; a < argc; ++a) {
        std::string t = slurp(argv[a]); auto es = ini::entries(t); int topics = 0; std::string last;
        for (auto &e : es) if (e.topic != last) { last = e.topic; ++topics; }
        printf("%s: %zu entries, %d topic runs\n", argv[a], es.size(), topics);
    }
    printf(fails ? "%d FAILED\n" : "all ini tests passed\n", fails);
    return fails != 0;
}
