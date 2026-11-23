#pragma once
#include <cmath>

// Horizontal camera anchor in the pose's model frame. Body/hip squaring is a
// render-only rotation: it must not rotate the eye offset a second time.
namespace body_eye_anchor {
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
inline bool standoff(bool enabled, bool tracked, int mode) {
    return enabled && (tracked || mode==21);
}
// A fresh authored pose gets one horizontal translation. Filtering the delta,
// or reducing it at low speed, lets animation sway/idle capture move the torso
// out from under the eyes. Bone rotations, heights and lengths stay intact.
inline bool center(float *pose,int count,int left,int right,const float eye[3],
                   float cameraYaw,float rear,float maxDistance,float delta[2]) {
    if (!pose || left<0 || right<0 || left>=count || right>=count || left==right ||
        !std::isfinite(rear) || !(maxDistance>0.f)) return false;
    const float x=eye[0]-std::cos(cameraYaw)*rear;
    const float y=eye[1]-std::sin(cameraYaw)*rear;
    const float dx=x-.5f*(pose[left*16+12]+pose[right*16+12]);
    const float dy=y-.5f*(pose[left*16+13]+pose[right*16+13]);
    if (!std::isfinite(dx) || !std::isfinite(dy) || std::hypot(dx,dy)>maxDistance) return false;
    for(int j=0;j<count;j++){pose[j*16+12]+=dx;pose[j*16+13]+=dy;}
    if(delta){delta[0]=dx;delta[1]=dy;}
    return true;
}
}
