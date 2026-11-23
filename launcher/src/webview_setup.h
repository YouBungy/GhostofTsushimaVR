// First-run WebView2 prerequisite. No game files/settings and no administrative relaunch.
// Microsoft's supported online deployment: detect, download Evergreen, /silent /install.
// https://learn.microsoft.com/microsoft-edge/webview2/concepts/distribution
#pragma once
#include "net.h"
#include <atomic>
#include <wintrust.h>
#include <softpub.h>
#include <wincrypt.h>

namespace websetup {

constexpr const wchar_t *kBootstrapperUrl = L"https://go.microsoft.com/fwlink/p/?LinkId=2124703";
constexpr DWORD kInstallTimeoutMs = 5 * 60 * 1000;
enum class State { Ready, Missing, Error };
enum class Phase { Checking, Downloading, Verifying, Installing, Opening };
struct Detection { State state; HRESULT hr = S_OK; };
struct Result { bool ready = false; std::wstring error; };
using VersionFn = HRESULT(STDAPICALLTYPE *)(PCWSTR, LPWSTR *);
using Progress = std::function<void(Phase)>;

inline std::wstring code(DWORD value) {
    wchar_t b[16]; swprintf(b, 16, L"0x%08lX", (unsigned long)value); return b;
}
inline Detection detect(VersionFn version) {
    if (!version) return {State::Error, E_NOINTERFACE};
    LPWSTR text = nullptr;
    const HRESULT hr = version(nullptr, &text);
    const bool haveVersion = text && text[0];
    if (text) CoTaskMemFree(text);
    if (SUCCEEDED(hr) && haveVersion) return {State::Ready, hr};
    if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) || (SUCCEEDED(hr) && !haveVersion)) return {State::Missing, hr};
    // Access/policy/profile errors do not mean the runtime needs reinstalling.
    return {State::Error, hr};
}

// Inject only the OS boundary for deterministic tests. A present runtime never downloads
// or installs anything, and installer success is never accepted without re-detection.
template<class Detect, class Install>
Result ensure(const Detect &detectRuntime, const Install &installRuntime) {
    Detection before = detectRuntime();
    if (before.state == State::Ready) return {true, L""};
    if (before.state == State::Error) return {false, L"Windows could not check WebView2 (" + code(before.hr) + L")."};
    std::wstring error;
    const bool installed = installRuntime(error);
    Detection after = detectRuntime();
    // Another app or an already-running installer can finish while this one is waiting.
    if (after.state == State::Ready) return {true, L""};
    if (!installed) return {false, error};
    if (after.state == State::Error) return {false, L"WebView2 installed, but Windows could not open it (" + code(after.hr) + L"). Restart Windows and try again."};
    return {false, L"Microsoft's installer finished, but WebView2 is not available yet. Restart Windows and try again."};
}

// The caller holds this file open without write/delete sharing until CreateProcess has
// mapped it, so the checked executable cannot be replaced between validation and launch.
inline bool microsoftSignature(const std::wstring &path, HANDLE lockedFile, std::wstring &error) {
    WINTRUST_FILE_INFO file = {}; file.cbStruct = sizeof file; file.pcwszFilePath = path.c_str(); file.hFile = lockedFile;
    WINTRUST_DATA trust = {}; trust.cbStruct = sizeof trust;
    trust.dwUIChoice = WTD_UI_NONE; trust.fdwRevocationChecks = WTD_REVOKE_WHOLECHAIN;
    trust.dwUnionChoice = WTD_CHOICE_FILE; trust.pFile = &file; trust.dwStateAction = WTD_STATEACTION_VERIFY;
    trust.dwProvFlags = WTD_REVOCATION_CHECK_CHAIN_EXCLUDE_ROOT;
    GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    const LONG status = WinVerifyTrust((HWND)INVALID_HANDLE_VALUE, &action, &trust);
    bool microsoft = false;
    if (status == ERROR_SUCCESS) {
        auto data = WTHelperProvDataFromStateData(trust.hWVTStateData);
        auto signer = data ? WTHelperGetProvSignerFromChain(data, 0, FALSE, 0) : nullptr;
        if (signer && signer->csCertChain && signer->pasCertChain[0].pCert) {
            wchar_t publisher[256] = {};
            CertGetNameStringW(signer->pasCertChain[0].pCert, CERT_NAME_ATTR_TYPE, 0,
                (void *)szOID_ORGANIZATION_NAME, publisher, 256);
            microsoft = !wcscmp(publisher, L"Microsoft Corporation");
        }
    }
    trust.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust((HWND)INVALID_HANDLE_VALUE, &action, &trust);
    if (status != ERROR_SUCCESS) error = L"Windows could not verify Microsoft's installer signature (" + code(status) + L"). Nothing was installed.";
    else if (!microsoft) error = L"The downloaded installer was not signed by Microsoft. Nothing was installed.";
    return status == ERROR_SUCCESS && microsoft;
}

