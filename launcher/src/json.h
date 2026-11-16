// Minimal JSON reader/writer for the launcher's message bridge (UTF-8 strings).
#pragma once
#include <string>
#include <vector>
#include <utility>
#include <cstdio>
#include <cstdlib>

namespace json {

struct Value {
    enum Type { Null, Bool, Number, String, Array, Object } type = Null;
    bool b = false;
    double n = 0;
    std::string s;
    std::vector<Value> a;
    std::vector<std::pair<std::string, Value>> o;

    const Value *get(const char *key) const {
        if (type != Object) return nullptr;
        for (auto &kv : o) if (kv.first == key) return &kv.second;
        return nullptr;
    }
    std::string str(const char *key, const std::string &def = "") const {
        const Value *v = get(key);
        return v && v->type == String ? v->s : def;
    }
    bool boolean(const char *key, bool def = false) const {
        const Value *v = get(key);
        return v && v->type == Bool ? v->b : def;
    }
};

class Parser {
public:
    explicit Parser(const std::string &t) : t_(t) {}
    bool parse(Value &out) { ws(); if (!value(out, 0)) return false; ws(); return i_ == t_.size(); }
private:
    const std::string &t_;
    size_t i_ = 0;
    void ws() { while (i_ < t_.size() && (t_[i_] == ' ' || t_[i_] == '\t' || t_[i_] == '\n' || t_[i_] == '\r')) ++i_; }
    bool lit(const char *w) { size_t k = 0; while (w[k]) { if (i_ + k >= t_.size() || t_[i_ + k] != w[k]) return false; ++k; } i_ += k; return true; }
    static void put(std::string &s, unsigned cp) {
        if (cp < 0x80) s += (char)cp;
        else if (cp < 0x800) { s += (char)(0xC0 | (cp >> 6)); s += (char)(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) { s += (char)(0xE0 | (cp >> 12)); s += (char)(0x80 | ((cp >> 6) & 0x3F)); s += (char)(0x80 | (cp & 0x3F)); }
        else { s += (char)(0xF0 | (cp >> 18)); s += (char)(0x80 | ((cp >> 12) & 0x3F)); s += (char)(0x80 | ((cp >> 6) & 0x3F)); s += (char)(0x80 | (cp & 0x3F)); }
    }
    bool hex4(unsigned &v) {
        if (i_ + 4 > t_.size()) return false;
        v = 0;
        for (int k = 0; k < 4; ++k) {
            char c = t_[i_++]; v <<= 4;
            if (c >= '0' && c <= '9') v |= c - '0'; else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10; else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10; else return false;
        }
        return true;
    }
    bool string(std::string &s) {
        if (i_ >= t_.size() || t_[i_] != '"') return false;
        ++i_;
        while (i_ < t_.size()) {
            char c = t_[i_++];
            if (c == '"') return true;
            if ((unsigned char)c < 0x20) return false;
            if (c != '\\') { s += c; continue; }
            if (i_ >= t_.size()) return false;
            char e = t_[i_++];
            switch (e) {
            case '"': s += '"'; break; case '\\': s += '\\'; break; case '/': s += '/'; break;
            case 'b': s += '\b'; break; case 'f': s += '\f'; break; case 'n': s += '\n'; break;
            case 'r': s += '\r'; break; case 't': s += '\t'; break;
            case 'u': {
                unsigned cp; if (!hex4(cp)) return false;
                if (cp >= 0xD800 && cp < 0xDC00) {
                    unsigned lo; if (!lit("\\u") || !hex4(lo) || lo < 0xDC00 || lo > 0xDFFF) return false;
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                }
                put(s, cp); break;
            }
            default: return false;
            }
        }
        return false;
    }
    bool value(Value &v, int depth) {
        if (depth > 32 || i_ >= t_.size()) return false;
        char c = t_[i_];
        if (c == '{') {
            v.type = Value::Object; ++i_; ws();
            if (i_ < t_.size() && t_[i_] == '}') { ++i_; return true; }
            for (;;) {
                ws(); std::string k; if (!string(k)) return false; ws();
                if (i_ >= t_.size() || t_[i_] != ':') return false;
                ++i_; ws();
                Value child; if (!value(child, depth + 1)) return false;
                v.o.emplace_back(std::move(k), std::move(child)); ws();
                if (i_ < t_.size() && t_[i_] == ',') { ++i_; continue; }
                if (i_ < t_.size() && t_[i_] == '}') { ++i_; return true; }
                return false;
            }
        }
        if (c == '[') {
            v.type = Value::Array; ++i_; ws();
            if (i_ < t_.size() && t_[i_] == ']') { ++i_; return true; }
            for (;;) {
                ws(); Value child; if (!value(child, depth + 1)) return false;
                v.a.push_back(std::move(child)); ws();
                if (i_ < t_.size() && t_[i_] == ',') { ++i_; continue; }
                if (i_ < t_.size() && t_[i_] == ']') { ++i_; return true; }
                return false;
            }
        }
        if (c == '"') { v.type = Value::String; return string(v.s); }
        if (lit("true")) { v.type = Value::Bool; v.b = true; return true; }
        if (lit("false")) { v.type = Value::Bool; v.b = false; return true; }
        if (lit("null")) { v.type = Value::Null; return true; }
        size_t st = i_;
        if (t_[i_] == '-') ++i_;
        while (i_ < t_.size() && ((t_[i_] >= '0' && t_[i_] <= '9') || t_[i_] == '.' || t_[i_] == 'e' || t_[i_] == 'E' || t_[i_] == '+' || t_[i_] == '-')) ++i_;
        if (i_ == st) return false;
        v.type = Value::Number; v.n = strtod(t_.substr(st, i_ - st).c_str(), nullptr);
        return true;
    }
};

inline bool parse(const std::string &text, Value &out) { Parser p(text); return p.parse(out); }

// Writer: builds compact JSON. Strings are UTF-8.
inline std::string quote(const std::string &s) {
    std::string r = "\"";
    for (unsigned char c : s) {
        switch (c) {
        case '"': r += "\\\""; break; case '\\': r += "\\\\"; break;
        case '\n': r += "\\n"; break; case '\r': r += "\\r"; break; case '\t': r += "\\t"; break;
        default:
            if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); r += b; }
            else r += (char)c;
        }
    }
    return r + "\"";
}

