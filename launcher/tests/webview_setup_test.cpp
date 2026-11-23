// No launcher/game UI or actual installation. The process fixture only starts this test
// executable as a harmless child. --verify-download checks Microsoft's real signed file
// without ever running it; it is intentionally excluded from the offline test suite.
#include "../src/webview_setup.h"
#include <cstdio>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static HRESULT versionResult = S_OK;
static const wchar_t *versionText = nullptr;
static HRESULT STDAPICALLTYPE fakeVersion(PCWSTR, LPWSTR *out) {
    *out = nullptr;
    if (versionText) {
        const size_t bytes = (wcslen(versionText) + 1) * sizeof(wchar_t);
        *out = (LPWSTR)CoTaskMemAlloc(bytes); memcpy(*out, versionText, bytes);
    }
    return versionResult;
}

int wmain(int argc, wchar_t **argv) {
    using namespace websetup;
    if (argc == 3 && !wcscmp(argv[1], L"/silent") && !wcscmp(argv[2], L"/install")) {
        wchar_t mode[32] = {}; GetEnvironmentVariableW(L"GOTVR_WEBVIEW_FIXTURE", mode, 32);
        if (!wcscmp(mode, L"timeout")) Sleep(300);
        if (!wcscmp(mode, L"reboot")) return ERROR_SUCCESS_REBOOT_REQUIRED;
        return !wcscmp(mode, L"failure") ? 5 : 0;
    }
    const auto dir = win::join(win::exeDir(), L"webview fixture");
    win::makeDirs(dir);
    if (argc == 2 && !wcscmp(argv[1], L"--verify-download")) {
        const auto path = win::join(dir, L"MicrosoftEdgeWebview2Setup.exe");
        std::wstring error;
        if (!download(path, error)) { wprintf(L"Download verification failed: %ls\n", error.c_str()); return 1; }
        HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        CHECK(file != INVALID_HANDLE_VALUE);
        CHECK(microsoftSignature(path, file, error));
        // Write access is denied for the complete verify/launch window.
        HANDLE writer = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        CHECK(writer == INVALID_HANDLE_VALUE);
        if (writer != INVALID_HANDLE_VALUE) CloseHandle(writer);
        CloseHandle(file);
        std::string bytes; CHECK(win::readFile(path, bytes));
        printf("Official Microsoft bootstrapper: %llu bytes, sha256 %s, signature %s; NOT executed.\n",
               (unsigned long long)bytes.size(), win::sha256(bytes).c_str(), fails ? "FAILED" : "verified");
        if (!error.empty()) wprintf(L"%ls\n", error.c_str());
        // A changed byte must not remain trusted.
        if (bytes.size() > 2048) bytes[2048] ^= 1;
        const auto tampered = win::join(dir, L"tampered.exe");
        CHECK(win::writeFileAtomic(tampered, bytes));
        file = CreateFileW(tampered.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        CHECK(!microsoftSignature(tampered, file, error));
        CloseHandle(file); DeleteFileW(tampered.c_str());
        return fails ? 1 : 0;
    }

    versionText = L"143.0.1.0";
    CHECK(detect(fakeVersion).state == State::Ready);
    versionText = nullptr; versionResult = HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    CHECK(detect(fakeVersion).state == State::Missing);
    versionResult = S_OK; CHECK(detect(fakeVersion).state == State::Missing);
    versionText = L""; CHECK(detect(fakeVersion).state == State::Missing);
    versionResult = E_ACCESSDENIED; CHECK(detect(fakeVersion).state == State::Error);
    CHECK(detect(nullptr).state == State::Error);

    int checks = 0, installs = 0;
    auto installOk = [&](std::wstring &) { ++installs; return true; };
    CHECK(ensure([] { return Detection{State::Ready}; }, installOk).ready);
    CHECK(installs == 0);
    CHECK(!ensure([] { return Detection{State::Error, E_ACCESSDENIED}; }, installOk).ready);
    CHECK(installs == 0);
    auto becomesReady = [&] { return Detection{++checks == 1 ? State::Missing : State::Ready}; };
    CHECK(ensure(becomesReady, installOk).ready);
    CHECK(installs == 1 && checks == 2);
    auto alwaysMissing = [] { return Detection{State::Missing}; };
    CHECK(!ensure(alwaysMissing, installOk).ready); // no false success / no automatic loop
    CHECK(installs == 2);
    auto offline = [](std::wstring &error) { error = L"offline"; return false; };
    CHECK(ensure(alwaysMissing, offline).error == L"offline");
    checks = 0;
    CHECK(ensure(becomesReady, offline).ready); // another installer finished meanwhile

    using net::Hosts;
    CHECK(net::allowedHost(L"go.microsoft.com", Hosts::WebView2));
    CHECK(net::allowedHost(L"download.microsoft.com", Hosts::WebView2));
    CHECK(net::allowedHost(L"msedge.sf.dl.delivery.mp.microsoft.com", Hosts::WebView2));
    CHECK(net::allowedHost(L"MSEDGE.SF.DL.DELIVERY.MP.MICROSOFT.COM", Hosts::WebView2));
    CHECK(!net::allowedHost(L"msedge.sf.dl.delivery.mp.microsoft.com.attacker.example", Hosts::WebView2));
    CHECK(!net::allowedHost(L"notgo.microsoft.com", Hosts::WebView2));
    CHECK(!net::allowedHost(L"github.com", Hosts::WebView2));
    CHECK(!net::allowedHost(L"go.microsoft.com")); // companion policy unchanged
    CHECK(net::allowedHost(L"github.com"));

    const auto unsignedPath = win::join(dir, L"unsigned.exe");
    CHECK(win::writeFileAtomic(unsignedPath, "MZ unsigned test"));
    HANDLE file = CreateFileW(unsignedPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    std::wstring error;
    CHECK(!microsoftSignature(unsignedPath, file, error));
    CHECK(!error.empty()); CloseHandle(file); DeleteFileW(unsignedPath.c_str());

    wchar_t own[32768]; GetModuleFileNameW(nullptr, own, 32768);
    const auto child = win::join(dir, L"fixture child.exe");
    CHECK(CopyFileW(own, child.c_str(), FALSE)); // executable path with spaces
    std::atomic<bool> cancelled{false};
    SetEnvironmentVariableW(L"GOTVR_WEBVIEW_FIXTURE", L"success");
    CHECK(runInstaller(child, cancelled, error, 10000));
    SetEnvironmentVariableW(L"GOTVR_WEBVIEW_FIXTURE", L"failure");
    CHECK(!runInstaller(child, cancelled, error, 10000)); CHECK(error.find(L"0x00000005") != std::wstring::npos);
    SetEnvironmentVariableW(L"GOTVR_WEBVIEW_FIXTURE", L"reboot");
    CHECK(runInstaller(child, cancelled, error, 10000));
    SetEnvironmentVariableW(L"GOTVR_WEBVIEW_FIXTURE", L"timeout");
    CHECK(!runInstaller(child, cancelled, error, 1)); CHECK(error.find(L"longer") != std::wstring::npos);
    cancelled = true;
    CHECK(!runInstaller(child, cancelled, error, 10000)); CHECK(error.find(L"closed") != std::wstring::npos);
    SetEnvironmentVariableW(L"GOTVR_WEBVIEW_FIXTURE", nullptr);
    Sleep(350); DeleteFileW(child.c_str()); RemoveDirectoryW(dir.c_str());
    printf("WebView2 setup: %s (detection, one-shot setup, recheck, host isolation, signature rejection, process success/failure/timeout/close).\n", fails ? "FAILED" : "PASS");
    return fails ? 1 : 0;
}
