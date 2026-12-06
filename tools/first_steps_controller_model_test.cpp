#include "../mod/src/first_steps_driver_geometry.h"
#include "../mod/src/first_steps_models.inc"
#include <cstdio>
namespace model=first_steps_controller_model;
namespace geo=first_steps_driver_geometry;
using F=vrprompt::Family;
static int passed,failed;
static void check(bool value,const char *label){
    if(value)++passed;
    else{++failed;std::printf("FAIL %s\n",label);}
}
static void checkSharedDriverStore(){
    namespace fs=std::filesystem;
    wchar_t folder[MAX_PATH],tmp[MAX_PATH];
    if(!GetTempPathW(MAX_PATH,folder)||!GetTempFileNameW(folder,L"gvr",0,tmp)){
        check(false,"temporary driver registry");return;
    }
    const fs::path registry(tmp);
    const auto runtime=registry.parent_path()/"VR model registry fixture";
    {std::ofstream data(registry);data<<"{\"runtime\":["<<json::quote(runtime.u8string())<<"]}";}
    const auto roots=geo::driverRoots(registry);
    check(std::find(roots.begin(),roots.end(),runtime/"resources"/"rendermodels")!=roots.end(),
          "SteamVR shared model store is searched even without a per-driver models directory");
    std::error_code ec;fs::remove(registry,ec);
}
int wmain(int argc,wchar_t **argv){
    checkSharedDriverStore();
    struct Sample{const char *profile,*name,*system;F family;model::Model expected;};
    const Sample cases[]={
        {"/interaction_profiles/oculus/touch_controller","Touch Controller","Meta Quest 2",F::Touch,model::Quest2},
        {"/interaction_profiles/oculus/touch_controller","Touch Controller","Meta Quest 3",F::Touch,model::TouchPlus},
        {"/interaction_profiles/oculus/touch_controller","Touch Pro Controller","Meta Quest 3",F::Touch,model::TouchPro},
        {"/interaction_profiles/meta/touch_controller_quest_2","","Meta Quest 3",F::Touch,model::Quest2},
        {"/interaction_profiles/meta/touch_plus_controller","","Meta Quest 3S",F::Touch,model::TouchPlus},
        {"/interaction_profiles/meta/touch_plus_v2","","",F::Touch,model::TouchPlusV2},
        {"/interaction_profiles/meta/touch_controller_quest_3_plus","","",F::Touch,model::TouchPlus},
        {"/interaction_profiles/oculus/touch_controller","oculus-touch-v3","Meta Quest3",F::Touch,model::Quest2},
        {"/interaction_profiles/oculus/touch_controller","","Quest2",F::Touch,model::Quest2},
        {"/interaction_profiles/oculus/touch_controller","Oculus Rift CV1 controller","",F::Touch,model::RiftTouch},
        {"/interaction_profiles/oculus/touch_controller","Rift S Touch controller","",F::Touch,model::Quest1},
        {"/interaction_profiles/valve/index_controller","","Bigscreen Beyond 2",F::Index,model::Index},
        {"/interaction_profiles/htc/vive_controller","","Bigscreen Beyond 2",F::Vive,model::Vive},
        {"/interaction_profiles/oculus/touch_controller","Valve Index Controller","Pimax Crystal",F::Touch,model::Index},
        {"/interaction_profiles/microsoft/motion_controller","Samsung Odyssey","",F::Wmr,model::Odyssey},
        {"/interaction_profiles/microsoft/motion_controller","","",F::Wmr,model::WindowsMR},
        {"/interaction_profiles/hp/mixed_reality_controller","HP Reverb G2","",F::Reverb,model::Reverb},
        {"/interaction_profiles/htc/vive_cosmos_controller","","",F::Vive,model::Cosmos},
        {"/interaction_profiles/htc/vive_focus3_controller","","",F::Vive,model::Focus3},
        {"/interaction_profiles/bytedance/pico4_controller","Pico 4 Ultra","",F::Pico,model::Pico4Ultra},
        {"/interaction_profiles/bytedance/pico4_controller","Pico 4","",F::Pico,model::Pico4},
        {"","Pico Neo 2","",F::Unknown,model::Neo2},{"","Pico Neo 3","",F::Unknown,model::Neo3},
        {"","Samsung Galaxy XR controller","",F::Unknown,model::GalaxyXR},
        {"/interaction_profiles/khr/simple_controller","","Meta Quest 3",F::Simple,model::Simple},
        {"","","Bigscreen Beyond 2",F::Unknown,model::Generic}
    };
    for(const auto &v:cases)check(model::choose(v.profile,v.name,v.family,v.system)==v.expected,v.name);
    check(model::driver("/interaction_profiles/valve/frame_controller_valve","",F::Frame)==model::Driver::Frame,"Frame driver");
    check(model::driver("","PS VR2 Sense Controller",F::Sense)==model::Driver::Sense,"Sense driver");
    check(model::driver("","Pimax Crystal Controller",F::Pimax)==model::Driver::PimaxCrystal,"Crystal driver");
    check(model::driver("","Pimax Sword Controller",F::Pimax)==model::Driver::PimaxSword,"Sword driver");
    check(model::driver("/interaction_profiles/valve/index_controller","Valve Index Controller",F::Index)==model::Driver::None,"mixed pair");
    unsigned offset=0;
    for(const auto &pair:first_steps_models::ranges)for(const auto &r:pair){
        check(r.offset==offset&&r.vertices>=3&&r.indices>=3&&r.indices%3==0,"valid embedded controller geometry");
        offset+=r.vertices*4+r.indices*2;
    }
    const auto almostEqual=[](float a,float b){return std::abs(a-b)<.0001f;};
    auto g=geo::toGrip({1,2,3},{{1,2,3},{20,30,10}});
    check(almostEqual(g[0],0)&&almostEqual(g[1],0)&&almostEqual(g[2],0),"grip origin");
    g=geo::toGrip({1,3,3},{{1,2,3},{0,0,90}});
    check(almostEqual(g[0],1)&&almostEqual(g[1],0)&&almostEqual(g[2],0),"inverse grip basis");
    if(argc==2){
        auto roots=geo::driverRoots(argv[1]);
        for(const auto kind:{model::Driver::Sense,model::Driver::Frame})for(int h=0;h<2;++h){
            const auto file=geo::findModel(roots,kind,h);
            geo::Mesh m;
            bool ok=!file.empty()&&geo::loadModel(file,m);check(ok,"installed manufacturer model");
            if(!ok)continue;
            uint32_t parts=0;
            for(const auto &v:m.vertices)parts|=1u<<v[3];
            check(m.indices.size()>900&&m.vertices.size()>150,"physical model topology");
            check((parts&15)==15,"grip, trigger, joystick and controller body");
            if(kind==model::Driver::Frame){
                const unsigned expected= h?0x3ffu:0x26fu;
                check((parts&expected)==expected,"installed Frame components include the real d-pad, face buttons, menu/view and bumper");
            }
            check(std::all_of(m.indices.begin(),m.indices.end(),[&](uint16_t i){return i<m.vertices.size();}),"in-range triangles");
            std::printf("Driver %d hand %d: %zu vertices, %zu triangles, control mask 0x%02x\n",
                        int(kind),h,m.vertices.size(),m.indices.size()/3,parts);
        }
    }
    std::printf("Controller model checks: %d passed, %d failed\n",passed,failed);
    return failed?1:0;
}