class Writer {
public:
    Writer &beginObject() { sep(); out_ += '{'; first_.push_back(true); return *this; }
    Writer &endObject() { out_ += '}'; first_.pop_back(); return *this; }
    Writer &beginArray() { sep(); out_ += '['; first_.push_back(true); return *this; }
    Writer &endArray() { out_ += ']'; first_.pop_back(); return *this; }
    Writer &key(const std::string &k) { sep(); out_ += quote(k); out_ += ':'; pendingKey_ = true; return *this; }
    Writer &str(const std::string &v) { sep(); out_ += quote(v); return *this; }
    Writer &num(double v) { sep(); char b[64]; snprintf(b, sizeof b, "%.17g", v); out_ += b; return *this; }
    Writer &integer(long long v) { sep(); out_ += std::to_string(v); return *this; }
    Writer &boolean(bool v) { sep(); out_ += v ? "true" : "false"; return *this; }
    Writer &null() { sep(); out_ += "null"; return *this; }
    Writer &raw(const std::string &json) { sep(); out_ += json; return *this; }
    // Convenience pairs.
    Writer &kv(const std::string &k, const std::string &v) { return key(k).str(v); }
    Writer &kv(const std::string &k, const char *v) { return key(k).str(v); }
    Writer &kv(const std::string &k, bool v) { return key(k).boolean(v); }
    Writer &kvInt(const std::string &k, long long v) { return key(k).integer(v); }
    const std::string &text() const { return out_; }
private:
    std::string out_;
    std::vector<bool> first_;
    bool pendingKey_ = false;
    void sep() {
        if (pendingKey_) { pendingKey_ = false; return; }
        if (!first_.empty()) { if (!first_.back()) out_ += ','; first_.back() = false; }
    }
};

} // namespace json
