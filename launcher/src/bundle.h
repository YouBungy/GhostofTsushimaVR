// The single-file launcher. The folder package (ui\, WebView2Loader.dll, the mod payload, the Cheeky patch, licences) can be embedded in
// GoTVRLauncher.exe as one ZIP resource (RCDATA 100; tools/build_launcher.py --single-exe). On start it is unpacked once per build into
// %LOCALAPPDATA%\GoTVR\Launcher\package\<first 16 hex of the ZIP's SHA-256>\ and win::resDir() names that folder; a build without the
// resource reads its files beside the exe as before. The unpack goes to a temporary folder first and is renamed into place, with a
// ".complete" marker written last, so an interrupted unpack is never used. Packages of other builds are removed when nothing holds them.
#pragma once
#include "win.h"
#include "zip.h"

namespace bundle {

constexpr int kResourceId = 100;

inline bool embedded(std::string &data) {
    HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(kResourceId), MAKEINTRESOURCEW(10)); // RT_RCDATA
    if (!res) return false;
    HGLOBAL mem = LoadResource(nullptr, res);
    const void *p = mem ? LockResource(mem) : nullptr;
    DWORD n = SizeofResource(nullptr, res);
    if (!p || n < 22) return false;
    data.assign((const char *)p, n);
    return true;
}

inline void removeTree(const std::wstring &dir) {
    if (!win::isDir(dir)) return;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(win::join(dir, L"*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            std::wstring n = fd.cFileName;
            if (n == L"." || n == L"..") continue;
            std::wstring p = win::join(dir, n);
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) removeTree(p);
            else { SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL); DeleteFileW(p.c_str()); }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryW(dir.c_str());
}

// true: nothing is embedded (the folder package), or the embedded package is unpacked and win::resDir() points at it.
inline bool prepare(const std::wstring &stateDir, std::string &err) {
    std::string data;
    if (!embedded(data)) return true;
    const std::wstring key = win::wide(win::sha256(data).substr(0, 16));
    const std::wstring root = win::join(stateDir, L"package"), dir = win::join(root, key), mark = win::join(dir, L".complete");
    if (!win::isFile(mark)) {
        if (!win::makeDirs(root)) { err = "Cannot create " + win::utf8(root) + "."; return false; }
        const std::wstring tmp = dir + L".unpack-" + std::to_wstring(GetCurrentProcessId());
        removeTree(tmp);
        std::vector<std::wstring> files;
        if (!zip::extractData(data, tmp, files, err, 512ull << 20) || files.empty()) {
            if (err.empty()) err = "The launcher's embedded package is empty.";
            removeTree(tmp); return false;
        }
        if (!win::writeFileAtomic(win::join(tmp, L".complete"), win::utf8(key))) { err = "Cannot write to " + win::utf8(tmp) + "."; removeTree(tmp); return false; }
        removeTree(dir); // an interrupted unpack of this build
        if (!MoveFileExW(tmp.c_str(), dir.c_str(), 0)) {
            removeTree(tmp);
            if (!win::isFile(mark)) { err = "Cannot place the launcher's files in " + win::utf8(dir) + "."; return false; } // else: another start of this build unpacked it meanwhile
        }
    }
    win::resDirOverride() = dir;
    WIN32_FIND_DATAW fd; // other builds' packages and abandoned unpacks: best effort (a running older launcher keeps its files)
    HANDLE h = FindFirstFileW(win::join(root, L"*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            std::wstring n = fd.cFileName;
            if (n == L"." || n == L".." || n == key || !(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
            if (n.rfind(key + L".unpack-", 0) == 0) continue; // this build, another process, right now
            removeTree(win::join(root, n));
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    return true;
}

} // namespace bundle
