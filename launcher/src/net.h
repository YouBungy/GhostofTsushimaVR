// HTTPS downloads (WinHTTP). Each caller selects a restricted family of download hosts.
#pragma once
#include "win.h"
#include <winhttp.h>
#include <functional>
#include <cwctype>

namespace net {

enum class Hosts { GitHub, WebView2 };

inline bool allowedHost(const std::wstring &host, Hosts family = Hosts::GitHub) {
    if (family == Hosts::WebView2) {
        // The official Evergreen bootstrapper link and Microsoft's delivery CDN.
        std::wstring name = host;
        for (auto &c : name) c = (wchar_t)towlower(c);
        const std::wstring suffix = L".dl.delivery.mp.microsoft.com";
        return name == L"go.microsoft.com" || name == L"download.microsoft.com" ||
            (name.size() > suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0);
    }
    static const wchar_t *ok[] = {L"api.github.com", L"github.com", L"objects.githubusercontent.com", L"release-assets.githubusercontent.com"};
    for (auto h : ok) if (!_wcsicmp(host.c_str(), h)) return true;
    return false;
}

struct Result { bool ok = false; DWORD status = 0; std::string error; std::string body; };

// GET url. If toFile is non-empty the body streams into that file (and body stays empty).
// Redirects are followed manually so every hop is checked against allowedHost().
inline Result get(std::wstring url, const std::wstring &toFile = L"", unsigned long long maxBytes = 512ull << 20,
                  const std::function<void(unsigned long long, unsigned long long)> &progress = nullptr,
                  Hosts hosts = Hosts::GitHub) {
    Result r;
    HINTERNET s = WinHttpOpen(L"GoTVRLauncher/0.2", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) s = WinHttpOpen(L"GoTVRLauncher/0.2", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) { r.error = "Windows networking (WinHTTP) is unavailable."; return r; }
    WinHttpSetTimeouts(s, 10000, 15000, 30000, 60000);
    for (int hop = 0; hop < 6; ++hop) {
        URL_COMPONENTS u = {sizeof u};
        wchar_t host[256] = {}, path[4096] = {};
        u.lpszHostName = host; u.dwHostNameLength = 256; u.lpszUrlPath = path; u.dwUrlPathLength = 4096;
        wchar_t extra[4096] = {}; u.lpszExtraInfo = extra; u.dwExtraInfoLength = 4096;
        if (!WinHttpCrackUrl(url.c_str(), 0, 0, &u) || u.nScheme != INTERNET_SCHEME_HTTPS) { r.error = "Refused a non-HTTPS address."; break; }
        if (!allowedHost(host, hosts)) { r.error = "Refused a download from an unexpected host (" + win::utf8(host) + ")."; break; }
        HINTERNET c = WinHttpConnect(s, host, u.nPort, 0);
        std::wstring full = std::wstring(path) + extra;
        HINTERNET q = c ? WinHttpOpenRequest(c, L"GET", full.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : nullptr;
        if (!q) { if (c) WinHttpCloseHandle(c); r.error = "Could not open the connection."; break; }
        DWORD noRedirect = WINHTTP_DISABLE_REDIRECTS;
        WinHttpSetOption(q, WINHTTP_OPTION_DISABLE_FEATURE, &noRedirect, sizeof noRedirect);
        std::wstring headers = hosts == Hosts::GitHub ?
            L"Accept: application/vnd.github+json, application/octet-stream\r\nX-GitHub-Api-Version: 2022-11-28\r\n" :
            L"Accept: application/octet-stream\r\n";
        bool sent = WinHttpSendRequest(q, headers.c_str(), (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(q, nullptr);
        if (!sent) { r.error = "No answer from " + win::utf8(host) + " (offline or blocked?)."; WinHttpCloseHandle(q); WinHttpCloseHandle(c); break; }
        DWORD status = 0, sz = sizeof status;
        WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz, WINHTTP_NO_HEADER_INDEX);
        r.status = status;
        if (status == 301 || status == 302 || status == 303 || status == 307 || status == 308) {
            wchar_t loc[8192] = {}; DWORD ls = sizeof loc;
            bool have = WinHttpQueryHeaders(q, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX, loc, &ls, WINHTTP_NO_HEADER_INDEX);
            WinHttpCloseHandle(q); WinHttpCloseHandle(c);
            if (!have) { r.error = "A redirect without a location."; break; }
            url = loc; continue;
        }
        unsigned long long total = 0;
        { wchar_t cl[64] = {}; DWORD cs = sizeof cl; if (WinHttpQueryHeaders(q, WINHTTP_QUERY_CONTENT_LENGTH, WINHTTP_HEADER_NAME_BY_INDEX, cl, &cs, WINHTTP_NO_HEADER_INDEX)) total = _wcstoui64(cl, nullptr, 10); }
        if (status != 200) {
            const std::string provider = hosts == Hosts::GitHub ? "GitHub" : "Microsoft";
            r.error = status == 403 || status == 429 ? provider + " refused the request. Try again in a few minutes." : provider + " answered HTTP " + std::to_string(status) + ".";
            WinHttpCloseHandle(q); WinHttpCloseHandle(c); break;
        }
        if (total > maxBytes) { r.error = "The download is larger than expected."; WinHttpCloseHandle(q); WinHttpCloseHandle(c); break; }
        HANDLE f = INVALID_HANDLE_VALUE;
        if (!toFile.empty()) {
            win::makeDirs(win::parent(toFile));
            f = CreateFileW(toFile.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (f == INVALID_HANDLE_VALUE) { r.error = "Cannot write the download file."; WinHttpCloseHandle(q); WinHttpCloseHandle(c); break; }
        }
        unsigned long long got = 0; bool ok = true;
        std::vector<char> buf(1 << 16);
        for (;;) {
            DWORD n = 0;
            if (!WinHttpReadData(q, buf.data(), (DWORD)buf.size(), &n)) { ok = false; r.error = "The download was interrupted."; break; }
            if (!n) break;
            got += n;
            if (got > maxBytes) { ok = false; r.error = "The download is larger than expected."; break; }
            if (f != INVALID_HANDLE_VALUE) { DWORD w = 0; if (!WriteFile(f, buf.data(), n, &w, nullptr) || w != n) { ok = false; r.error = "Cannot write the download (disk full?)."; break; } }
            else r.body.append(buf.data(), n);
            if (progress) progress(got, total);
        }
        if (f != INVALID_HANDLE_VALUE) { CloseHandle(f); if (!ok) DeleteFileW(toFile.c_str()); }
        if (ok && total && got != total) { ok = false; r.error = "The download ended early."; if (!toFile.empty()) DeleteFileW(toFile.c_str()); }
        WinHttpCloseHandle(q); WinHttpCloseHandle(c);
        r.ok = ok;
        break;
    }
    WinHttpCloseHandle(s);
    if (!r.ok && r.error.empty()) r.error = "Too many redirects.";
    return r;
}

} // namespace net
