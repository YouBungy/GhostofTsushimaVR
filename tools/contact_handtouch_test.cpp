#include "../mod/src/contact_constraints.h"
#include "reference/tsushimavr_handtouch.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace contact_constraints;
static void check(bool value,const char *why){if(!value){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static bool close(V a,V b,float eps=.000003f){return length(sub(a,b))<=eps;}
// Run the unmodified upstream full Update/Apply, not a hand-written expected
// smoother. Our geometry discovery supplies equivalent measured support planes.
static void referenceParity(){
    tsv::handtouch::Hand reference;contact_handtouch::Response port;
    V last{};float worst=0;unsigned frames=0;
    float x=.15f,y=0;
    for(unsigned i=0;i<180;++i){
        if(i>=5&&i<15)x-=.015f;
        if(i==35)y=.103f; // go past the edge with almost no raw motion
        if(i==125){x=.2f;y=0;} // genuine withdrawal
        if(i>140&&i<150)x-=.02f;
        const V raw{x,y,0};const float dt=.011f;
        float points[5][3]{};for(auto &p:points){p[0]=x*100;p[1]=y*100;}
        const float anchor[3]={40,0,0};
        const auto cast=[&](const float *a,const float *b,float *at,float *normal){
            if(y>.1f||a[0]<=0||b[0]>0)return false;
            const float t=a[0]/(a[0]-b[0]);
            for(unsigned k=0;k<3;++k){at[k]=a[k]+(b[k]-a[k])*t;normal[k]=k==0?1.f:0.f;}
            return true;
        };
        reference.Update(anchor,points,true,dt,cast);
        Plane planes[64]{};const auto &c=reference.contact();
        for(int j=0;j<c.count;++j){
            const auto &p=c.planes[j];
            planes[j].normal={p.out[0],p.out[1],p.out[2]};
            float minimum=tsv::handtouch::kRadius[p.point];
            for(unsigned k=0;k<3;++k)minimum-=(points[p.point][k]-p.at[k])*p.out[k];
            planes[j].minimum=minimum*.01f;
        }
        port.Begin(dt,i?length(sub(raw,last)):0);
        const float *off=reference.offset();
        port.Finish(c.count,planes,{off[0]*.01f,off[1]*.01f,off[2]*.01f});
        float expected[3];tsv::handtouch::Apply(c,points,expected);
        const V wanted{expected[0]*.01f,expected[1]*.01f,expected[2]*.01f};
        const V actual=contact_handtouch::Apply(port.contact());
        worst=std::max(worst,length(sub(actual,wanted)));
        check(close(actual,wanted),"whole Update/Apply oracle: pressing, tangent, edge, recovery, withdrawal");
        last=raw;++frames;
    }
    std::printf("HandTouch original Update/Apply parity: %u frames, max error %.9f m\n",frames,worst);
    // Resolve two simultaneous planes and newer-pose extra, with actual donor
    // support radii folded into the adapter. Contact cannot be softened by averaging.
    float points[5][3]{};tsv::handtouch::Contact c;c.count=2;
    c.planes[0].point=0;c.planes[0].at[0]=10;c.planes[0].out[0]=1;
    c.planes[1].point=1;c.planes[1].at[1]=20;c.planes[1].out[1]=1;
    c.extra[0]=-2;c.extra[1]=1;
    contact_handtouch::Contact p;p.count=2;p.planes[0]={{1,0,0},.14f};p.planes[1]={{0,1,0},.23f};p.extra={-.02f,.01f,0};
    float expected[3];tsv::handtouch::Apply(c,points,expected);
    check(close(contact_handtouch::Apply(p),{expected[0]*.01f,expected[1]*.01f,expected[2]*.01f}),"new pose is clipped against both donor contact planes");
}
static bool world(void*,const Sweep *s,unsigned n,Hit *out){
    for(unsigned i=0;i<n;++i){out[i]={};if(s[i].to.x>=s[i].radius+.0011f||s[i].to.y>.1f)continue;
        out[i].touching=true;out[i].surface=1;out[i].normal={1,0,0};out[i].kind=Kind::World;
    }return true;
}
static void actualPublication(){
    State state;Point raw{{.2f,0,0},.04f,Part::Hand};
    Frame f{1,1000000000,true,false,true,&raw,1};auto r=state.step(f,world,nullptr);
    check(r.valid,"initial actual solver");raw.position.x=-.1f;f.sample+=11000000;
    const Point immutable=raw;r=state.step(f,world,nullptr);check(r.valid&&r.worldHand&&r.constrained,"world solve uses donor response");
    check(std::memcmp(&raw,&immutable,sizeof(raw))==0,"raw controller target remains unchanged");
    Point shown=raw;shown.position=add(raw.position,r.translation);shown.position.x+=.01f;
    Result published=r;published.translation=sub(shown.position,raw.position);
    check(state.publish(&raw,&shown,1,1,f.sample,true,false,published),"accept actual displayed IK pose");
    check(close(state.raw[0].position,raw.position)&&close(state.accepted[0],shown.position),"sweep starts at real published pose, speed stays raw");
    check(length(state.handTouch.contact().extra)==0,"final IK correction cannot become new world-edge glide");
    const State prior=state;auto duplicate=state.step(f,world,nullptr);
    check(close(duplicate.translation,published.translation)&&close(state.handTouch.contact().extra,prior.handTouch.contact().extra),"paired-eye duplicate does not decay or double apply");
    raw.position.y=.101f;f.sample+=11000000;r=state.step(f,world,nullptr);
    check(r.valid&&r.translation.x>0,"actual published hand glides off edge");
    f.epoch=2;f.sample+=11000000;r=state.step(f,world,nullptr);
    check(r.valid&&!r.constrained&&length(state.handTouch.contact().extra)==0,"new actor/scene epoch cannot retain prior follower");
    std::puts("Actual swept State publication: raw immutable, displayed feedback, paired eye, epoch PASS");
}
static void publicationOwnership(){
    State state;Point raw{{.20f,0,0},.025f,Part::Weapon},shown=raw;
    shown.position.y=-.25f;
    Result retained;retained.valid=retained.constrained=retained.worldWeapon=true;
    retained.translation={0,-.25f,0};retained.count=1;
    // The real adapter can retain a reachable grip and reset its resolver,
    // then publish that displayed geometry with a last contact descriptor.
    check(state.publish(&raw,&shown,1,1,1000000000,true,true,retained),"retained pose after reset publishes");
    check(close(state.accepted[0],shown.position),"retained pose remains actual CCD origin");
    Frame f{1,1014000000,true,true,true,&raw,1};
    const auto free=state.step(f,world,nullptr);
    check(free.valid&&!free.constrained&&length(free.translation)==0,
          "clear raw grip reunites exactly; external retained pose cannot start an edge follower");
    // A donor-owned edge follower is still clipped by final publication, but
    // unrelated IK/retention cannot increase it or turn it into another axis.
    contact_handtouch::Response response;response.Seed({.1f,0,0});response.Begin(.01f,0);
    response.Finish(0,nullptr,{});response.Published({.2f,.3f,0});
    check(close(response.contact().extra,{.1f,0,0}),"published correction cannot grow or rotate donor glide");
    response.Published({.04f,.3f,0});
    check(close(response.contact().extra,{.04f,0,0}),"published clipping can shorten owned glide");
}
static void deliberateWithdrawal(){
    State state;Point raw{{.2f,0,0},.025f,Part::Hand};
    Frame f{1,3000000000,true,false,true,&raw,1};
    check(state.step(f,world,nullptr).valid,"withdrawal initial pose");
    raw.position.x=-.1f;f.sample+=11000000;
    check(state.step(f,world,nullptr).constrained,"withdrawal pressure");
    raw.position.y=.101f;f.sample+=11000000;
    const auto edge=state.step(f,world,nullptr);
    check(edge.valid&&edge.translation.x>.1f,"edge still uses complete donor release response");
    raw.position.y+=.001f;f.sample+=11000000;
    check(state.step(f,world,nullptr).constrained,"tangent movement cannot erase an edge follower");
    raw.position.x=.2f;f.sample+=11000000;
    const auto withdrawn=state.step(f,world,nullptr);
    check(withdrawn.valid&&!withdrawn.constrained&&length(withdrawn.translation)==0,
          "deliberate withdrawal catching displayed hand returns exact tracking immediately");
}
static bool mixed(void *opaque,const Sweep *paths,unsigned n,Hit *hits){
    const bool body=*static_cast<bool*>(opaque);
    for(unsigned i=0;i<n;++i){
        hits[i]={};const auto &p=paths[i];const bool hand=p.part==Part::Hand;
        if((hand&&!body)||(hand?p.to.x:p.to.z)>=p.radius+.00099f)continue;
        auto &h=hits[i];h.touching=true;h.surface=hand?8:9;
        h.kind=hand?Kind::Player:Kind::World;h.normal=hand?V{1,0,0}:V{0,0,1};
    }return true;
}
static void mixedOwnership(){
    State state;bool body=true;
    Point points[2]={{{-.2f,0,0},.025f,Part::Hand},{{0,0,-.005f},.025f,Part::Weapon}};
    Frame f{1,4000000000,true,true,true,points,2};f.hasSeed=true;f.seedTranslation={.3f,0,.3f};
    auto r=state.step(f,mixed,&body);
    check(r.valid&&r.count==2&&r.worldWeapon&&r.translation.x>.2f,"first owned pose contains body and world stops");
    check(length(state.handTouch.contact().extra)==0&&length(state.handTouch.offset())==0,
          "discontinuous mixed placement cannot seed a world-only follower");
    body=false;f.sample+=10000000;r=state.step(f,mixed,&body);
    check(r.valid&&r.count==1&&r.worldWeapon&&r.translation.x==0,
          "support hand release removes body correction immediately while terrain stop remains");
    body=true;f.sample+=10000000;r=state.step(f,mixed,&body);
    check(r.valid&&r.count==2&&length(state.handTouch.offset())==0,"continuous mixed contacts also clear world-only response ownership");
    body=false;f.sample+=10000000;r=state.step(f,mixed,&body);
    check(r.valid&&r.translation.x==0,"repeated support release cannot create sideways edge glide");
}
static void actualReplay(Part part){
    State state;Point p{{.15f,0,0},.025f,part};
    Frame f{1,2000000000,true,true,true,&p,1};V shown{};
    const auto step=[&](){f.sample+=11000000;const auto r=state.step(f,world,nullptr);
        check(r.valid,"continuous response replay valid");shown=add(p.position,r.translation);return r;};
    step();for(unsigned i=0;i<15;++i){p.position.x-=.02f;step();}
    const V rest=shown;float staticError=0,tangentError=0,largestRelease=0;
    for(unsigned i=0;i<60;++i){step();staticError=std::max(staticError,length(sub(shown,rest)));}
    for(unsigned i=0;i<40;++i){p.position.y+=.001f;step();tangentError=std::max(tangentError,std::fabs(shown.y-p.position.y));}
    check(staticError<.000001f&&tangentError<.000001f,"held pressure never drifts; tangent movement stays immediate");
    p.position.y=.101f;step();V last=shown;
    for(unsigned i=0;i<90;++i){step();largestRelease=std::max(largestRelease,length(sub(shown,last)));
        check(shown.x<=last.x+.000001f,"release cannot oscillate");last=shown;}
    check(largestRelease<.025f&&length(sub(shown,p.position))<.001f,"bounded edge release rejoins tracking");
    std::printf("Actual %s replay: pressure drift %.6f mm, tangent error %.6f mm, max release step %.3f mm\n",
        part==Part::Hand?"hand":"katana",staticError*1000,tangentError*1000,largestRelease*1000);
}
int main(){referenceParity();actualPublication();publicationOwnership();deliberateWithdrawal();mixedOwnership();actualReplay(Part::Hand);actualReplay(Part::Weapon);}
