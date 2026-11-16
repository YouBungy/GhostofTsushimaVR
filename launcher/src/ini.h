// gotvr.ini reader / minimal patcher. Pure byte-level logic (no Win32), so it is tested on Linux too.
//
// Rules (CLAUDE_HANDOFF.md / OWNER_REQUIREMENTS.md):
//  - Read the [gotvr] section the way GetPrivateProfileString does: section and key names are case-insensitive,
//    the first occurrence wins, the value is the text after '=' with surrounding blanks removed (no inline comments).
//  - A save patches ONLY the changed keys. Every other byte (comments, order, blank lines, unknown keys, other sections,
//    calibration, newline style) stays exactly as it was.
//  - A managed key that appears more than once in [gotvr] is ambiguous: the save is rejected, nothing is guessed.
//  - A key that is missing is appended at the end of the [gotvr] section.
#pragma once
#include <string>
#include <vector>
#include <map>
#include <cctype>

namespace ini {

struct Occurrence {
    std::string value;     // trimmed, as GetPrivateProfileString would return it (outer quotes removed)
    size_t valueBegin = 0; // byte range of the raw value text on its line (after '=', before the line break)
    size_t valueEnd = 0;
};

struct Section {
    bool found = false;
    size_t endOfLastContentLine = 0; // byte offset just after the last non-blank line of the section (incl. its newline)
    bool lastLineHasNewline = true;
    std::map<std::string, std::vector<Occurrence>> keys; // lowercase key -> occurrences in file order
    std::vector<std::string> order;                      // lowercase keys in first-seen order
    std::map<std::string, std::string> spelling;         // lowercase -> key as written
};

inline std::string lower(std::string s) { for (char &c : s) c = (char)tolower((unsigned char)c); return s; }
inline bool blank(char c) { return c == ' ' || c == '\t'; }

inline std::string newlineOf(const std::string &t) {
    size_t p = t.find('\n');
    if (p != std::string::npos && p > 0 && t[p - 1] == '\r') return "\r\n";
    if (p != std::string::npos) return "\n";
    return "\r\n"; // Windows default for a new or single-line file
}

// Parse one section (default "gotvr").
inline Section read(const std::string &t, const std::string &want = "gotvr") {
    Section sec;
    bool in = false;
    size_t pos = 0;
    // A UTF-8 BOM before the first line is skipped (GetPrivateProfile tolerates it).
    if (t.size() >= 3 && (unsigned char)t[0] == 0xEF && (unsigned char)t[1] == 0xBB && (unsigned char)t[2] == 0xBF) pos = 3;
    while (pos < t.size()) {
        size_t eol = t.find('\n', pos);
        bool hasNl = eol != std::string::npos;
        size_t lineEnd = hasNl ? eol : t.size();          // excludes '\n'
        size_t contentEnd = lineEnd;
        if (contentEnd > pos && t[contentEnd - 1] == '\r') --contentEnd; // excludes '\r'
        size_t next = hasNl ? eol + 1 : t.size();

        size_t a = pos; while (a < contentEnd && blank(t[a])) ++a;
        size_t b = contentEnd; while (b > a && blank(t[b - 1])) --b;
        if (a < b && t[a] == '[') {
            size_t close = t.find(']', a);
            std::string name = (close != std::string::npos && close < b) ? t.substr(a + 1, close - a - 1) : std::string();
            size_t n0 = 0, n1 = name.size();
            while (n0 < n1 && blank(name[n0])) ++n0;
            while (n1 > n0 && blank(name[n1 - 1])) --n1;
            name = lower(name.substr(n0, n1 - n0));
            if (in) in = false; // leaving the wanted section (a repeated header re-enters below)
            if (name == want) { in = true; sec.found = true; sec.endOfLastContentLine = next; sec.lastLineHasNewline = hasNl; }
        } else if (in) {
            if (a < b) { sec.endOfLastContentLine = next; sec.lastLineHasNewline = hasNl; }
            if (a < b && t[a] != ';' && t[a] != '#') {
                size_t eq = t.find('=', a);
                if (eq != std::string::npos && eq < b) {
                    size_t k1 = eq; while (k1 > a && blank(t[k1 - 1])) --k1;
                    std::string key = t.substr(a, k1 - a);
                    if (!key.empty()) {
                        size_t v0 = eq + 1; while (v0 < b && blank(t[v0])) ++v0;
                        Occurrence o;
                        o.valueBegin = eq + 1; o.valueEnd = contentEnd;
                        std::string v = t.substr(v0, b - v0);
                        if (v.size() >= 2 && ((v.front() == '"' && v.back() == '"') || (v.front() == '\'' && v.back() == '\''))) v = v.substr(1, v.size() - 2);
                        o.value = v;
                        std::string lk = lower(key);
                        if (!sec.keys.count(lk)) { sec.order.push_back(lk); sec.spelling[lk] = key; }
                        sec.keys[lk].push_back(o);
                    }
                }
            }
        }
        pos = next;
    }
    return sec;
}

inline bool validKey(const std::string &k) {
    if (k.empty() || k.size() > 96) return false;
    for (char c : k) if (!(isalnum((unsigned char)c) || c == '_' || c == '.' || c == '-')) return false;
    return true;
}
inline bool validValue(const std::string &v) {
    if (v.size() > 4096) return false;
    for (unsigned char c : v) if (c < 0x20 || c > 0x7E) return false; // printable ASCII: the mod reads ANSI with GetPrivateProfile
    if (!v.empty() && (blank(v.front()) || blank(v.back()))) return false;
    return true;
}

struct PatchResult {
    bool ok = false;
    std::string text;
    std::string error;           // human-readable
    std::string code;            // machine code: duplicate | invalid | nosection
    std::vector<std::string> changed, appended, duplicates;
};

// patches: key -> new value. Keys compare case-insensitively against the file.
inline PatchResult patch(const std::string &t, const std::vector<std::pair<std::string, std::string>> &patches, const std::string &section = "gotvr") {
    PatchResult r;
    Section sec = read(t, lower(section));
    if (!sec.found) { r.code = "nosection"; r.error = "The file has no [" + section + "] section."; return r; }
    struct Edit { size_t b, e; std::string with; };
    std::vector<Edit> edits;
    std::string appendText;
    std::string nl = newlineOf(t);
    for (auto &p : patches) {
        if (!validKey(p.first)) { r.code = "invalid"; r.error = "Invalid setting name: " + p.first; return r; }
        if (!validValue(p.second)) { r.code = "invalid"; r.error = "Invalid value for " + p.first + "."; return r; }
        std::string lk = lower(p.first);
        auto it = sec.keys.find(lk);
        if (it != sec.keys.end() && it->second.size() > 1) r.duplicates.push_back(p.first);
    }
    if (!r.duplicates.empty()) {
        r.code = "duplicate";
        r.error = "The file lists these settings more than once in [" + section + "], so the launcher will not guess which line to change:";
        for (auto &d : r.duplicates) r.error += " " + d;
        return r;
    }
    for (auto &p : patches) {
        std::string lk = lower(p.first);
        auto it = sec.keys.find(lk);
        if (it != sec.keys.end()) {
            const Occurrence &o = it->second[0];
            if (o.value == p.second) continue; // already that value: no byte changes
            edits.push_back({o.valueBegin, o.valueEnd, p.second});
            r.changed.push_back(p.first);
        } else {
            appendText += p.first + "=" + p.second + nl;
            r.appended.push_back(p.first);
        }
    }
    // Apply value edits from the back so earlier offsets stay valid.
    std::string out = t;
    std::vector<Edit> sorted = edits;
    for (size_t i = 0; i < sorted.size(); ++i) for (size_t j = i + 1; j < sorted.size(); ++j) if (sorted[j].b > sorted[i].b) std::swap(sorted[i], sorted[j]);
    size_t insertAt = sec.endOfLastContentLine;
    for (auto &e : sorted) {
        out.replace(e.b, e.e - e.b, e.with);
        if (e.b < insertAt) insertAt = insertAt + e.with.size() - (e.e - e.b);
    }
    if (!appendText.empty()) {
        if (!sec.lastLineHasNewline) appendText = nl + appendText;
        out.insert(insertAt, appendText);
    }
    r.ok = true; r.text = out;
    return r;
}


// Every key in file order, with the comment lines directly above it (its help text) and the topic heading it sits under.
// Topic headings are comment banners:  ; =====  /  ; TITLE  /  ; =====  (as in the owner's organized gotvr.ini).
struct Entry { std::string section, key, value, comment, topic; int count = 1; };
inline std::vector<Entry> entries(const std::string &t) {
    std::vector<Entry> out;
    std::map<std::string, size_t> first; // section\nkey -> index of first occurrence
    std::string section, topic, pending;
    bool banner = false;
    size_t pos = 0;
    if (t.size() >= 3 && (unsigned char)t[0] == 0xEF && (unsigned char)t[1] == 0xBB && (unsigned char)t[2] == 0xBF) pos = 3;
    while (pos < t.size()) {
        size_t eol = t.find('\n', pos);
        size_t lineEnd = eol == std::string::npos ? t.size() : eol;
        size_t next = eol == std::string::npos ? t.size() : eol + 1;
        size_t a = pos, b = lineEnd;
        if (b > a && t[b - 1] == '\r') --b;
        while (a < b && blank(t[a])) ++a;
        while (b > a && blank(t[b - 1])) --b;
        pos = next;
        if (a == b) { pending.clear(); continue; }
        if (t[a] == ';' || t[a] == '#') {
            size_t c = a + 1; while (c < b && blank(t[c])) ++c;
            std::string text = t.substr(c, b - c);
            bool rule = text.size() >= 8 && text.find_first_not_of("=-") == std::string::npos;
            if (rule) { banner = !banner; pending.clear(); continue; }
            if (banner) { topic = text; continue; }
            if (!pending.empty()) pending += "\n";
            pending += text;
            continue;
        }
        if (t[a] == '[') {
            size_t close = t.find(']', a);
            section = close != std::string::npos && close < b ? t.substr(a + 1, close - a - 1) : std::string();
            topic.clear(); pending.clear(); banner = false;
            continue;
        }
        size_t eq = t.find('=', a);
        if (eq == std::string::npos || eq >= b) { pending.clear(); continue; }
        size_t k1 = eq; while (k1 > a && blank(t[k1 - 1])) --k1;
        std::string key = t.substr(a, k1 - a);
        if (key.empty()) { pending.clear(); continue; }
        size_t v0 = eq + 1; while (v0 < b && blank(t[v0])) ++v0;
        std::string v = t.substr(v0, b - v0);
        if (v.size() >= 2 && ((v.front() == '"' && v.back() == '"') || (v.front() == '\'' && v.back() == '\''))) v = v.substr(1, v.size() - 2);
        std::string id = lower(section) + "\n" + lower(key);
        auto it = first.find(id);
        if (it != first.end()) { out[it->second].count++; pending.clear(); continue; }
        first[id] = out.size();
        Entry e; e.section = section; e.key = key; e.value = v; e.comment = pending; e.topic = topic;
        out.push_back(e);
        pending.clear();
    }
    return out;
}

} // namespace ini
