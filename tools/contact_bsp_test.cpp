#include "../mod/src/contact_bsp.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace contact_bsp;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static bool near(float a,float b){return std::fabs(a-b)<.0001f;}
struct Scene { std::vector<Node> nodes;std::vector<contact_bsp::Plane> planes; };
static bool read(void *p,int index,Node &n,contact_bsp::Plane &plane){
    const auto &s=*(Scene*)p;if(index<0||size_t(index)>=s.nodes.size())return false;
    n=s.nodes[index];if(n.plane>=s.planes.size())return false;plane=s.planes[n.plane];return true;
}
int main(int argc,char **argv){
    Scene box{{{0,1,-1},{1,2,-1},{2,3,-1},{3,4,-1},{4,5,-1},{5,-1,-1}},
        {{{1,0,0},1},{{-1,0,0},1},{{0,1,0},1},{{0,-1,0},1},{{0,0,1},1},{{0,0,-1},1}}};
    contact_bsp::Result r;
    check(candidate(read,&box,0,{-2,0,0},{2,0,0},0,r)==ResultCode::Ok&&r.touching&&near(r.touch.fraction,.25f)&&near(r.touch.normal.x,-1),"native-style box segment");
    check(candidate(read,&box,0,{-2,0,0},{2,0,0},.1f,r)==ResultCode::Ok&&r.touching&&near(r.touch.fraction,.225f),"radius expands negative halfspace");
    check(candidate(read,&box,0,{2,0,0},{-2,0,0},.1f,r)==ResultCode::Ok&&r.touching&&near(r.touch.fraction,.225f)&&near(r.touch.normal.x,1),"opposite side");
    check(candidate(read,&box,0,{-2,1.05f,0},{2,1.05f,0},0,r)==ResultCode::Ok&&!r.touching,"centre segment misses edge");
    check(candidate(read,&box,0,{-2,1.05f,0},{2,1.05f,0},.1f,r)==ResultCode::Ok&&r.touching,"volume candidate catches edge");
    check(candidate(read,&box,0,{-2,1.2f,0},{2,1.2f,0},.1f,r)==ResultCode::Ok&&!r.touching,"volume clear miss");
    check(candidate(read,&box,0,{0,0,0},{0,0,0},.1f,r)==ResultCode::Ok&&r.startsInside,"overlap explicitly distinguished from impact");
    Scene split{{{0,-1,1},{1,-1,-1}},{{{1,0,0},-1},{{-1,0,0},-1}}};
    check(candidate(read,&split,0,{0,0,0},{3,0,0},.1f,r)==ResultCode::Ok&&r.touching&&near(r.touch.fraction,.3f),"positive subtree may contain solid");
    box.nodes[3].negative=0;
    check(candidate(read,&box,0,{-2,0,0},{2,0,0},.1f,r)==ResultCode::Limit,"cycle has bounded traversal");
    box.nodes[3].negative=3;
    check(candidate(read,&box,0,{-2,0,0},{2,0,0},.1f,r)==ResultCode::Invalid,"self cycle refused");
    // Optional private capture exported as node/plane table plus native control
    // rays. Not required by clean public builds and never contains native calls.
    if(argc==2){
        FILE *f=std::fopen(argv[1],"rb");check(f!=nullptr,"open private control");
        unsigned scenes=0;check(std::fread(&scenes,4,1,f)==1&&scenes<=128,"scene header");
        unsigned checked=0;
        for(unsigned si=0;si<scenes;++si){
            unsigned nn,np,nr;int root;
            check(std::fread(&nn,4,1,f)==1&&std::fread(&np,4,1,f)==1&&std::fread(&nr,4,1,f)==1&&std::fread(&root,4,1,f)==1&&nn<4096&&np<4096&&nr<4096,"control limits");
            Scene s;s.nodes.resize(nn);s.planes.resize(np);
            check(std::fread(s.nodes.data(),sizeof(Node),nn,f)==nn&&std::fread(s.planes.data(),sizeof(contact_bsp::Plane),np,f)==np,"control geometry");
            for(unsigned ri=0;ri<nr;++ri){
                float v[7];check(std::fread(v,sizeof(v),1,f)==1,"control ray");
                const auto status=candidate(read,&s,root,{v[0],v[1],v[2]},{v[3],v[4],v[5]},0,r);
                if(status!=ResultCode::Ok||!r.touching||r.startsInside||std::fabs(r.touch.fraction-v[6])>.006f){std::fprintf(stderr,"scene %u ray %u status %d t %.8f expected %.8f\n",si,ri,int(status),r.touch.fraction,v[6]);check(false,"captured native ray equivalence");}
                ++checked;
            }
        }
        std::fclose(f);std::printf("private native BSP control: %u rays PASS\n",checked);
    }
    std::puts("contact BSP: solid intervals, both branches, volume candidates, overlap and malformed trees PASS");
}
