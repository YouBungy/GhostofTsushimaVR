#pragma once
#include "afwmotion.h"

namespace world_ui_frame {
// A UI image and the completed scene image need not have the same game frame.
// Re-express world-attached points through both anchors, then through the exact
// raw-to-published transform used by the scene. Never use latest headset yaw
// as a substitute for the game's walking/turning anchor.
inline bool point(const float input[3], const afwm::Anc &ui,
                  const afwm::Anc &scene, const afwm::Pose &raw,
                  const afwm::Pose &published, float output[3]) {
    afwm::Pose p{},mapped{}; p.q[3]=1;
    for(int i=0;i<3;i++) { if(!std::isfinite(input[i]))return false; p.p[i]=input[i]; }
    float unused[3][3]; if(!afwm::rebase(p,ui,scene,mapped,unused))return false;
    float a[3][3],b[3][3]; afwm::qmat(raw.q,a);afwm::qmat(published.q,b);
    float local[3]={},result[3]={};
    for(int i=0;i<3;i++)for(int j=0;j<3;j++)local[i]+=a[j][i]*(mapped.p[j]-raw.p[j]);
    for(int i=0;i<3;i++) {
        result[i]=published.p[i];
        for(int j=0;j<3;j++)result[i]+=b[i][j]*local[j];
        if(!std::isfinite(result[i]))return false;
    }
    for(int i=0;i<3;i++)output[i]=result[i];
    return true;
}
// Freeze a world icon's crop-center offset with the image's head pose.
// Re-billboarding its CENTER with the latest headset pose makes an old image
// orbit its anchor between UI updates. Its orientation can still face the eye.
inline bool center(const float anchor[3],const float eye[3],const float offset[2],float out[3]) {
    float z[3],x[3];float n=0;
    for(int i=0;i<3;i++){z[i]=eye[i]-anchor[i];n+=z[i]*z[i];}
    if(!std::isfinite(n)||n<1e-6f)return false;
    n=std::sqrt(n);for(float &v:z)v/=n;
    x[0]=z[2];x[1]=0;x[2]=-z[0];n=std::sqrt(x[0]*x[0]+x[2]*x[2]);
    if(n<1e-4f){x[0]=1;x[2]=0;}else{x[0]/=n;x[2]/=n;}
    const float y[3]={z[1]*x[2],z[2]*x[0]-z[0]*x[2],-z[1]*x[0]};
    for(int i=0;i<3;i++){out[i]=anchor[i]+x[i]*offset[0]+y[i]*offset[1];if(!std::isfinite(out[i]))return false;}
    return true;
}
// A point attached to the player's tracked hand (bow ammo, bow type, the reticle and
// throw arc that start at the hand). It is a ROOM point: the hand does not move in the
// room when the game character walks. Sending it through the two world anchors moves it
// by the character's travel between the UI frame and the shown scene (5 cm per tick at a
// strafe) - the icon shaking beside a steady bow. Keep its room coordinates and apply
// only the shown scene's raw-to-published transform, exactly as the scene's own hands get.
inline bool handPoint(const float input[3], const afwm::Pose &raw,
                      const afwm::Pose &published, float output[3]) {
    afwm::Anc same{}; same.ok=true; same.L[0]=same.L[4]=same.L[8]=1;
    return point(input,same,same,raw,published,output);
}
}
