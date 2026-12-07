// GoTVR launcher-owned NVIDIA Super Resolution swap. The cache is outside
// the launcher's versioned extraction folder, so launcher updates keep it.
#pragma once
#include "win.h"
#include <functional>

namespace dlss_override {
using std::wstring;
using std::string;
inline constexpr char pinned[]="3975567b8943c53acce397f2b72380092f84f162d00b0d2c7d08a1025c563983";
inline constexpr char stock[]="d29969a073953b9ebd4634a7837dd62bbc139531f9efc4967224ee92fd1357b6";
inline bool plain(const wstring& p,bool dir=false){
    DWORD a=GetFileAttributesW(p.c_str());
    return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_REPARSE_POINT) && bool(a&FILE_ATTRIBUTE_DIRECTORY)==dir;
}
inline bool safeHash(const string& h){
    return h.size()==64 && h.find_first_not_of("0123456789abcdef")==string::npos &&
           h.find_first_not_of('0')!=string::npos;
}
inline bool replaced(const wstring& file,const string& data,const string& expected,
                     const string& prior,const std::function<bool()>& running){
    // Only atomically replace a file that still matches the inspected bytes.
    const auto tmp=file+L".gotvr-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
    HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    DWORD done=0;
    bool ok=WriteFile(h,data.data(),DWORD(data.size()),&done,nullptr)&&done==data.size()&&FlushFileBuffers(h);
    CloseHandle(h);
    ok=ok && win::sha256File(tmp)==expected && plain(file) && win::sha256File(file)==prior && !running() &&
        MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    if(!ok)DeleteFileW(tmp.c_str());
    return ok;
}

struct Change {
    wstring file;
    string before,after;
    bool changed=false;
    bool undo(const std::function<bool()>& running){
        return !changed || replaced(file,before,win::sha256(before),after,running);
    }
};
// An existing user swap must never be misidentified as our own installation.
// Keep the original backup even when disabled; the DLL is restored only if its
// digest still equals the version this launcher installed.
inline bool prepare(const wstring& game,const wstring& profile,const wstring& bundle,
                    bool enable,const std::function<bool()>& running,Change& change,string& error,string& notice){
    change={};error.clear();notice.clear();
    const auto live=win::join(game,L"nvngx_dlss.dll");
    const auto state=win::join(profile,L"DLSS");
    const auto orig=win::join(state,L"original.bin");
    const auto receipt=win::join(state,L"managed.txt");
    const bool managed=win::isFile(receipt);
    if(!managed && !enable)return true;
    if(running()){error="Close the game and VR host before changing DLSS.";return false;}
    if(!plain(game,true)||!plain(profile,true)||!plain(live)||
        (win::isDir(state)&&!plain(state,true))){
        error="The game DLSS file or its backup folder is missing or linked. Verify the game files first.";return false;
    }
    const auto current=win::sha256File(live);
    if(!safeHash(current)){error="Could not read the game DLSS runtime.";return false;}
    string record;
    if(managed&&(!plain(receipt)||!win::readFile(receipt,record)||record!=string(stock)+"\n"+pinned+"\n")){
        error="The DLSS backup record is unreadable. No file was replaced.";return false;
    }
    if(enable&&current==pinned)return true;
    if(!enable&&current!=pinned)return true; // Steam or the owner changed it.
    if(enable&&current!=stock){
        notice="Left your custom DLSS file in place. Verify the game files to return to stock before applying the bundled version.";
        return true;
    }
    if(!enable && !managed)return true;
    const auto desired=enable?pinned:stock;
    const auto from=enable?win::join(bundle,L"DLSS\\nvngx_dlss.dll"):orig;
    string data;
    if(!plain(from)||!win::readFile(from,data)||win::sha256(data)!=desired){
        error=enable?"The bundled NVIDIA 310.9.1 file failed verification. Reinstall the launcher or switch off Latest DLSS override.":"The DLSS backup failed verification. Verify the game files before removing the override.";
        return false;
    }
    if(!win::readFile(live,change.before)||win::sha256(change.before)!=current){
        error="The DLSS runtime changed. Launch again after the game update finishes.";return false;
    }
    if(enable){
        if(!win::makeDirs(state)||!plain(state,true)){
            error="Cannot create the DLSS backup folder.";return false;
        }
        if(!win::isFile(orig) && !CopyFileW(live.c_str(),orig.c_str(),TRUE)){
            error="Cannot back up the game DLSS file. Nothing was replaced.";return false;
        }
        if(!plain(orig)||win::sha256File(orig)!=stock){
            error="The saved DLSS backup does not match the original. Nothing was replaced.";return false;
        }
        // A receipt may survive a failed swap. Never restore unless the
        // replacement also matches exactly. Keep any existing backup intact.
        if(!managed){
            const string ticket=string(stock)+"\n"+pinned+"\n";
            HANDLE f=CreateFileW(receipt.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(f==INVALID_HANDLE_VALUE){error="Could not reserve the DLSS backup record.";return false;}
            DWORD n=0;
            bool ok=WriteFile(f,ticket.data(),DWORD(ticket.size()),&n,nullptr)&&n==ticket.size()&&FlushFileBuffers(f);
            CloseHandle(f);
            if(!ok){DeleteFileW(receipt.c_str());error="Could not save the DLSS backup record.";return false;}
        }
    }
    change.file=live;change.after=desired;
    if(!replaced(live,data,desired,current,running)){
        error="Could not replace the game DLSS file safely. Close the game and check the game folder's write permissions.";return false;
    }
    change.changed=true;
    notice=enable?"Bundled NVIDIA DLSS 310.9.1 installed.":"Original game DLSS restored.";
    return true;
}
} // namespace dlss_override
