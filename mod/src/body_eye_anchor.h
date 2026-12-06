#pragma once
#include <cmath>
#include <cstdint>

// Horizontal camera anchor in the pose's model frame. Body/hip squaring is a
// render-only rotation: it must not rotate the eye offset a second time.
namespace body_eye_anchor {
inline bool finitePosition(const float *xyz) {
    return std::isfinite(xyz[0])&&std::isfinite(xyz[1])&&std::isfinite(xyz[2]);
}
inline bool usableHead(const float *matrix) {
    const float scale2=matrix[0]*matrix[0]+matrix[1]*matrix[1]+matrix[2]*matrix[2];
    return std::isfinite(scale2)&&scale2>=.0001f&&finitePosition(matrix+12);
}

// Only the simulated tick owns the camera anchor and its body/height filters.
// The frozen-eye diagnostic compares two native head samples without running
// a second camera solve or publishing an alternate body target.
struct StereoSample {
    const void *node=nullptr,*joints=nullptr;
    unsigned frame=0,scene=0;
    uint64_t rig=0;
    float head[3]{};
    bool haveHead=false;
    void publish(const void *n,const void *j,unsigned epoch,uint64_t generation,unsigned f,const float *p) {
        node=n;joints=j;scene=epoch;rig=generation;frame=f;haveHead=p && finitePosition(p);
        if(haveHead)for(unsigned i=0;i<3;++i)head[i]=p[i];
    }
    bool follows(const void *n,const void *j,unsigned epoch,uint64_t generation,unsigned previous,unsigned current) const {
        return node && node==n && joints==j && scene==epoch && rig==generation && frame==previous && current==frame+1u;
    }
    float nativeDisplacement(const float *p) const {
        if(!haveHead || !finitePosition(p))return 0;
        const float x=p[0]-head[0],y=p[1]-head[1],z=p[2]-head[2];
        return std::sqrt(x*x+y*y+z*z);
    }
};

// An authored head can move half a metre during a blocked stride or dodge.
// Only a discontinuity of the player root/scene warrants snapping that lean.
struct WalkingRootHistory {
    const void *node=nullptr;
    uint64_t rig=0,at=0;
    unsigned scene=0;
    float root[3]{};

