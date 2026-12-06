#pragma once
#include "first_steps_controller_model.h"
#include <windows.h>
#include "../../launcher/src/json.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

namespace first_steps_driver_geometry {
namespace fs = std::filesystem;
using Driver = first_steps_controller_model::Driver;
using Point = std::array<float,3>;
struct Mesh {
    std::vector<std::array<int8_t,4>> vertices;
    std::vector<uint16_t> indices;
};
struct Grip { Point origin{}, degrees{}; };
inline bool triple(const json::Value *v, Point &out) {
    if (!v || v->type != json::Value::Array || v->a.size() != 3) return false;
    for (int i=0;i<3;++i) {
        if (v->a[i].type != json::Value::Number || !std::isfinite(v->a[i].n)) return false;
        out[i]=static_cast<float>(v->a[i].n);
    }
    return true;
}
// Component OBJ positions use the device's tracking origin. Our draw uses the OpenXR grip pose.
inline Point toGrip(Point p, const Grip &g) {
    for (int i=0;i<3;++i) p[i]-=g.origin[i];
    for (int axis=2;axis>=0;--axis) {
        const float radians=-g.degrees[axis]*0.0174532925199433f;
        const float c=std::cos(radians),s=std::sin(radians);
        const int a=(axis+1)%3,b=(axis+2)%3;
        const float u=p[a],v=p[b];
        p[a]=c*u-s*v;p[b]=s*u+c*v;
    }
    return p;
}
inline unsigned char part(const std::string &name, const std::string &file) {
    const auto has=[&](const char *key){return vrprompt::containsAscii(name.c_str(),key)||vrprompt::containsAscii(file.c_str(),key);};
    // Frame has four distinct face buttons on its right hand and a single
    // directional rocker on its left. Other devices use the standard A/X, B/Y pairs.
    if (vrprompt::containsAscii(file.c_str(),"frame_controller_")) {
        if (has("button_x")||has("_x_button")) return 7;
        if (has("button_y")||has("_y_button")) return 8;
        if (has("bumper")) return 9;
        if (has("button_view")) return 6;
        if (has("button_system")) return 0;
    }
    if (has("thumbstick") || has("joystick") || has("trackpad")) return 1;
    if (has("trigger") || has("_l2.") || has("_r2.")) return 2;
    if (has("grip") || has("squeeze") || has("_l1.") || has("_r1.")) return 3;
    if (has("button_a")||has("button_x")||has("_cross.")||has("_square.")||has("_a_button")||has("_x_button")) return 4;
    if (has("button_b")||has("button_y")||has("_circle.")||has("_triangle.")||has("_b_button")||has("_y_button")||has("dpad")) return 5;
    if (has("system")||has("option")||has("menu")||has("create")||has("_ps.")) return 6;
    return 0;
}
inline bool readSmall(const fs::path &path, size_t limit, std::string &bytes) {
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    if (!f) return false;
    const auto n=f.tellg();
    if (n<=0 || static_cast<uint64_t>(n)>limit) return false;
    bytes.resize(static_cast<size_t>(n));f.seekg(0);
    return static_cast<bool>(f.read(bytes.data(),static_cast<std::streamsize>(bytes.size())));
}
inline bool readJson(const fs::path &file, json::Value &value) {
    std::string data;
    if(!readSmall(file,1u<<20,data)) return false;
    if(data.compare(0,3,"\xef\xbb\xbf")==0)data.erase(0,3);
    return json::parse(data,value);
}
class Builder {
    std::unordered_map<uint32_t,uint16_t> vertexByKey;
    Mesh mesh;
public:
    bool appendObj(const fs::path &file, const Grip &grip, unsigned char control) {
        std::string bytes;
        if(!readSmall(file,16u<<20,bytes))return false;
        std::vector<uint16_t> remap;
        const char *at=bytes.data(),*end=at+bytes.size();
        while(at<end){
            const char *next=std::find(at,end,'\n');
            const char *line=at;at=next==end?end:next+1;
            while(line<next&&(*line==' '||*line=='\t'))++line;
            if(next-line<3 || (line[1]!=' ' && line[1]!='\t')) continue;
            if(*line=='v'){
                Point pos{};
                const char *number=line+1;
                for(float &value:pos){
                    char *after=nullptr; value=std::strtof(number,&after);
                    if(after==number||after>next||!std::isfinite(value)) return false;
                    number=after;
                }
                auto local=toGrip(pos,grip);
                std::array<int8_t,4> packed{};packed[3]=static_cast<int8_t>(control);
                uint32_t key=uint32_t(control)<<24;
                for(int i=0;i<3;++i){
                    if(!std::isfinite(local[i])||std::abs(local[i])>.38f) return false;
                    packed[i]=static_cast<int8_t>(std::lround(local[i]/.003f));
                    key |= uint32_t(static_cast<uint8_t>(packed[i]))<<(i*8);
                }
                auto existing=vertexByKey.find(key);
                uint16_t index;
                if(existing!=vertexByKey.end()) index=existing->second;
                else{
                    if(mesh.vertices.size()>=65535)return false;
                    index=static_cast<uint16_t>(mesh.vertices.size());
                    mesh.vertices.push_back(packed);vertexByKey.emplace(key,index);
                }
                if(remap.size()>=500000) return false;
                remap.push_back(index);
            }else if(*line=='f'){
                uint16_t anchor=0,previous=0;unsigned count=0;
                const char *field=line+1;
                while(field<next){
                    while(field<next&&(*field==' '||*field=='\t'||*field=='\r'))++field;
                    if(field==next||*field=='#')break;
                    char *stop=nullptr;long raw=std::strtol(field,&stop,10);
                    if(stop==field || stop>next || raw==0 || count>=64) return false;
                    auto index=raw>0?int64_t(raw-1):int64_t(remap.size())+raw;
                    if(index<0 || uint64_t(index)>=remap.size())return false;
                    const uint16_t current=remap[static_cast<size_t>(index)];
                    if(count==0)anchor=current;
                    else if(count>=2&&anchor!=previous&&previous!=current&&current!=anchor){
                        if(mesh.indices.size()>1500000)return false;
                        mesh.indices.insert(mesh.indices.end(),{anchor,previous,current});
                    }
                    previous=current;++count;field=stop;
                    while(field<next&&*field!=' '&&*field!='\t'&&*field!='\r')++field;
                }
                if(count<3)return false;
            }
        }
        return !remap.empty();
    }
    Mesh finish(){return std::move(mesh);}
};

inline bool loadModel(const fs::path &file, Mesh &result){
    json::Value root;
    if(!readJson(file,root))return false;
    const auto *components=root.get("components");
    if(!components||components->type!=json::Value::Object||components->o.size()>180)return false;
    const auto *entry=components->get("openxr_grip");
    if(!entry)entry=components->get("grip");
    if(!entry)entry=components->get("handgrip");
    const auto *pose=entry?entry->get("component_local"):nullptr;
    Grip grip;
    if(!pose||!triple(pose->get("origin"),grip.origin)||!triple(pose->get("rotate_xyz"),grip.degrees))return false;
    Builder builder;
    for(const auto &component:components->o){
        const auto &definition=component.second;
        const auto *vis=definition.get("visibility");
        if(vis && !vis->boolean("default",true)) continue;
        const auto fileName=definition.str("filename");
        if(fileName.empty())continue;
        if(fileName.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 _-.()")!=std::string::npos)return false;
        const fs::path local(fileName);
        if(local.has_parent_path()||local.has_root_path()||local.extension()!=L".obj"||
           fileName.find(':')!=std::string::npos)return false;
        if(!builder.appendObj(file.parent_path()/local,grip,part(component.first,fileName)))return false;
    }
    auto built=builder.finish();
    if(built.indices.empty())return false;
    result=std::move(built);return true;
}
inline std::wstring pathText(const std::string &utf8) {
    if(utf8.empty() || utf8.size()>32760) return {};
    const int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8.data(),int(utf8.size()),nullptr,0);
    if(!n)return {};
    std::wstring out(n,L' ');MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8.data(),int(utf8.size()),out.data(),n);
    return out;
}
inline std::vector<fs::path> driverRoots(const fs::path &registration){
    json::Value registry;
    if(!readJson(registration,registry))return {};
    std::vector<fs::path> result;
    for(const char *key:{"runtime","external_drivers"}){
        const auto *list=registry.get(key);
        if(!list||list->type!=json::Value::Array||list->a.size()>128)continue;
        for(const auto &v:list->a){
            if(v.type!=json::Value::String||v.s.empty())continue;
            const fs::path parent(pathText(v.s));
            if(!parent.is_absolute())continue;
            if(std::strcmp(key,"runtime")==0){
                // SteamVR supports a shared model store as well as per-driver resources.
                result.push_back(parent/"resources"/"rendermodels");
                std::error_code ec;unsigned count=0;
                for(fs::directory_iterator it(parent/"drivers",ec),end;!ec&&it!=end&&count<192;it.increment(ec),++count)
                    result.push_back(it->path()/"resources"/"rendermodels");
            }else result.push_back(parent/"resources"/"rendermodels");
        }
    }
    return result;
}
inline fs::path findModel(const std::vector<fs::path> &roots, Driver kind, int hand){
    if(kind==Driver::None || unsigned(hand)>1)return {};
    const std::string side=hand?"right":"left";
    const auto exact=kind==Driver::Sense?"playstation_vr2_sense_"+side:
                     kind==Driver::Frame?"frame_controller_"+side:std::string();
    fs::path pimax;int best=-1;bool ambiguous=false;
    for(const auto &r:roots){
        std::error_code ec;
        if(!exact.empty()){
            auto candidate=r/exact/(exact+".json");
            if(fs::is_regular_file(candidate,ec))return candidate;
            continue;
        }
        const auto driverName=r.parent_path().parent_path().filename().u8string();
        unsigned count=0;
        for(fs::directory_iterator it(r,ec),end;!ec&&it!=end&&count<192;it.increment(ec),++count){
            const auto name=it->path().filename().u8string();
            const auto contains=[&](const char *s){return vrprompt::containsAscii(name.c_str(),s);};
            if(!contains(side.c_str()) || (!contains("pimax")&&!contains("crystal")&&!vrprompt::containsAscii(driverName.c_str(),"pimax"))) continue;
            if((kind==Driver::PimaxSword)!=contains("sword"))continue;
            auto candidate=it->path()/(name+".json");std::error_code exists;
            if(!fs::is_regular_file(candidate,exists))continue;
            if(contains("hmd")||contains("tracker")||contains("hand_tracking"))continue;
            const int rank=(contains("crystal")||contains("sword")?2:0)+(contains("controller")?1:0);
            if(rank>best){best=rank;pimax=candidate;ambiguous=false;}
            else if(rank==best && pimax!=candidate){
                std::error_code identityError;
                if(!fs::equivalent(pimax,candidate,identityError))ambiguous=true;
            }
        }
    }
    return ambiguous?fs::path():pimax;
}
} // namespace first_steps_driver_geometry
