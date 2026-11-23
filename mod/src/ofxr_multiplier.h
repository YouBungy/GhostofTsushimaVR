#pragma once
// OFXR v994 (80380dd) startup preference contract. Provider API V2 does not
// expose the active multiplier and does not replace the private runtime
// multiplier when changing generator/backend. These are configured requests,
// not a receipt that the runtime/GPU actually delivered 3x or 4x.
namespace ofxr_multiplier {
struct Preferences {
    int triple=-1;           // -1 absent, 0/1 explicit
    int frameMultiplier=-1; // -1 absent, 2/3/4 explicit
};
struct Startup {
    bool known=false,triple=false;
    int runtime=0;
};
inline const wchar_t *section(int generator,int backend) {
    static const wchar_t *optical[]={L"route.ofxr_fidelityfx",L"route.ofxr_reference",L"route.ofxr_new",L"route.ofxr_djules"};
    if(generator==0 && backend>=0 && backend<=3)return optical[backend];
    if(generator==1)return L"route.fsr";
    if(generator==2)return L"route.dlssg";
    return nullptr; // Hybrid/RIFE/OFR are not controlled by this V2 adapter.
}
inline Preferences selected(Preferences flat,Preferences route,bool routePresent) {
    // OFXR restores the selected route's defaults as well as its explicit keys;
    // missing route keys must not inherit another route's flat editing values.
    return routePresent?route:flat;
}
inline Startup startup(int generator,int backend,Preferences p,bool profileAvailable=true) {
    if(!profileAvailable || !section(generator,backend) || backend<0 || backend>3 ||
       (p.triple!=-1 && p.triple!=0 && p.triple!=1) ||
       (p.frameMultiplier!=-1 && (p.frameMultiplier<2 || p.frameMultiplier>4)) ||
       (p.triple<0 && p.frameMultiplier<0))return {};
    const int frame=p.frameMultiplier<0?2:p.frameMultiplier;
    const bool triple=p.triple==1 || (generator==2 && frame==4);
    const int runtime=(generator==0 && backend!=3) || (generator==2 && frame==4)?frame:2;
    return {true,triple,runtime};
}
inline int requested(const Startup &s,int providerGenerator,int providerBackend) {
    if(!s.known || providerGenerator<0 || providerGenerator>2 || providerBackend<0 || providerBackend>3)return 0;
    if(providerGenerator==0 && providerBackend!=3)return s.runtime;
    if(providerGenerator==2 && s.runtime==4)return 4;
    return s.triple?3:2;
}
inline bool knownTwo(const Startup &s,int providerGenerator,int providerBackend) {
    return requested(s,providerGenerator,providerBackend)==2;
}
}