    bool update(bool onFoot,const void *nextNode,uint64_t nextRig,unsigned nextScene,
                const float *nextRoot,float unitsPerMeter,uint64_t now) {
        if(!onFoot || !nextNode || !nextRoot || !(unitsPerMeter>0) ||
           !std::isfinite(unitsPerMeter) || !finitePosition(nextRoot)){
            node=nullptr;
            return false;
        }
        const bool continuous=node==nextNode && rig==nextRig && scene==nextScene &&
            now>=at && now-at<=150 &&
            std::hypot(nextRoot[0]-root[0],nextRoot[1]-root[1],nextRoot[2]-root[2])<unitsPerMeter;
        node=nextNode;rig=nextRig;scene=nextScene;at=now;
        for(int axis=0;axis<3;++axis)root[axis]=nextRoot[axis];
        return continuous;
    }
};
// A blocked step can turn the native model between the movement update,
// animation job and camera read. A model-relative yaw is only valid in the
// axes where it was measured. Carry one world heading across those stages.
struct WalkingHeading {
    float world=NAN;
    uint32_t frame=0;
    bool current(uint32_t now)const {
        return now-frame<=2u && std::isfinite(world);
    }
    WalkingHeading follow(float wanted,float initial,float playerTurn,float maxStep,uint32_t now) const {
        if(!std::isfinite(wanted) || !std::isfinite(initial) ||
           !std::isfinite(playerTurn) || !std::isfinite(maxStep) || maxStep<0.f)return {};
        if(!current(now))return {initial,now};
        const float start=world+playerTurn;
        const float remaining=std::remainder(wanted-start,6.283185307f);
        const float change=std::fmax(-maxStep,std::fmin(maxStep,remaining));
        return {std::remainder(start+change,6.283185307f),now};
    }
    float relative(const float *root,uint32_t now,float fallback)const {
        if(!root || !current(now))return fallback;
        const float len=std::hypot(root[0],root[1]);
        if(!std::isfinite(len) || len<.0001f)return fallback;
        return std::remainder(world-std::atan2(root[1],root[0]),6.283185307f);
    }
};

// The eye offset in front of the face follows the drawn heading. With a
// freely animated head, the measured lean instead follows the native skeleton
// and the camera's horizontal filter. Save those contributions separately.
struct WalkingOffsets {
    float face[2]{},native[2]{},oldFace[2]{},oldNative[2]{};
    bool have=false,hasNative=false;
    static float dot(const float a[3],const float b[3]){
        return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
    }
    void capture(const float forward[3],const float left[3],float bodyYaw,float eyeForward,float eyeLeft,
                 const float *headLean,float gain){
        have=std::isfinite(eyeForward)&&std::isfinite(eyeLeft)&&std::isfinite(bodyYaw)&&
            std::fabs(dot(forward,forward)-1.f)<.01f&&std::fabs(dot(left,left)-1.f)<.01f;
        hasNative=headLean!=nullptr;
        if(!have)return;
        face[0]=eyeForward;face[1]=eyeLeft;
        for(int k=0;k<2;++k)oldFace[k]=forward[k]*face[0]+left[k]*face[1];
        if(hasNative){
            const float f=dot(headLean,forward)*gain,l=dot(headLean,left)*gain;
            const float c=std::cos(bodyYaw),s=std::sin(bodyYaw);
            native[0]=c*f-s*l;native[1]=s*f+c*l;
            for(int k=0;k<2;++k)oldNative[k]=forward[k]*f+left[k]*l;
            have=std::isfinite(native[0])&&std::isfinite(native[1]);
        }
    }
    void followHeading(const float matrix[16],float bodyYaw,float blend,float eye[3])const{
        if(!have||!std::isfinite(bodyYaw)||!std::isfinite(blend))return;
        float up[3]={matrix[8],matrix[9],matrix[10]},fwd[3]={matrix[0],matrix[1],matrix[2]};
        const float ul=std::sqrt(dot(up,up));if(!std::isfinite(ul)||ul<.0001f)return;
        for(float &v:up)v/=ul;
        const float along=dot(fwd,up);
        for(int k=0;k<3;++k)fwd[k]-=up[k]*along;
        const float fl=std::sqrt(dot(fwd,fwd));if(!std::isfinite(fl)||fl<.0001f)return;
        for(float &v:fwd)v/=fl;
        const float left[2]={up[1]*fwd[2]-up[2]*fwd[1],up[2]*fwd[0]-up[0]*fwd[2]};
        const float c=std::cos(bodyYaw),s=std::sin(bodyYaw);
        const float f=c*face[0]-s*face[1],l=s*face[0]+c*face[1];
        float next[2];
        for(int k=0;k<2;++k){
            float delta=fwd[k]*f+left[k]*l-oldFace[k];
            if(hasNative)delta+=blend*(fwd[k]*native[0]+left[k]*native[1]-oldNative[k]);
            next[k]=eye[k]+delta;
            if(!std::isfinite(next[k]))return;
        }
        eye[0]=next[0];eye[1]=next[1];
    }
};
// Re-reading a pose starts from the same published eye. The correction is
// never integrated across callbacks or applied to the frozen stereo partner.
struct RootRelativeEye {
    const void *node=nullptr,*skeleton=nullptr;
    unsigned epoch=0;
    uint64_t generation=0;
    float offset[3]{};
    WalkingOffsets heading{};
    bool haveBlendFrame=false;
    unsigned blendFrame=0;
    float nativeBlend=1.f;
    void remember(const void *n,const void *rig,unsigned scene,const float root[3],const float eye[3],uint64_t rigGeneration=0){
        node=nullptr;haveBlendFrame=false;
        for(unsigned k=0;k<3;++k){
            offset[k]=eye[k]-root[k];if(!std::isfinite(offset[k]))return;
        }
        node=n;skeleton=rig;epoch=scene;generation=rigGeneration;
    }
    bool restore(const void *n,const void *rig,unsigned scene,const float root[3],float eye[3],uint64_t rigGeneration=0)const{
        if(!n||node!=n||skeleton!=rig||epoch!=scene||generation!=rigGeneration)return false;
        float next[3];
        for(unsigned k=0;k<3;++k){next[k]=root[k]+offset[k];if(!std::isfinite(next[k]))return false;}
        for(unsigned k=0;k<3;++k)eye[k]=next[k];
        return true;
    }
};
struct Reference {
    float behind = 0.f;
    bool valid = false;
    // Read from the validated bind pose, never from an idle/run/standoff pose.
    bool measure(const float head[3], const float left[3], const float right[3], float cm) {
        valid=false;
        if (!(cm>0.f)) return false;
        const float rear=head[0]-.5f*(left[0]+right[0]);
        const float width=std::hypot(left[0]-right[0],left[1]-right[1]);
        if (!std::isfinite(rear) || !std::isfinite(width) || rear < -5.f*cm || rear > 25.f*cm ||
            width < 10.f*cm || width > 65.f*cm) return false;
        behind=rear;valid=true;return true;
    }
};
inline bool target(const float head[3], const float shift[2], float cameraYaw,
                   float forward, float left, float lean,
                   const float rigidHead[2], bool rigid, float out[3]) {
    const float c=std::cos(cameraYaw), s=std::sin(cameraYaw);
    const float x=forward+(rigid ? rigidHead[0]*(lean-1.f) : 0.f);
    const float y=left+(rigid ? rigidHead[1]*(lean-1.f) : 0.f);
    out[0]=head[0]+shift[0]+c*x-s*y;
    out[1]=head[1]+shift[1]+s*x+c*y;
    out[2]=head[2];
    return std::isfinite(out[0]) && std::isfinite(out[1]);
}
// Only the common forward displacement is body travel. A bent torso,
// a trailing pelvis and ordinary gait must not pull the body back.
inline float forwardExcess(float shoulders,float hips,float unitsPerCm) {
    if(!(unitsPerCm>0.f)||!std::isfinite(shoulders)||!std::isfinite(hips))return 0.f;
    const float common=std::fmin(shoulders,hips);
    if(common>180.f*unitsPerCm)return 0.f; // a different location or a broken pose
    return std::fmax(0.f,common-6.f*unitsPerCm);
}
inline float limitForward(float *pose,int count,int sh0,int sh1,int h0,int h1,const float eye[2],float yaw,float unitsPerCm){
    if(!pose||!eye||sh0<0||sh1<0||h0<0||h1<0||sh0>=count||sh1>=count||h0>=count||h1>=count||
       !std::isfinite(yaw)||!std::isfinite(eye[0])||!std::isfinite(eye[1]))return 0.f;
    const float cx=std::cos(yaw),sy=std::sin(yaw);
    const auto forward=[&](int a,int b){
        const float *u=pose+a*16+12,*v=pose+b*16+12;
        return (.5f*(u[0]+v[0])-eye[0])*cx+(.5f*(u[1]+v[1])-eye[1])*sy;
    };
    const float extra=forwardExcess(forward(sh0,sh1),forward(h0,h1),unitsPerCm);
    if(extra>0)for(int j=0;j<count;++j){pose[16*j+12]-=extra*cx;pose[16*j+13]-=extra*sy;}
    return extra;
}
inline bool standoff(bool enabled, bool tracked, int mode) {
    return enabled && (tracked || mode==21);
}
// A walk into a stopped actor can keep translating the authored skeleton in model
// space. Keep an already accepted shoulder/hip pair registered across that motion.
struct WalkingRegistration {
    bool valid=false;
    uint64_t at=0;
    unsigned scene=0;
    int64_t recenter=0;
    float lastEye[2]{},lastShoulders[2]{},lastHips[2]{};

