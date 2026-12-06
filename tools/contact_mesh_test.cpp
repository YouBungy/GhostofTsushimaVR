#include "../mod/src/contact_mesh.h"
#include <cstdio>
#include <cstdlib>
using namespace contact_mesh;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
int main(){
    // At time zero the sphere overlaps two triangles of the same floor.
    // The face underneath it determines the depth even when the BVH visits
    // the neighbouring triangle's internal edge first.
    Triangle floor[2]={{{-1,-1,0},{1,1,0},{-1,1,0}},{{-1,-1,0},{1,-1,0},{1,1,0}}};
    for(unsigned order=0;order<2;++order){
        Mesh plane;check(plane.build(floor,2),"build split floor");
        for(float sign:{-1.f,1.f}){
            const V center{.012f,-.004f,sign*.012f};Touch contact;
            check(plane.sweep(center,center,.05f,contact)==Status::Hit&&contact.fraction==0&&
                  contact.normal.z*sign>.99999f,"initial mesh contact uses the closest face in either triangle order");
        }
        std::swap(floor[0],floor[1]);
    }
    std::vector<Triangle> tris;
    for(int x=0;x<32;++x)for(int y=0;y<32;++y){
        const float a=float(x),b=float(y),z=.02f*float((x+y)%5);
        tris.push_back({{a,b,z},{a+1,b,z},{a+1,b+1,z}});tris.push_back({{a,b,z},{a+1,b+1,z},{a,b+1,z}});
    }
    Mesh mesh;check(mesh.build(tris.data(),unsigned(tris.size())),"build scene");
    unsigned total=0;uint32_t seed=77;auto random=[&](){seed=1664525*seed+1013904223;return float(seed>>8)/16777216.f;};
    for(unsigned i=0;i<500;++i){
        const float x=-1+34*random(),y=-1+34*random(),r=.01f+.1f*random();
        const V from{x,y,1},to{x+.1f,y-.1f,-1};Touch fast,slow{};Stats stats;
        const auto status=mesh.sweep(from,to,r,fast,&stats);bool hit=false;
        for(const auto &t:tris){Touch h;const auto s=triangle(from,to,r,t.a,t.b,t.c,h);check(s!=Status::Invalid,"valid reference triangle");
            if(s==Status::Hit&&(!hit||h.fraction<slow.fraction)){hit=true;slow=h;}}
        check(status==(hit?Status::Hit:Status::Miss)&&(!hit||std::fabs(fast.fraction-slow.fraction)<1e-6f),"accelerated result matches full triangle sweep");
        check(stats.triangles<32,"local sweep does not scan entire scene");total+=stats.triangles;
    }
    Touch out;check(mesh.sweep({},{},0,out)==Status::Invalid,"zero radius refused");mesh.clear();
    check(mesh.sweep({},{},.1f,out)==Status::Invalid,"cleared scene cannot produce stale hits");
    std::printf("contact mesh: 500 exact comparisons PASS, average %.2f of 2048 triangles tested\n",float(total)/500);
}
