#pragma once
#include <windows.h>
#include <string>

namespace ofxr_overlay {
inline bool exists(const std::wstring &file) {
    const DWORD attrs=GetFileAttributesW(file.c_str());
    return attrs!=INVALID_FILE_ATTRIBUTES && !(attrs&FILE_ATTRIBUTE_DIRECTORY);
}
inline bool has(const std::wstring &file,const wchar_t *key) {
    wchar_t value[32]{};
    return GetPrivateProfileStringW(L"ofxr",key,L"",value,32,file.c_str())!=0;
}
struct Choice { int enabled,position; };
inline Choice read(const std::wstring &file,Choice fallback) {
    const bool hasEnabled=has(file,L"overlay_enabled"),hasPosition=has(file,L"overlay_position");
    if(!hasEnabled && !hasPosition)return fallback;
    int position=hasPosition ? int(GetPrivateProfileIntW(L"ofxr",L"overlay_position",0,file.c_str())) : fallback.position;
    const int enabled=hasEnabled ? int(GetPrivateProfileIntW(L"ofxr",L"overlay_enabled",0,file.c_str())!=0) : int(position!=0);
    if(!hasPosition && enabled && !position)position=6;
    return {enabled,position};
}
inline bool write(const std::wstring &file,const wchar_t *key,int value) {
    if(has(file,key) && int(GetPrivateProfileIntW(L"ofxr",key,~0u,file.c_str()))==value)return true;
    return WritePrivateProfileStringW(L"ofxr",key,std::to_wstring(value).c_str(),file.c_str())!=FALSE;
}
inline bool save(const std::wstring &file,Choice choice) {
    return write(file,L"overlay_position",choice.position) && write(file,L"overlay_enabled",choice.enabled);
}
inline bool hideEmbedded(const std::wstring &file) {
    if(!exists(file))return true;
    wchar_t position[32]{};
    GetPrivateProfileStringW(L"overlay",L"position",L"",position,32,file.c_str());
    return !_wcsicmp(position,L"off") || WritePrivateProfileStringW(L"overlay",L"position",L"off",file.c_str());
}
inline bool prepare(const wchar_t *profiles) {
    const std::wstring dir=profiles,global=dir+L"\\ofxr-bridge.ini";
    const Choice inherited=read(global,{0,0});
    if(!has(global,L"overlay_enabled") && !has(global,L"overlay_position") && !save(global,inherited))return false;
    const std::wstring app=dir+L"\\Profiles\\GoTVRHost.exe.ini";
    const std::wstring state=dir+L"\\gotvr-overlay-state.ini";
    const bool existing=exists(app);
    Choice choice=existing ? read(app,inherited) : inherited;
    const bool migrated=GetPrivateProfileIntW(L"gotvr_host",L"default_overlay_migrated",0,state.c_str())!=0 ||
        GetPrivateProfileIntW(L"gotvr_host",L"default_overlay_migrated",0,global.c_str())!=0;
    // Reconcile the upstream enabled/bottom profile with GoTVR's hidden default once.
    // Disabled profiles may store a favorite location for the next manual toggle.
    if(existing){
        const bool hasEnabled=has(app,L"overlay_enabled"),hasPosition=has(app,L"overlay_position");
        const bool stale=!migrated && !inherited.enabled && inherited.position==0 &&
                         hasEnabled && hasPosition && choice.enabled && choice.position==6;
        if(stale)choice={0,0};
        if((stale || (!hasEnabled && !hasPosition)) && !save(app,choice))return false;
    }
    if(!choice.enabled && !hideEmbedded(dir+L"\\..\\ofxr_bridge.ini"))return false;
    // GoTVR owns this marker. Keep both upstream preference files byte-for-byte
    // intact when the player already chose a position. Let upstream create its
    // entire per-game profile from the global settings on first use.
    return !existing || migrated || WritePrivateProfileStringW(L"gotvr_host",L"default_overlay_migrated",L"1",state.c_str());
}
}