inline bool runInstaller(const std::wstring &path, const std::atomic<bool> &cancelled,
                         std::wstring &error, DWORD timeoutMs = kInstallTimeoutMs) {
    if (cancelled) { error = L"Setup was closed."; return false; }
    std::wstring command = L"\"" + path + L"\" /silent /install";
    STARTUPINFOW si = {}; si.cb = sizeof si; si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {};
    const std::wstring working = win::parent(path);
    if (!CreateProcessW(path.c_str(), &command[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                        nullptr, working.c_str(), &si, &pi)) {
        error = L"Microsoft's installer could not start (" + code(GetLastError()) + L")."; return false;
    }
    CloseHandle(pi.hThread);
    const ULONGLONG start = GetTickCount64();
    DWORD wait = WAIT_TIMEOUT, exitCode = STILL_ACTIVE;
    while (!cancelled && GetTickCount64() - start < timeoutMs) {
        wait = WaitForSingleObject(pi.hProcess, 100);
        if (wait != WAIT_TIMEOUT) break;
    }
    if (wait == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    // Do not kill Microsoft's updater on timeout/close; it may be committing an install.
    if (cancelled) { error = L"Setup was closed. Microsoft's installer may finish in the background."; return false; }
    if (wait == WAIT_TIMEOUT) { error = L"WebView2 setup is taking longer than expected. Check your internet connection and reopen the launcher in a few minutes; Microsoft's installer may still be finishing."; return false; }
    if (wait != WAIT_OBJECT_0) { error = L"Windows could not read the WebView2 setup result."; return false; }
    if (exitCode == ERROR_SUCCESS || exitCode == ERROR_SUCCESS_REBOOT_REQUIRED) return true;
    error = L"Microsoft's WebView2 installer returned " + code(exitCode) + L". Check your internet connection and try again.";
    return false;
}

inline bool download(const std::wstring &path, std::wstring &error) {
    auto result = net::get(kBootstrapperUrl, path, 16ull << 20, nullptr, net::Hosts::WebView2);
    if (!result.ok) error = L"Could not download WebView2. " + win::wide(result.error);
    return result.ok;
}

inline bool install(const std::wstring &stateDir, const std::atomic<bool> &cancelled,
                    const Progress &progress, std::wstring &error) {
    if (cancelled) { error = L"Setup was closed."; return false; }
    // A unique launcher-owned directory avoids collisions with any other app's installer.
    const auto root = win::join(stateDir, L"prerequisites");
    if (!win::makeDirs(root)) { error = L"Cannot create the WebView2 download folder."; return false; }
    GUID id = {}; if (FAILED(CoCreateGuid(&id))) { error = L"Cannot prepare WebView2 setup."; return false; }
    wchar_t guid[40] = {}; StringFromGUID2(id, guid, 40);
    const auto dir = win::join(root, guid), path = win::join(dir, L"MicrosoftEdgeWebview2Setup.exe");
    if (!CreateDirectoryW(dir.c_str(), nullptr)) { error = L"Cannot create the WebView2 setup folder."; return false; }
    struct Cleanup {
        std::wstring file, dir;
        ~Cleanup() { DeleteFileW(file.c_str()); RemoveDirectoryW(dir.c_str()); }
    } cleanup{path, dir};
    progress(Phase::Downloading);
    if (!download(path, error)) return false;
    if (cancelled) { error = L"Setup was closed."; return false; }
    progress(Phase::Verifying);
    HANDLE locked = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (locked == INVALID_HANDLE_VALUE) { error = L"Cannot open the downloaded WebView2 installer."; return false; }
    const bool trusted = microsoftSignature(path, locked, error);
    bool installed = false;
    if (trusted && !cancelled) { progress(Phase::Installing); installed = runInstaller(path, cancelled, error); }
    CloseHandle(locked);
    return installed;
}

} // namespace websetup
