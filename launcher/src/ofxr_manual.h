#pragma once
#include "win.h"
#include <shellapi.h>
#include "runtime.h"
#include <cstring>
#include <set>

namespace ofxr_manual {
constexpr wchar_t layerFile[] = L"XR_APILAYER_XRFrameBridge_diagnostic.dll";
// D3D12 helpers staged by OFXR's own stage_runtime_support_files.
constexpr const wchar_t *support[] = {L"ofxr_amd_fidelityfx_framegeneration_dx12.dll",
    L"nvngx.dll_dlssg.dll", L"nvngx.dll_dlssnr.dll"};
constexpr const wchar_t *optional[] = {L"nvngx_dlssg.dll", L"nvngx_dlssnr.dll",
    L"PDAFWPlugin.dll", L"OFXR_vulkan_queue_layer.dll"};

struct Install {
    std::wstring directory;
    std::string version, reason;
    bool registered = false, ready = false;
};

// Read the exported names from the x64 PE as data. Detection never loads a DLL.
inline bool hasProvider(const std::string &file) {
    auto bytes = [&](size_t off, size_t n) -> const char * {
        return off <= file.size() && n <= file.size()-off ? file.data()+off : nullptr;
    };
    IMAGE_DOS_HEADER dos{};
    if (!bytes(0,sizeof dos)) return false;
    memcpy(&dos,file.data(),sizeof dos);
    if (dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew < 0) return false;
    const size_t at = size_t(dos.e_lfanew);
    IMAGE_NT_HEADERS64 nt{};
    const char *header = bytes(at,sizeof nt);
    if (!header) return false;
    memcpy(&nt,header,sizeof nt);
    if (nt.Signature != IMAGE_NT_SIGNATURE || nt.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        !(nt.FileHeader.Characteristics & IMAGE_FILE_DLL) || nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        nt.FileHeader.SizeOfOptionalHeader < sizeof(IMAGE_OPTIONAL_HEADER64) ||
        !nt.OptionalHeader.NumberOfRvaAndSizes || nt.FileHeader.NumberOfSections > 96) return false;
    const size_t sections = at + offsetof(IMAGE_NT_HEADERS64,OptionalHeader) + nt.FileHeader.SizeOfOptionalHeader;
    auto rva = [&](DWORD address, size_t n) -> const char * {
        for (size_t i=0; i<nt.FileHeader.NumberOfSections; ++i) {
            IMAGE_SECTION_HEADER s{};
            const char *raw=bytes(sections+i*sizeof s,sizeof s);
            if (!raw) return nullptr;
            memcpy(&s,raw,sizeof s);
            if (address < s.VirtualAddress) continue;
            const size_t delta=size_t(address-s.VirtualAddress);
            if (delta<s.SizeOfRawData && n<=s.SizeOfRawData-delta)
                return bytes(size_t(s.PointerToRawData)+delta,n);
        }
        return nullptr;
    };
    const auto &table=nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    IMAGE_EXPORT_DIRECTORY exports{};
    const char *raw=table.Size>=sizeof exports ? rva(table.VirtualAddress,sizeof exports) : nullptr;
    if (!raw) return false;
    memcpy(&exports,raw,sizeof exports);
    if (exports.NumberOfNames>65536) return false;
    const char *names=rva(exports.AddressOfNames,size_t(exports.NumberOfNames)*sizeof(DWORD));
    if (!names) return false;
    std::set<std::string> needed={"xrNegotiateLoaderApiLayerInterface","OFXR_GetProviderApiVersionV2",
        "OFXR_GetControlSnapshotV2","OFXR_RequestControlV2","OFXR_PublishDlssGuidesV2",
        "OFXR_RetireDlssGuideStreamV2","OFXR_ConfigureDlssGuidesV2"};
    for (DWORD i=0; i<exports.NumberOfNames && !needed.empty(); ++i) {
        DWORD address;
        memcpy(&address,names+size_t(i)*sizeof address,sizeof address);
        for (auto it=needed.begin(); it!=needed.end(); ++it) {
            const size_t n=it->size()+1;
            const char *name=rva(address,n);
            if (name && !memcmp(name,it->c_str(),n)) { needed.erase(it); break; }
        }
    }
    return needed.empty();
}
inline bool complete(const std::wstring &dir) {
    for (auto *name : support) if (!win::isFile(win::join(dir,name))) return false;
    return true;
}
inline Install fromDirectory(const std::wstring &directory) {
    Install i;
    i.directory=win::fullPath(directory);
    i.registered=true;
    std::string dll;
    if (!win::readFile(win::join(directory,layerFile),dll) || !hasProvider(dll))
        i.reason="The DLL lacks the 64-bit OpenXR and OFXR provider exports required by GoTVR.";
    else if (!complete(directory)) i.reason="The provider is missing D3D12 frame-generation files.";
    else i.ready=true;
    return i;
}
inline Install inspect(const std::wstring &manifest) {
    Install i;
    std::string text;
    json::Value v;
    if (!win::readFile(manifest,text) || !json::parse(text,v)) return i;
    const auto *layer=v.get("api_layer");
    if (!layer || layer->str("name")!="XR_APILAYER_OFXRBridge") return i;
    i.registered=true;
    i.version=layer->str("implementation_version");
    std::wstring dll=win::wide(layer->str("library_path"));
    for (auto &c : dll) if (c==L'/') c=L'\\';
    const auto slash=dll.find_last_of(L'\\');
    if (_wcsicmp(dll.substr(slash==dll.npos ? 0 : slash+1).c_str(),layerFile)) {
        i.reason="The registered manifest does not name the OFXR provider used by GoTVR."; return i;
    }
    const bool absolute=(dll.size()>2 && dll[1]==L':' && dll[2]==L'\\') || dll.rfind(L"\\\\",0)==0;
    dll=win::fullPath(absolute ? dll : win::join(win::parent(manifest),dll));
    auto checked=fromDirectory(win::parent(dll));
    checked.version=i.version;
    return checked;
}
inline bool readyIn(const Install &install,const std::wstring &directory) {
    return install.ready && !_wcsicmp(install.directory.c_str(),win::fullPath(directory).c_str());
}
inline Install unpacked(const std::wstring &game) {
    Install best;
    // Also support an upstream archive unpacked into the game directory and
    // a player who copied the runtime DLLs without GoTVR's explicit manifest.
    for (const auto &dir : {win::join(game,L"ofxr"),win::join(game,L"GoTVR\\OFXR")}) {
        if (!win::isFile(win::join(dir,layerFile))) continue;
        best=fromDirectory(dir);
        if (best.ready) return best;
    }
    return best;
}
inline Install selectRegistered(Install best, const std::vector<std::wstring> &manifests) {
    unsigned long bestVersion=0;
    for (const auto &path : manifests) {
        wchar_t expanded[32768];
        const DWORD n=ExpandEnvironmentStringsW(path.c_str(),expanded,32768);
        if (!n || n>32768) continue;
        std::wstring name=expanded;
        for (auto &c : name) c=towlower(c);
        if (name.find(L"ofxr")==name.npos) continue;
        if (name.find(L"_x86")!=name.npos) {
            if (!best.registered && rt::readJsonName(expanded,"api_layer")=="XR_APILAYER_OFXRBridge") {
                best.registered=true; best.reason="Only the 32-bit OFXR registration was found. GoTVR requires its 64-bit provider.";
            }
            continue;
        }
        Install candidate=inspect(expanded);
        if (!candidate.registered) continue;
        const unsigned long ver=strtoul(candidate.version.c_str(),nullptr,10);
        if (!best.registered || (candidate.ready && (!best.ready || ver>bestVersion)) || (!best.ready && best.directory.empty())) {
            best=std::move(candidate); bestVersion=ver;
        }
    }
    return best;
}
inline Install discover(const std::wstring &game) {
    const Install local=unpacked(game);
    if (local.ready) return local;
    std::vector<std::wstring> manifests;
    for (HKEY root : {HKEY_CURRENT_USER,HKEY_LOCAL_MACHINE})
        for (const auto &v : rt::regValues(root,L"SOFTWARE\\Khronos\\OpenXR\\1\\ApiLayers\\Implicit")) manifests.push_back(v.first);
    return selectRegistered(local,manifests);
}
} // namespace ofxr_manual
