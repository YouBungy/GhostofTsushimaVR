#pragma once
#include <windows.h>

namespace contact_settings {
inline bool environment(const wchar_t *ini){
    const auto get=[&](const wchar_t *key){return static_cast<int>(GetPrivateProfileIntW(L"gotvr",key,-1,ini));};
    const int combined=get(L"environment_collisions");
    if(combined>=0)return combined!=0;
    const int hands=get(L"hand_collisions"),sword=get(L"weapon_collisions");
    if(hands<0&&sword<0)return true;
    return hands>0||sword>0;
}
}
