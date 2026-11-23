#include "../mod/src/contact_cache.h"
#include <cstdio>
#include <cstdlib>
using namespace contact_cache;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static Batch sample(){
    Batch b;b.complete=true;b.units=1;b.minimumNative={-10,-10,-10};b.maximumNative={10,10,10};
    Shape box;box.id=10;box.owner=20;box.type=0;box.kind=Kind::World;
    auto &s=box.solid;s.collider=box.id;s.shape=100;s.owner=box.owner;s.root=0;s.minimum={-1,-1,-1};s.maximum={1,1,1};
    s.nodes={{0,1,-1},{1,2,-1},{2,3,-1},{3,4,-1},{4,5,-1},{5,-1,-1}};
    s.planes={{{1,0,0},1},{{-1,0,0},1},{{0,1,0},1},{{0,-1,0},1},{{0,0,1},1},{{0,0,-1},1}};
    for(unsigned i=0;i<4;++i)s.world[i*5]=1;b.shapes.push_back(box);
    Shape ball;ball.id=11;ball.owner=21;ball.type=1;ball.kind=Kind::World;
    ball.round={ball.id,101,ball.owner,8,1,{4,0,0},{{.5f,0,0},{0,.5f,0},{0,0,.5f}}};b.shapes.push_back(ball);
    Shape ground;ground.id=12;ground.type=3;ground.kind=Kind::World;
    ground.terrain={{{-5,-5,-2},{5,-5,-2},{5,5,-2}},{{-5,-5,-2},{5,5,-2},{-5,5,-2}}};b.shapes.push_back(ground);
    return b;
}
static float face(const std::shared_ptr<const Scene> &scene){
    QueryContext q{scene.get(),scene->epoch,scene->time,true,true};
    Sweep ray{{-3,0,0},{2,0,0},.05f,Part::Hand};Hit hit;
    check(contact_scene::query(&q,&ray,1,&hit)&&hit.touching&&hit.surface==10,"cached real scene produces box contact");
    return hit.point.x;
}
int main(){
    Batch b=sample();Cache cache;uint64_t t=1000000000;
    auto first=cache.prepare(b,1,t);check(first&&cache.stats.built==3&&cache.stats.reused==0,"initial mesh preparation");
    check(first->motion.size()==3&&!first->motion[0].known,"newly acquired collider has unknown motion");
    check(std::fabs(face(first)+1)<1e-5,"original cube face");
    b.maximumNative.x=9;auto second=cache.prepare(b,1,t+=10000000);
    check(second&&cache.stats.built==0&&cache.stats.reused==3&&first->surfaces[0]==second->surfaces[0],"unchanged surfaces reuse actual BVH ownership");
    check(second->time==t&&second->maximum.x==9&&first->maximum.x==10,"fresh coverage and time without mutating published scene");
    V velocity;check(second->motion[0].velocity({},velocity)&&length(velocity)==0,"unchanged source establishes stationary motion");
    b.shapes[0].solid.world[12]=.25f;auto moved=cache.prepare(b,1,t+=10000000);
    check(moved&&cache.stats.built==1&&cache.stats.reused==2&&std::fabs(face(moved)+.75f)<1e-5,"changed transform rebuilds correct face only");
    check(moved->motion[0].velocity({-.75f,0,0},velocity)&&std::fabs(velocity.x-25.f)<1e-4,"real cache supplies moving contact speed in metres/second");
    auto stopped=cache.prepare(b,1,t+=10000000);
    check(stopped&&stopped->surfaces[0]==moved->surfaces[0]&&stopped->motion[0].velocity({},velocity)&&length(velocity)==0,"cached geometry does not retain last frame's nonzero motion");
    check(moved->motion[0].velocity({},velocity)&&std::fabs(velocity.x-25.f)<1e-4,"new scene does not overwrite published motion");
    check(std::fabs(face(first)+1)<1e-5,"published old scene survives cache replacement unchanged");
    b.shapes[0].owner++;auto replaced=cache.prepare(b,1,t+=10000000);
    check(replaced&&cache.stats.built==1&&!replaced->motion[0].known,"owner identity changes invalidate geometry and motion continuity");
    b.shapes[0].kind=Kind::Player;check(cache.prepare(b,1,t+=10000000)&&cache.stats.built==1,"classification is part of cache identity");
    b.shapes[1].round.axes[0].x=.6f;check(cache.prepare(b,1,t+=10000000)&&cache.stats.built==1,"round geometry change rebuilt");
    b.shapes[2].terrain[0].a.z=-2.1f;check(cache.prepare(b,1,t+=10000000)&&cache.stats.built==1,"terrain data change rebuilt");
    std::swap(b.shapes[0],b.shapes[2]);check(cache.prepare(b,1,t+=10000000)&&cache.stats.reused==3,"native candidate order does not rebuild unchanged geometry");
    Shape removed=b.shapes.back();b.shapes.pop_back();check(cache.prepare(b,1,t+=10000000)&&cache.stats.reused==2,"absent collider removed from scene");
    b.shapes.push_back(removed);check(cache.prepare(b,1,t+=10000000)&&cache.stats.built==1,"reappearing collider is freshly prepared");
    check(cache.prepare(b,2,t+=10000000)&&cache.stats.built==3,"world epoch invalidates all cached geometry");
    check(cache.prepare(b,2,t+=100000001)&&cache.stats.built==3,"long acquisition gap discards ownership continuity");
    check(cache.prepare(b,2,--t)&&cache.stats.built==3,"time rollback discards ownership continuity");
    b.originNative.x=1;check(cache.prepare(b,2,t+=10000000)&&cache.stats.built==3,"origin rebase never reuses old local mesh");
    b.units=2;check(cache.prepare(b,2,t+=10000000)&&cache.stats.built==3,"unit change invalidates old metre geometry");
    check(!cache.prepare(b,2,t+=10000000,1),"cache budget cannot publish partial geometry");
    check(cache.prepare(b,2,t+=10000000)&&cache.stats.built==3,"budget failure clears retained entries");
    b.complete=false;check(!cache.prepare(b,2,t+=10000000),"failed acquisition cannot refresh cached old world");
    b.complete=true;check(cache.prepare(b,2,t+=10000000)&&cache.stats.built==3,"failed acquisition resets reuse");
    b.shapes.push_back(b.shapes[0]);check(!cache.prepare(b,2,t+=10000000),"duplicate owner surface is not published twice");
    check(std::fabs(face(first)+1)<1e-5,"invalid replacement cannot mutate a reader's acquired scene");
    std::puts("owned contact cache: exact immutable reuse, fresh coverage, changed geometry/owner/origin/epoch and bounded failure PASS");
}
