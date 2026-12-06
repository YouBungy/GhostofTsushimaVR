// Read only the public crash-dump header, exception, process ID and module inventory.
// Never export paths, raw addresses, process memory, command lines or dump contents.
#pragma once
#include "win.h"
#include "json.h"
#include <dbghelp.h>
#include <algorithm>
#include <vector>

namespace report_gpu_dump {
using U64 = unsigned long long;
constexpr U64 second = 10000000;
inline U64 ticks(FILETIME f) { return U64(f.dwHighDateTime) << 32 | f.dwLowDateTime; }
inline bool withinWindow(U64 a, U64 b) { return a && b && (a > b ? a-b : b-a) <= 120*second; }

struct Input {
    HANDLE file = INVALID_HANDLE_VALUE;
    U64 size = 0;
    explicit Input(const std::wstring& path) {
        file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_RANDOM_ACCESS, nullptr);
        BY_HANDLE_FILE_INFORMATION info{};
        if (file != INVALID_HANDLE_VALUE && GetFileInformationByHandle(file,&info) &&
            !(info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
            size = U64(info.nFileSizeHigh) << 32 | info.nFileSizeLow;
    }
    Input(const Input&) = delete;
    ~Input() { if (file != INVALID_HANDLE_VALUE) CloseHandle(file); }
    bool read(U64 off, void* out, DWORD bytes) const {
        if (off > size || bytes > size-off) return false;
        LARGE_INTEGER at{}; at.QuadPart=off; DWORD got=0;
        return SetFilePointerEx(file,at,nullptr,FILE_BEGIN) && ReadFile(file,out,bytes,&got,nullptr) && got==bytes;
    }
    template<class T> bool get(U64 off,T& value) const { return read(off,&value,sizeof value); }
    bool name(ULONG32 rva,std::wstring& s) const {
        DWORD bytes=0;
        if (!get(rva,bytes) || !bytes || (bytes & 1) || bytes > 32768) return false;
        s.resize(bytes/sizeof(wchar_t));
        if (!read(U64(rva)+4,s.data(),bytes) || s.find(L'\0') != s.npos) return false;
        std::replace(s.begin(),s.end(),L'/',L'\\'); return true;
    }
};
inline std::wstring leaf(const std::wstring& path) { return path.substr(path.find_last_of(L'\\')+1); }
inline std::wstring dir(const std::wstring& path) {
    const auto i=path.find_last_of(L'\\'); return i==path.npos ? std::wstring{} : path.substr(0,i);
}
inline const wchar_t* known(const std::wstring& name) {
    for (const auto* n : {L"GhostOfTsushima.exe",L"xinput1_4.dll",L"dxgi.dll",L"d3d12.dll",L"D3D12Core.dll",
                          L"nvwgf2umx.dll",L"nvgpucomp64.dll",L"nvapi64.dll",L"sl.interposer.dll",L"nvngx_dlss.dll",
                          L"nvngx_dlssg.dll",L"amdxc64.dll",L"atidxx64.dll",L"igd12umd64.dll",L"ntdll.dll",L"KERNELBASE.dll"})
        if (!_wcsicmp(name.c_str(),n)) return n;
    return nullptr;
}
inline bool summarize(json::Writer& out,const Input& in,U64 when,DWORD expectedPid,DWORD expectedTid,const char* origin) {
    MINIDUMP_HEADER head{};
    if (!in.get(0,head) || head.Signature!=MINIDUMP_SIGNATURE || LOWORD(head.Version)!=MINIDUMP_VERSION ||
        !head.TimeDateStamp || head.NumberOfStreams>128) return false;
    const U64 written=(U64(head.TimeDateStamp)+11644473600ULL)*second;
    if (!withinWindow(written,when)) return false;
    MINIDUMP_LOCATION_DESCRIPTOR modules{},exception{},misc{};
    for (DWORD x=0;x<head.NumberOfStreams;++x) {
        MINIDUMP_DIRECTORY entry{};
        if(!in.get(U64(head.StreamDirectoryRva)+x*sizeof(entry),entry)) return false;
        if(entry.StreamType==ModuleListStream) modules=entry.Location;
        if(entry.StreamType==ExceptionStream) exception=entry.Location;
        if(entry.StreamType==MiscInfoStream) misc=entry.Location;
    }
    MINIDUMP_MISC_INFO proc{}; DWORD pid=0;
    if(misc.DataSize>=sizeof(proc) && in.get(misc.Rva,proc) && proc.SizeOfInfo>=sizeof(proc) &&
       (proc.Flags1&MINIDUMP_MISC1_PROCESS_ID)) pid=proc.ProcessId;
    if(expectedPid && pid && expectedPid!=pid) return false;
    MINIDUMP_EXCEPTION_STREAM exc{};
    const bool hasException=exception.DataSize>=sizeof(exc) && in.get(exception.Rva,exc);
    DWORD count=0;
    if(modules.DataSize<4 || !in.get(modules.Rva,count) || !count || count>2048 ||
       count>(modules.DataSize-4)/sizeof(MINIDUMP_MODULE)) return false;
    bool complete=true,gameSeen=false,directoryConflict=false;
    std::wstring gameDir; struct Proxy { std::wstring parent; DWORD timestamp,bytes; };
    std::vector<Proxy> proxies;
    const wchar_t* faultModule=nullptr; U64 offset=0;
    for(DWORD x=0;x<count;++x) {
        MINIDUMP_MODULE m{};std::wstring name;
        if(!in.get(U64(modules.Rva)+4+U64(x)*sizeof(m),m) || !in.name(m.ModuleNameRva,name)) {complete=false;continue;}
        const auto base=leaf(name); const auto* module=known(base);
        if(!_wcsicmp(base.c_str(),L"GhostOfTsushima.exe")) {
            auto folder=dir(name);
            if(gameSeen && _wcsicmp(gameDir.c_str(),folder.c_str())) directoryConflict=true;
            gameDir=folder;gameSeen=true;
        }
        if(!_wcsicmp(base.c_str(),L"xinput1_4.dll")) proxies.push_back({dir(name),m.TimeDateStamp,m.SizeOfImage});
        const U64 pc=exc.ExceptionRecord.ExceptionAddress;
        if(hasException && pc>=m.BaseOfImage && pc-m.BaseOfImage<m.SizeOfImage) { faultModule=module;offset=pc-m.BaseOfImage; }
    }
    if(!gameSeen || directoryConflict) return false;
    out.beginObject().kv("source",origin).kvInt("dumpUnixTime",head.TimeDateStamp)
       .kv("association",expectedPid&&pid?"named game, dump time and process ID":"named game and dump time; process ID unconfirmed");
    if(pid)out.kvInt("dumpPid",pid);
    const Proxy* appLocal=nullptr;bool unknownDir=false;
    for(const auto& p:proxies) {
        if(p.parent.empty()) unknownDir=true;
        else if(!gameDir.empty() && !_wcsicmp(p.parent.c_str(),gameDir.c_str())) appLocal=&p;
    }
    out.kv("appLocalXinputAtDump",appLocal?"loaded":complete && !unknownDir && !gameDir.empty()?"absent from loaded-module list":"unknown");
    if(appLocal)out.kvInt("proxyImageBytes",appLocal->bytes).kvInt("proxyImageTimestamp",appLocal->timestamp);
    if(hasException) {
        out.kvInt("exceptionCode",exc.ExceptionRecord.ExceptionCode).kvInt("exceptionTid",exc.ThreadId);
        if(expectedTid)out.kv("matchesRendererLogThread",expectedTid==exc.ThreadId);
        if(faultModule)out.kv("exceptionModule",win::utf8(faultModule)).kvInt("exceptionModuleOffset",offset);
    }
    out.endObject(); return true;
}
// NVIDIA's SDK example names files application-PID-sequence.nv-gpudmp. A header alone cannot authenticate its process.
inline bool vendorPid(const std::wstring& name,DWORD& pid) {
    for(const wchar_t* prefix : {L"GhostOfTsushima-",L"GhostOfTsushima.exe-",L"Ghost of Tsushima DIRECTOR'S CUT-"}) {
        const size_t len=wcslen(prefix); if(_wcsnicmp(name.c_str(),prefix,len)) continue;
        size_t p=len; U64 n=0;
        while(p<name.size() && name[p]>=L'0' && name[p]<=L'9') {
            n=n*10+unsigned(name[p++]-L'0'); if(n>MAXDWORD)return false;
        }
        if(!n || p>=name.size() || name[p++]!=L'-')continue;
        size_t start=p; while(p<name.size() && name[p]>=L'0' && name[p]<=L'9')++p;
        if(start==p || _wcsicmp(name.c_str()+p,L".nv-gpudmp"))continue;
        pid=DWORD(n);return true;
    }
    return false;
}
inline void collect(json::Writer& out,U64 when,DWORD pid,DWORD tid,const std::wstring& game,const std::wstring& documents,const std::wstring& local,const std::wstring& common={}) {
    out.beginObject().key("records").beginArray(); unsigned skipped=0,limited=0,matches=0;
    auto scan=[&](const std::wstring& root,const wchar_t* pattern,const char* origin,bool gpu) {
        if(root.empty() || !when) return;
        const auto attr=GetFileAttributesW(root.c_str());
        if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT)) return;
        WIN32_FIND_DATAW f{};HANDLE search=FindFirstFileW(win::join(root,pattern).c_str(),&f);
        if(search==INVALID_HANDLE_VALUE) return;
        unsigned checked=0;
        do {
            if(++checked>2048 || matches>=12){++limited;break;}
            if((f.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) || !withinWindow(ticks(f.ftLastWriteTime),when))continue;
            const U64 bytes=U64(f.nFileSizeHigh)<<32|f.nFileSizeLow;if(!bytes)continue;
            if(gpu) {
                DWORD listed=0;if(!vendorPid(f.cFileName,listed) || (pid && listed!=pid))continue;
                out.beginObject().kv("source",origin).kvInt("filenamePid",listed).kvInt("bytes",bytes)
                   .kv("association",pid?"game filename PID and time; vendor payload unverified":"game filename and time; process ID unconfirmed").endObject();++matches;
            }else{
                Input file(win::join(root,f.cFileName)); if(summarize(out,file,when,pid,tid,origin))++matches;else ++skipped;
            }
        }while(FindNextFileW(search,&f));
        FindClose(search);
    };
    scan(documents,L"Ghost of Tsushima DIRECTOR'S CUT*.mdmp","native game minidump",false);
    if(!local.empty())scan(win::join(local,L"CrashDumps"),L"GhostOfTsushima.exe.*.dmp","Windows game minidump",false);
    scan(game,L"*.nv-gpudmp","NVIDIA dump in game directory",true);
    scan(documents,L"*.nv-gpudmp","NVIDIA dump in game documents directory",true);
    if(!local.empty())scan(win::join(local,L"CrashDumps"),L"*.nv-gpudmp","NVIDIA dump in Windows CrashDumps",true);
    // Streamline 2.4 publishes vendor-caught CPU exceptions in ProgramData/NVIDIA/Streamline/<exe>/<unique-id>.
    // Only descend into this game's two possible executable spellings, never into other games' records.
    if(when&&!common.empty())for(const auto* gameName:{L"GhostOfTsushima",L"GhostOfTsushima.exe"}) {
        const auto root=win::join(win::join(common,L"NVIDIA\\Streamline"),gameName);
        const auto attr=GetFileAttributesW(root.c_str());
        if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT))continue;
        WIN32_FIND_DATAW f{};HANDLE folders=FindFirstFileW(win::join(root,L"*").c_str(),&f);
        if(folders==INVALID_HANDLE_VALUE)continue;
        unsigned count=0;
        do {
            if(++count>256||matches>=12){++limited;break;}
            if(!(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||(f.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)||
               !wcscmp(f.cFileName,L".")||!wcscmp(f.cFileName,L".."))continue;
            const auto session=win::join(root,f.cFileName);
            if(!withinWindow(ticks(f.ftLastWriteTime),when)&&!withinWindow(ticks(f.ftCreationTime),when))continue;
            scan(session,L"*.dmp","NVIDIA Streamline minidump",false);
            scan(session,L"*.mdmp","NVIDIA Streamline minidump",false);
        }while(FindNextFileW(folders,&f));
        FindClose(folders);
    }
    out.endArray().kvInt("excludedOrUnreadableMinidumps",skipped).kvInt("limitedSearches",limited)
       .kv("scope","Existing game-scoped records within 120 seconds. CPU exception location can reflect error handling. Custom Aftermath monitor folders are outside this search.").endObject();
}
}