    bool observe(const float *pose,int count,int sh0,int sh1,int h0,int h1,const float eye[3],
                 float cm,uint64_t now,unsigned epoch,int64_t origin,float nodeYaw=0.f) {
        if(!pose || !eye || !(cm>0.f) || !std::isfinite(cm) ||
           sh0<0 || sh1<0 || h0<0 || h1<0 || sh0>=count || sh1>=count || h0>=count || h1>=count ||
           sh0==sh1 || h0==h1 || sh0==h0 || sh0==h1 || sh1==h0 || sh1==h1) {
            valid=false;return false;
        }
        const float *sl=pose+16*sh0+12,*sr=pose+16*sh1+12,*hl=pose+16*h0+12,*hr=pose+16*h1+12;
        if(!finitePosition(sl)||!finitePosition(sr)||!finitePosition(hl)||!finitePosition(hr)||
           !std::isfinite(eye[0])||!std::isfinite(eye[1])||!std::isfinite(nodeYaw)){valid=false;return false;}
        float shoulder[3],hip[3];
        for(int k=0;k<3;++k){shoulder[k]=.5f*(sl[k]+sr[k]);hip[k]=.5f*(hl[k]+hr[k]);}
        const float span=std::hypot(sl[0]-sr[0],sl[1]-sr[1],sl[2]-sr[2]);
        const float trunk=std::hypot(shoulder[0]-hip[0],shoulder[1]-hip[1],shoulder[2]-hip[2]);
        if(!(span>=10*cm && span<=65*cm && trunk>=20*cm && trunk<=85*cm)){valid=false;return false;}
        // Compare samples in the same horizontal axes. Turning the actor under
        // a stationary world eye otherwise looks like a tracking-origin jump.
        const float c=std::cos(nodeYaw),s=std::sin(nodeYaw);
        const auto orient=[&](float *p){const float x=p[0],y=p[1];p[0]=c*x-s*y;p[1]=s*x+c*y;};
        float worldEye[2]={eye[0],eye[1]};
        orient(worldEye);orient(shoulder);orient(hip);
        const float sx=shoulder[0]-lastShoulders[0],sy=shoulder[1]-lastShoulders[1];
        const float hx=hip[0]-lastHips[0],hy=hip[1]-lastHips[1];
        // Independent limits distinguish torso travel from a jump in the tracking
        // origin, one displaced joint chain, or an entirely different pose.
        const bool continuous=valid && epoch==scene && origin==recenter && now>=at && now-at<=150 &&
            std::hypot(worldEye[0]-lastEye[0],worldEye[1]-lastEye[1])<=span &&
            std::hypot(sx,sy)<=trunk+span && std::hypot(hx,hy)<=trunk+span &&
            std::hypot(sx-hx,sy-hy)<=.5f*span;
        for(int k=0;k<2;++k){lastEye[k]=worldEye[k];lastShoulders[k]=shoulder[k];lastHips[k]=hip[k];}
        valid=true;at=now;scene=epoch;recenter=origin;
        return continuous;
    }
};
// A fresh authored pose gets one horizontal translation. Filtering the delta,
// or reducing it at low speed, lets animation sway/idle capture move the torso
// out from under the eyes. Bone rotations, heights and lengths stay intact.
inline bool center(float *pose,int count,int left,int right,const float eye[3],
                   float cameraYaw,float rear,float maxDistance,float delta[2],bool continuous=false) {
    if (!pose || left<0 || right<0 || left>=count || right>=count || left==right ||
        !std::isfinite(rear) || !(maxDistance>0.f)) return false;
    const float x=eye[0]-std::cos(cameraYaw)*rear;
    const float y=eye[1]-std::sin(cameraYaw)*rear;
    const float dx=x-.5f*(pose[left*16+12]+pose[right*16+12]);
    const float dy=y-.5f*(pose[left*16+13]+pose[right*16+13]);
    const float distance=std::hypot(dx,dy);
    if (!std::isfinite(distance) || (distance>maxDistance && !continuous)) return false;
    for(int j=0;j<count;j++){pose[j*16+12]+=dx;pose[j*16+13]+=dy;}
    if(delta){delta[0]=dx;delta[1]=dy;}
    return true;
}
}
