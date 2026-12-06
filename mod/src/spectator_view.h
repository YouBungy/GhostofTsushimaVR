#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace spectator {
struct Size {unsigned w=0,h=0;};
inline Size captureSize(unsigned w,unsigned h,unsigned desktopW,unsigned desktopH){
    if(!w||!h||!desktopW||!desktopH)return {};
    // Keep the source aspect and bound the private color/depth pair to the
    // number of pixels actually used by one 1080p desktop image per eye.
    const double pixels=std::min(double(desktopW)*desktopH,1920.*1080.);
    const double scale=std::min(1.,std::sqrt(pixels/(double(w)*h)));
    return {std::max(1u,unsigned(w*scale)),std::max(1u,unsigned(h*scale))};
}
// The HWND can display only part of a square VR back buffer. Map the
// visible client pixels back through DXGI scaling before fitting the recording.
struct WindowArea {float x=0,y=0,w=1,h=1;};
inline WindowArea presentationArea(float sourceW,float sourceH,float bufferW,float bufferH,
        float clientW,float clientH,float left,float top,float right,float bottom,
        bool unscaled,bool preserveAspect,bool rtl,float& aspect){
    float scaleX=clientW/sourceW,scaleY=clientH/sourceH,ox=0,oy=0;
    if(unscaled){scaleX=scaleY=1;ox=rtl?clientW-sourceW:0;}
    else if(preserveAspect){scaleX=scaleY=std::min(scaleX,scaleY);ox=(clientW-sourceW*scaleX)*.5f;oy=(clientH-sourceH*scaleY)*.5f;}
    left=std::max(left,ox);top=std::max(top,oy);
    right=std::min(right,ox+sourceW*scaleX);bottom=std::min(bottom,oy+sourceH*scaleY);
    if(right<=left||bottom<=top){aspect=0;return {0,0,0,0};}
    aspect=(right-left)/(bottom-top);
    return {(left-ox)/(scaleX*bufferW),(top-oy)/(scaleY*bufferH),
            (right-left)/(scaleX*bufferW),(bottom-top)/(scaleY*bufferH)};
}
struct V3 {float x=0,y=0,z=0;};
inline V3 add(V3 a,V3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V3 sub(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V3 mul(V3 a,float t){return {a.x*t,a.y*t,a.z*t};}
inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
struct Q {float x=0,y=0,z=0,w=1;};
inline Q inv(Q q){return {-q.x,-q.y,-q.z,q.w};}
inline V3 rot(Q q,V3 v){V3 axis{q.x,q.y,q.z};V3 t=mul(cross(axis,v),2);return add(v,add(mul(t,q.w),cross(axis,t)));}
inline Q average(Q a,Q b){
    float sign=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0?-1.f:1.f;
    Q c{a.x+b.x*sign,a.y+b.y*sign,a.z+b.z*sign,a.w+b.w*sign};
    float n=std::sqrt(c.x*c.x+c.y*c.y+c.z*c.z+c.w*c.w);
    return n>.01f?Q{c.x/n,c.y/n,c.z/n,c.w/n}:a;
}
struct Eye {Q q;V3 p;float side[4]{};unsigned dw=0,dh=0;float nearM=0;};
struct View {Q q;V3 p;float tx=1,ty=9.f/16.f;};
struct EyeCB {float row[3][4]{},bounds[4]{},depth[4]{};};
struct Bars {
    float sourceTop=0,sourceBottom=0,top=0,bottom=0;
    bool active()const{return bottom>top&&sourceBottom>sourceTop;}
    bool same(const Bars& b)const{return sourceTop==b.sourceTop&&sourceBottom==b.sourceBottom&&top==b.top&&bottom==b.bottom;}
};
struct SceneCB {EyeCB eye[2];float view[4]{},aperture[4]{};};
struct QuadCB {float clip[4][4]{},uv[4]{},tint[4]{1,1,1,1},flags[4]{};};
struct Cuts {float rect[18][4]{};};
inline bool sane(const Eye& e){
    const float n=e.q.x*e.q.x+e.q.y*e.q.y+e.q.z*e.q.z+e.q.w*e.q.w;
    return n>.99f&&n<1.01f&&std::isfinite(e.p.x+e.p.y+e.p.z)&&
        e.side[0]<e.side[1]&&e.side[3]<e.side[2]&&e.side[0]>-1.56f&&e.side[1]<1.56f&&e.side[2]<1.56f&&e.side[3]>-1.56f;
}
inline View camera(const Eye& a,const Eye* b,float aspect=16.f/9.f){
    View c;c.q=b?average(a.q,b->q):a.q;c.p=b?mul(add(a.p,b->p),.5f):a.p;
    // Project the four actual corners into head space. Both vertical edges
    // must cover the output; the left and right wings may come from different eyes.
    float left=0,right=0,up=8,down=8;
    const Eye* eyes[2]={&a,b};
    for(const Eye* eye:eyes)if(eye){
        float upper=8,lower=8,outerLeft=-8,outerRight=-8;
        for(unsigned i=0;i<4;i++){
            const V3 ray=rot(inv(c.q),rot(eye->q,{std::tan(eye->side[i&1]),std::tan(eye->side[(i&2)?2:3]),-1.f}));
            if(ray.z>=-.01f)continue;
            const float x=ray.x/-ray.z,y=ray.y/-ray.z;
            outerLeft=std::max(outerLeft,-x);outerRight=std::max(outerRight,x);
            if(i&2)upper=std::min(upper,y);else lower=std::min(lower,-y);
        }
        left=std::max(left,outerLeft);right=std::max(right,outerRight);
        up=std::min(up,upper);down=std::min(down,lower);
    }
    c.tx=std::clamp(std::min(std::min(left,right),std::min(up,down)*aspect),.05f,8.f);
    c.ty=c.tx/aspect;return c;
}
inline EyeCB pack(const View& c,const Eye& e){
    EyeCB k{};const auto to=[&](V3 a){return rot(inv(e.q),rot(c.q,a));};
    const V3 x=to({1,0,0}),y=to({0,1,0}),z=to({0,0,1}),o=rot(inv(e.q),sub(c.p,e.p));
    const V3 rows[3]={{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}};
    for(int i=0;i<3;++i){k.row[i][0]=rows[i].x;k.row[i][1]=rows[i].y;k.row[i][2]=rows[i].z;}
    k.row[0][3]=o.x;k.row[1][3]=o.y;k.row[2][3]=o.z;
    for(int i=0;i<4;++i)k.bounds[i]=std::tan(e.side[i]);
    k.depth[0]=e.nearM;k.depth[1]=float(e.dw);k.depth[2]=float(e.dh);return k;
}
// Map the bars baked into an eye image back into the centered recording.
inline void framePicture(SceneCB& cb,const Bars& bars,const View* center=nullptr,const Eye* eye=nullptr){
    if(!bars.active())return;
    float top=bars.sourceTop,bottom=bars.sourceBottom;
    if(center&&eye){
        const float upper=std::tan(eye->side[2]),lower=std::tan(eye->side[3]);
        auto project=[&](float y){
            const auto v=rot(inv(center->q),rot(eye->q,{0,upper+y*(lower-upper),-1}));
            return v.z<-.01f?.5f*(1.f-v.y/(-v.z*center->ty)):y;
        };
        top=std::clamp(project(top),0.f,1.f);bottom=std::clamp(project(bottom),0.f,1.f);
    }
    if(bottom<=top)return;
    cb.aperture[0]=top;cb.aperture[1]=bottom;cb.aperture[2]=bars.top;cb.aperture[3]=bars.bottom;
}
enum class HudPart { Hidden, Panel, Wrist, Gauge, Cutout, Fullscreen };
template<class Classify,class Paint>
inline void hudDrawOrder(unsigned n,bool screen,bool flat,bool haveAtlas,bool noPanel,Classify classify,Paint paint){
    if(screen){
        if(!haveAtlas||noPanel)return;
        for(unsigned i=0;i<n;i++)if(classify(i)==HudPart::Panel){paint(HudPart::Fullscreen,i);return;}
        // A redirected theatre HUD is delivered separately even when no XR panel was needed.
        if(flat)paint(HudPart::Fullscreen,n);
        return;
    }
    for(unsigned i=0;i<n;i++){
        const auto part=classify(i);if(part!=HudPart::Hidden)paint(part,i);
    }
}
inline void fullscreen(QuadCB &q){
    for(unsigned k=0;k<4;++k){q.clip[k][0]=(k&1)?1.f:-1.f;q.clip[k][1]=(k&2)?-1.f:1.f;q.clip[k][2]=.5f;q.clip[k][3]=1.f;}
}
inline bool place(QuadCB& q,const View& c,Q facing,V3 p,float w,float h){
    bool inFront=false;
    for(unsigned k=0;k<4;++k){
        const V3 point=add(p,rot(facing,{(k&1?.5f:-.5f)*w,(k&2?-.5f:.5f)*h,0}));
        const V3 v=rot(inv(c.q),sub(point,c.p));const float z=-v.z;
        q.clip[k][0]=v.x/c.tx;q.clip[k][1]=v.y/c.ty;q.clip[k][2]=z-.001f;q.clip[k][3]=z;
        inFront|=z>.001f;
    }
    return inFront;
}
}
