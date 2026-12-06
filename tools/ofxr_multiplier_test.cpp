#include "../mod/src/ofxr_profile.h"
#include <cassert>
#include <cwchar>
#include <cstdio>
using namespace ofxr_multiplier;
static void profileFiles(){
    wchar_t cwd[MAX_PATH],dir[MAX_PATH],app[MAX_PATH],global[MAX_PATH];
    assert(GetCurrentDirectoryW(MAX_PATH,cwd));
    swprintf(dir,MAX_PATH,L"%ls\\ofxr-profile-fixture-%lu",cwd,GetCurrentProcessId());
    assert(CreateDirectoryW(dir,nullptr));
    swprintf(app,MAX_PATH,L"%ls\\app.ini",dir);swprintf(global,MAX_PATH,L"%ls\\global.ini",dir);
    const auto write=[](const wchar_t *path,const char *text){
        FILE *f=_wfopen(path,L"wb");assert(f);assert(std::fputs(text,f)>=0);assert(!std::fclose(f));
        WritePrivateProfileStringW(nullptr,nullptr,nullptr,path); // flush API read cache for the fixture
    };
    auto read=[&](){return ofxr_profile::read(app,global);};
    assert(!read().available && !read().startup.known);
    // First launch: the shipped global file uses embedded enum names. The
    // autonomous layer ignores these strings and creates its numeric app profile.
    write(global,"[ofxr]\nbackend=fidelityfx\nframe_generation=dlss\ntriple_frame_gen=0\n");
    { const auto first=read();assert(!first.app&&first.generator==0&&first.backend==2&&knownTwo(first.startup,1,0)); }
    write(global,"[ofxr]\nbackend=fidelityfx\nframe_generation=fsr3\ntriple_frame_gen=1\n");
    { const auto raw=read();assert(raw.generator==0&&raw.backend==2&&requested(raw.startup,1,0)==3); }
    write(global,"[ofxr]\nframe_generation=1\nbackend=0\ntriple_frame_gen=1\n");
    auto r=read();assert(r.available && !r.app && requested(r.startup,1,0)==3);
    write(app,"[ofxr]\nframe_generation=0\nbackend=0\ntriple_frame_gen=0\n[route.ofxr_fidelityfx]\ntriple_frame_gen=0\n");
    r=read();assert(r.app && knownTwo(r.startup,0,0) && knownTwo(r.startup,1,0) && !r.triple); // owner's legacy2x ignores global3x
    write(app,"[ofxr]\nframe_generation=1\nbackend=0\n");
    r=read();assert(r.app && !r.startup.known && !r.triple); // no per-key global inheritance
    write(app,"[ofxr]\nframe_generation=0\nbackend=0\ntriple_frame_gen=1\nframe_multiplier=4\n[route.ofxr_fidelityfx]\ntriple_frame_gen=0\nframe_multiplier=2\n");
    r=read();assert(r.app && !r.triple && requested(r.startup,0,0)==2);
    write(app,"[ofxr]\nframe_generation=0\nbackend=0\ntriple_frame_gen=1\nframe_multiplier=4\n[route.ofxr_fidelityfx]\n");
    r=read();assert(!r.startup.known && !r.triple); // empty route keeps its own absent defaults
    write(app,"[ofxr]\nframe_generation=0\nbackend=0\ntriple_frame_gen=0\nframe_multiplier=3\n[route.fsr]\ntriple_frame_gen=1\n");
    r=read();assert(requested(r.startup,0,0)==3 && requested(r.startup,1,0)==2);
    write(app,"[ofxr]\nframe_generation=2\nbackend=0\ntriple_frame_gen=0\nframe_multiplier=4\n");
    r=read();assert(r.triple && requested(r.startup,2,0)==4 && requested(r.startup,1,0)==3);
    write(app,"[ofxr]\ntriple_frame_gen=0\nframe_multiplier=9\n");assert(!read().startup.known);
    write(app,"[ofxr]\ntriple_frame_gen=0\nframe_multiplier=2oops\n");assert(!read().startup.known);
    write(app,"[ofxr]\nofr_enabled=1\ntriple_frame_gen=0\n");assert(!read().startup.known);
    write(app,"[ofxr]\ntriple_frame_gen=0\n");r=read();assert(r.generator==0&&r.backend==2&&knownTwo(r.startup,1,0));
    assert(DeleteFileW(app));assert(DeleteFileW(global));assert(RemoveDirectoryW(dir));
    std::puts("OFXR profile files: PASS (whole app selection, active/empty route, 2/3/4, invalid/unknown, no live settings)");
}
int main(){
    assert(std::wcscmp(section(0,0),L"route.ofxr_fidelityfx")==0);
    assert(std::wcscmp(section(0,3),L"route.ofxr_djules")==0);
    assert(std::wcscmp(section(1,0),L"route.fsr")==0);
    assert(std::wcscmp(section(2,0),L"route.dlssg")==0);
    assert(!section(3,0)&&!section(4,0)&&!section(0,4));
    for(int backend=0;backend<3;++backend)for(int mult=2;mult<=4;++mult){
        const auto s=startup(0,backend,{0,mult});
        assert(s.known && requested(s,0,backend)==mult);
        assert(knownTwo(s,0,backend)==(mult==2));
        // V2 can select FSR without replacing OFXR's hidden runtime multiplier.
        assert(requested(s,1,0)==2);
        assert(requested(s,2,0)==(mult==4?4:2));
    }
    // Djules uses the legacy triple switch and ignores frame_multiplier.
    assert(requested(startup(0,3,{0,4}),0,3)==2);
    assert(requested(startup(0,3,{1,4}),0,3)==3);
    // FullFI's request uses triple, not a carried optical multiplier.
    assert(requested(startup(1,0,{1,4}),1,0)==3);
    assert(requested(startup(1,0,{0,4}),1,0)==2);
    assert(requested(startup(2,0,{0,3}),2,0)==2);
    assert(requested(startup(2,0,{1,3}),2,0)==3);
    assert(requested(startup(2,0,{0,4}),2,0)==4);
    assert(startup(2,0,{0,4}).triple); // upstream 4x fallback keeps triple enabled
    // The shipped owner's legacy explicit triple=0 remains a known 2x request.
    assert(knownTwo(startup(0,0,{0,-1}),1,0));
    // Optical0/1/2 defaults to2x even if legacy triple is1; the adapter can
    // explicitly select Djules to request3x, but must not mislabel backend0.
    const auto legacy=startup(0,0,{1,-1});
    assert(requested(legacy,0,0)==2 && requested(legacy,0,3)==3);
    assert(!startup(0,0,{-1,-1}).known);
    assert(!startup(0,0,{0,5}).known);
    assert(!startup(0,0,{2,2}).known);
    assert(!startup(0,0,{0,2},false).known);
    assert(!startup(4,0,{0,2}).known);
    assert(requested({},1,0)==0 && !knownTwo({},1,0));
    auto p=selected({1,4},{0,2},true);
    assert(knownTwo(startup(0,0,p),0,0));
    p=selected({1,4},{-1,-1},true);
    assert(!startup(0,0,p).known); // no root inheritance into a present empty route
    p=selected({1,4},{0,2},false);
    assert(requested(startup(0,0,p),0,0)==4);
    profileFiles();
    std::puts("OFXR multiplier: PASS (v994 startup prefs, V2 mode changes, route defaults, unknown refusal)");
}
