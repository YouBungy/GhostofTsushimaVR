#include "../mod/src/contact_solid_mesh.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <chrono>
using namespace contact_solid_mesh;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
struct Scene{std::vector<Node> nodes;std::vector<contact_bsp::Plane> planes;};
static bool read(void *p,int i,Node &n,contact_bsp::Plane &plane){auto &s=*(Scene*)p;if(i<0||size_t(i)>=s.nodes.size())return false;n=s.nodes[i];if(n.plane>=s.planes.size())return false;plane=s.planes[n.plane];return true;}
static bool emit(void *p,const Triangle &t){((std::vector<Triangle>*)p)->push_back(t);return true;}
static Status sweep(const std::vector<Triangle> &mesh,V from,V to,float radius,Touch &out){
    bool found=false;out={};for(const auto &t:mesh){Touch hit;const auto s=triangle(from,to,radius,t.a,t.b,t.c,hit);
        if(s==Status::Invalid)return s;if(s==Status::Hit&&(!found||hit.fraction<out.fraction)){out=hit;found=true;}}
    return found?Status::Hit:Status::Miss;
}
int main(int argc,char **argv){
    Scene box{{{0,1,-1},{1,2,-1},{2,3,-1},{3,4,-1},{4,5,-1},{5,-1,-1}},
        {{{1,0,0},1},{{-1,0,0},1},{{0,1,0},1},{{0,-1,0},1},{{0,0,1},1},{{0,0,-1},1}}};
    std::vector<Triangle> mesh;
    check(build(read,&box,0,{-1,-1,-1},{1,1,1},emit,&mesh)==BuildResult::Ok&&mesh.size()==12,"box has six faces with duplicate planes removed");
    Touch hit;
    check(sweep(mesh,{-2,0,0},{2,0,0},.1f,hit)==Status::Hit&&std::fabs(hit.fraction-.225f)<1e-5f,"exact face sweep");
    check(sweep(mesh,{-2,1.05f,0},{2,1.05f,0},.1f,hit)==Status::Hit&&std::fabs(hit.fraction-float((1-std::sqrt(.0075))/4))<1e-5f,"rounded edge, not inflated halfspace box");
    check(sweep(mesh,{-2,1.08f,1.08f},{2,1.08f,1.08f},.1f,hit)==Status::Miss,"sharp-corner broad-phase false hit rejected");
    // Split the box into two solid cells. Outside first entry must be identical,
    // even though the intermediate partition contributes internal triangles.
    Scene split=box;split.nodes.push_back({6,0,8});split.planes.push_back({{1,0,0},0});
    for(unsigned i=0;i<6;++i){auto n=box.nodes[i];if(n.negative>=0)n.negative+=8;split.nodes.push_back(n);}
    // The copy starts at index 8; node 7 is a deliberately unused empty node.
    split.nodes.insert(split.nodes.begin()+7,{0,-1,-1});
    std::vector<Triangle> halves;
    check(build(read,&split,6,{-1,-1,-1},{1,1,1},emit,&halves)==BuildResult::Ok,"both solid cells compile");
    for(unsigned i=0;i<1000;++i){const float y=-1.3f+2.6f*float(i)/999;Touch a,b;
        const auto sa=sweep(mesh,{-2,y,.2f},{2,y,.2f},.1f,a),sb=sweep(halves,{-2,y,.2f},{2,y,.2f},.1f,b);
        check(sa==sb&&(sa!=Status::Hit||std::fabs(a.fraction-b.fraction)<.0001f),"solid partitions preserve outside first entry");}
    box.nodes[3].negative=0;mesh.clear();
    check(build(read,&box,0,{-1,-1,-1},{1,1,1},emit,&mesh)==BuildResult::Invalid,"malformed cycle rejected");
    if(argc==2){
        FILE *f=std::fopen(argv[1],"rb");check(f!=nullptr,"open private control");unsigned scenes;
        check(std::fread(&scenes,4,1,f)==1&&scenes<128,"scene count");unsigned checked=0;
        for(unsigned si=0;si<scenes;++si){
            unsigned nn,np,nr;int root;float bounds[6];
            check(std::fread(&nn,4,1,f)==1&&std::fread(&np,4,1,f)==1&&std::fread(&nr,4,1,f)==1&&std::fread(&root,4,1,f)==1&&nn<4096&&np<4096&&nr<4096,"control limits");
            check(std::fread(bounds,sizeof bounds,1,f)==1,"bounds");Scene s;s.nodes.resize(nn);s.planes.resize(np);
            check(std::fread(s.nodes.data(),sizeof(Node),nn,f)==nn&&std::fread(s.planes.data(),sizeof(contact_bsp::Plane),np,f)==np,"geometry");
            mesh.clear();const auto began=std::chrono::steady_clock::now();
            const auto result=build(read,&s,root,{bounds[0],bounds[1],bounds[2]},{bounds[3],bounds[4],bounds[5]},emit,&mesh);
            const auto elapsed=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-began).count();
            std::printf("native scene %u: nodes=%u triangles=%zu preparation_us=%lld status=%d\n",si,nn,mesh.size(),(long long)elapsed,int(result));
            check(result==BuildResult::Ok&&!mesh.empty(),"native solid preparation");
            for(unsigned ri=0;ri<nr;++ri){float v[7];check(std::fread(v,sizeof v,1,f)==1,"ray");Touch t;
                const auto status=sweep(mesh,{v[0],v[1],v[2]},{v[3],v[4],v[5]},.0001f,t);
                if(status!=Status::Hit||std::fabs(t.fraction-v[6])>.006f){std::fprintf(stderr,"scene %u ray %u status %d t %.8f expected %.8f\n",si,ri,int(status),t.fraction,v[6]);
                    for(float x:v)std::fprintf(stderr," %.8f",x);std::fprintf(stderr,"\n");
                    for(const auto &p:s.planes)std::fprintf(stderr,"plane %.8f %.8f %.8f d %.8f\n",p.normal.x,p.normal.y,p.normal.z,p.distance);
                    for(const auto &t:mesh){V n;const V from{v[0],v[1],v[2]},to{v[3],v[4],v[5]};normal(cross(sub(t.b,t.a),sub(t.c,t.a)),n);
                        if(n.x<-.7f){const float t0=(.0001f-dot(sub(from,t.a),n))/dot(sub(to,from),n);const V at=sub(add(from,mul(sub(to,from),t0)),mul(n,.0001f));
                            std::fprintf(stderr,"face t %.8f closest error %.8f normal %.8f %.8f %.8f\n",t0,length(sub(at,closestTriangle(at,t.a,t.b,t.c))),n.x,n.y,n.z);}}
                    check(false,"native tiny-volume equivalence");}
                ++checked;
            }
        }
        std::fclose(f);std::printf("private native solid mesh control: %u rays PASS\n",checked);
    }
    std::puts("solid mesh: exact sphere/face/edge/corner contacts and partition equivalence PASS");
}
