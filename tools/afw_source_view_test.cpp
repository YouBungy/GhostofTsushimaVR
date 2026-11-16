#include <cmath>
#include <cstdio>
#include "../mod/src/afw_source_view.h"
struct Pose { float q[4]{0,0,0,1}; float p[3]{}; };
struct Record {unsigned frame=0,imgFrame=10,flags=0,imgFlags=8; Pose pose{}, imgPose{}; float fov[4]{}, imgFov[4]{}; };
struct Camera { Pose pose{}; float fov[4]{}; };
static float rayX(float u, const float *f) { return (1-u)*std::tan(f[0])+u*std::tan(f[1]); }
int main() {
    Record r; const float native[4]={-1.0f,1.1f,1.0f,-1.05f};
    const float displayed[4]={-0.7f,0.8f,0.7f,-0.75f};
    for(int i=0;i<4;i++) r.imgFov[i]=r.fov[i]=native[i];
    r.imgPose.p[0]=-0.032f; r.pose=r.imgPose;
    Camera before; afw_source_view::set(before,r,true);
    // The host displays a reconstruction, then uses the same native texture
    // again before that eye receives a newer completed render.
    r.pose.p[0]=0.15f; for(int i=0;i<4;i++) r.fov[i]=displayed[i];
    Camera after; afw_source_view::set(after,r,true);
    double worst=0; for(int i=0;i<=100;i++) {
        float u=i/100.0f; worst=std::fmax(worst,std::fabs(rayX(u,before.fov)-rayX(u,after.fov)));
    }
    const bool stable=worst==0 && after.pose.p[0]==before.pose.p[0];
    // Negative control: the old mixed pose/FOV reads must visibly disagree.
    const double oldError=std::fabs(rayX(0.9f,native)-rayX(0.9f,displayed));
    Camera legacy; afw_source_view::set(legacy,r,false);
    const bool legacyOK=legacy.pose.p[0]==r.pose.p[0] && legacy.fov[0]==r.fov[0];
    printf("Native texture reuse: %s, ray error %.9f; old-path negative control %.6f; legacy opt-out %s\n",stable?"PASS":"FAIL",worst,oldError,legacyOK?"PASS":"FAIL");
    afw_source_view::restoreNative(r);
    const bool transition=r.frame==10 && r.flags==8 && r.pose.p[0]==before.pose.p[0] && r.fov[0]==native[0];
    printf("AFW exit restores native image identity: %s\n",transition?"PASS":"FAIL");
    return !(stable && oldError>0.1 && legacyOK && transition);
}
