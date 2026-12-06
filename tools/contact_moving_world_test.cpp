#include "../mod/src/contact_cache.h"
#include "../mod/src/contact_runtime.h"
#include <cstdio>
#include <cstdlib>
using namespace contact_cache;
static unsigned samples=0,errors=0;
static void expect(bool v,const char *s){++samples;if(!v){++errors;if(errors<24)std::fprintf(stderr,"%s\n",s);}}
static void roundBodyDuringTurn(){
    const uint64_t t=1000000000ull,after=t+40000000;
    for(float direction:{1.f,-1.f})for(int shape:{0,1,2,3}){
        const float theta=shape==3?3.14159265f:.57f,u=std::cos(theta),v=std::sin(theta);
        Batch batch;batch.complete=true;batch.units=1;batch.minimumNative={-2,-2,-2};batch.maximumNative={2,2,2};
        Shape s;s.id=7;s.owner=19;s.type=1;s.kind=Kind::Living;auto &r=s.round;r={7,81,19,8,1};
        r.center={-.13f*direction,0,0};r.axes[0]={.04f,0,0};r.axes[1]={0,shape==0?.04f:shape==1?.04f:.082f,0};r.axes[2]={0,0,shape==0?.04f:.12f};
        batch.shapes.push_back(s);Cache c;auto prev=c.prepare(batch,1,t);expect(bool(prev),"rotating body primed");
        auto &m=batch.shapes[0].round;m.center.x=.13f*direction;
        for(V &p:m.axes)p={u*p.x-v*p.y,v*p.x+u*p.y,p.z};
        auto current=c.prepare(batch,1,after);expect(bool(current),"rotating body measured");
        QueryContext q{current.get(),1,after,true,true};q.previousWorldSample=t;
        for(Part part:{Part::Hand,Part::Weapon}){
            Sweep path{{},{},.012f,part,t,after};Hit h;expect(contact_scene::query(&q,&path,1,&h),"rotating actor query");
            // A sphere or an upright circular body yawing about its symmetry axis
            // presents the identical material volume during this translation.
            expect(h.touching==(shape<=1&&part==Part::Hand),"moving turning round body with living weapon exclusion");
        }
    }
}
int main(){
    roundBodyDuringTurn();
    const uint64_t old=1000000000u,now=old+40000000;
    for(Kind kind:{Kind::World,Kind::Living,Kind::ActorAttachment})for(int primitive:{0,1})for(float sign:{-1.f,1.f}){
        Batch batch;batch.complete=true;batch.units=1;batch.minimumNative={-2,-2,-2};batch.maximumNative={2,2,2};
        Shape shape;shape.id=73;shape.owner=151;shape.type=primitive;shape.kind=kind;
        if(primitive)shape.round={73,81,151,8,1,{-.125f*sign,0,0},{{.027f,0,0},{0,.12f,0},{0,0,.12f}}};
        else{auto &v=shape.solid;v.collider=73;v.shape=81;v.owner=151;v.root=0;v.minimum={-.027f,-.12f,-.12f};v.maximum={.027f,.12f,.12f};
            v.nodes={{0,1,-1},{1,2,-1},{2,3,-1},{3,4,-1},{4,5,-1},{5,-1,-1}};
            v.planes={{{1,0,0},.027f},{{-1,0,0},.027f},{{0,1,0},.12f},{{0,-1,0},.12f},{{0,0,1},.12f},{{0,0,-1},.12f}};
            for(int j=0;j<4;++j)v.world[5*j]=1;v.world[12]=-.125f*sign;}
        batch.shapes.push_back(shape);Cache cache;auto first=cache.prepare(batch,1,old);expect(bool(first),"initial scene");
        auto &n=batch.shapes[0];if(primitive)n.round.center.x=.125f*sign;else n.solid.world[12]=.125f*sign;
        auto next=cache.prepare(batch,1,now);expect(bool(next),"updated scene");
        // Exercise the two solver poses as well as narrow and broad queries.
        for(bool carried:{false,true}){
            contact_runtime::Frame f;f.epoch=1;f.tick=1;f.time=old;f.hands=!carried;f.weapons=carried;
            f.hand[1].valid=true;f.hand[1].palm=f.hand[1].wrist={0,0,carried?.24f:0};
            if(carried){auto &h=f.hand[1];h.item=88;h.weapons=1;h.weapon[0]={{0,0,-.10f},{0,0,.10f},.008f};}
            contact_runtime::Resolver solver;auto start=solver.step(f,first);expect(start.valid[1],"first anchored pose valid");
            ++f.tick;f.time+=33000000;auto before=solver.step(f,first);expect(before.valid[1],"previous same-scene pose valid");
            ++f.tick;f.time=now+8000000;auto moved=solver.step(f,next);
            const bool shouldBlock=kind==Kind::World||(!carried&&kind==Kind::Living);
            expect(moved.valid[1],"moving scene commits");
            expect(moved.translation[1].x*sign>(shouldBlock?.14f:-.001f),"shown pose follows colliding side");
            if(!shouldBlock)expect(length(moved.translation[1])<.001f,"actor exclusion preserves shown controller pose");
            ++f.tick;f.time+=10000000;auto hold=solver.step(f,next);
            expect(hold.valid[1]&&(!shouldBlock||hold.translation[1].x*sign>.14f),"replacement stays on prevailing side");
        }
        for(Part part:{Part::Hand,Part::Weapon})for(int phase:{0,1,2,3,4}){
            QueryContext ctx{next.get(),1,now+8000000u,true,true};Sweep sw{{},{},.012f,part,old+33000000,ctx.time};
            if(phase==1)sw.fromTime=sw.toTime;
            if(phase==3)sw.from.y=sw.to.y=.32f;
            if(phase==4){sw.from.x=.25f*sign;sw.to.x=.50f*sign;}
            ctx.previousWorldSample=phase==2?now:old;
            Hit hit;const bool valid=contact_scene::query(&ctx,&sw,1,&hit);
            expect(valid,"valid tested motion");const bool want=!phase && (kind==Kind::World||(kind==Kind::Living&&part==Part::Hand));
            expect(hit.touching==want,want?"missed measured crossing":"phantom or replayed contact");
            if(hit.touching){expect(hit.normal.x*sign>.97f,"correct side after movement");expect(hit.point.x*sign>.14f,"contact belongs to current surface");
                expect(hit.motionKnown&&hit.surfaceVelocity.x*sign>6.f,"sensed relative impact speed");}
        }
    }
    printf("moving-world: %u checks, %u failed\n",samples,errors);return errors?1:0;
}
