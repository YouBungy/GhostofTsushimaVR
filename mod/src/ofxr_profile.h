#pragma once
#include <windows.h>
#include <cwchar>
#include <cwctype>
#include "ofxr_multiplier.h"

// Read-only startup classification for OFXR v994. An app profile replaces the
// global file as a whole; an active route replaces the root preferences whole.
// The provider API cannot report the actual delivered frame multiplier.
namespace ofxr_profile {
struct Result {
    ofxr_multiplier::Startup startup;
    bool app=false, available=false, triple=false;
    int generator=0, backend=2;
};
inline bool exists(const wchar_t *path) {
    const DWORD a=GetFileAttributesW(path);
    return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY);
}
inline int number(const wchar_t *path,const wchar_t *section,const wchar_t *key,int absent=-1) {
    wchar_t value[64]={};
    const DWORD n=GetPrivateProfileStringW(section,key,L"",value,64,path);
    if(!n)return absent;
    if(n>=63)return -2;
    wchar_t *end=nullptr; const long parsed=wcstol(value,&end,10);
    while(end && iswspace(*end))++end;
    if(end==value || !end || *end || parsed<0 || parsed>4)return -2;
    return int(parsed);
}
inline Result read(const wchar_t *appPath,const wchar_t *globalPath) {
    Result r; r.app=exists(appPath);
    const wchar_t *path=r.app?appPath:globalPath;
    r.available=exists(path); if(!r.available)return r;
    r.generator=number(path,L"ofxr",L"frame_generation",0);
    r.backend=number(path,L"ofxr",L"backend",2);
    const auto prefs=[&](const wchar_t *section) {
        return ofxr_multiplier::Preferences{number(path,section,L"triple_frame_gen"),number(path,section,L"frame_multiplier")};
    };
    auto p=prefs(L"ofxr");
    const wchar_t *route=ofxr_multiplier::section(r.generator,r.backend);
    // Enumerate section names so an explicitly empty route is not mistaken
    // for an absent route and allowed to inherit unrelated root settings.
    wchar_t names[8192]={};
    const DWORD n=GetPrivateProfileSectionNamesW(names,8192,path);
    if(n>=8190)return r;
    if(route)for(const wchar_t *s=names;*s;s+=wcslen(s)+1)
        if(!wcscmp(s,route)){p=prefs(route);break;}
    r.triple=p.triple==1;
    if(number(path,L"ofxr",L"ofr_enabled",0)!=0)return r;
    r.startup=ofxr_multiplier::startup(r.generator,r.backend,p);
    if(r.startup.known)r.triple=r.startup.triple;
    return r;
}
}
