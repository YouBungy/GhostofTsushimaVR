#include "../src/companions.h"
#include <cassert>
#include <cstdio>
int wmain(int argc,wchar_t** argv){
    assert(argc==4);
    const std::wstring game=argv[1], old=argv[2], payload=argv[3];
    const auto dll=win::join(game,comp::kCheekyRuntimeRel),ini=win::join(game,L"test.ini");
    assert(win::sha256File(old)==comp::kCheekyAfw2Sha);
    assert(win::sha256File(payload)==comp::kCheekyPatchedSha);
    assert(win::makeDirs(win::parent(dll)) && CopyFileW(old.c_str(),dll.c_str(),TRUE));
    auto trial=[&](const char* settings,const std::wstring& file,bool want,bool err){
        std::string error;
        assert(win::writeFileAtomic(ini,std::string("[gotvr]\r\n")+settings,nullptr));
        auto hash=win::sha256File(ini);
        assert(comp::updateCenterMotion(game,ini,file,error)==want);
        assert(error.empty()==!err && hash==win::sha256File(ini));
    };
    const char* on="foveated_dlss=1\r\n";
    trial("foveated_dlss=0\r\n",payload,false,false);
    trial("foveated_dlss=1\r\nplay_mode=flat\r\n",payload,false,false);
    trial("foveated_dlss=1\r\nfoveated_dlss_auto_motion=0\r\n",payload,false,false);
    trial(on,old,false,true);
    assert(win::sha256File(dll)==comp::kCheekyAfw2Sha);
    trial(on,payload,true,false);
    assert(win::sha256File(dll)==comp::kCheekyPatchedSha);
    trial(on,payload,false,false);
    std::wstring e;assert(win::writeFileAtomic(dll,"third party",&e));
    trial(on,payload,false,false);
    assert(win::sha256File(dll)==win::sha256("third party"));
    puts("PASS migration: disabled, flat, manual off, invalid payload, verified upgrade, current and custom");
}
