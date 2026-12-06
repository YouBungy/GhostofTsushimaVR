#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace actor_fixture {
struct Feature { float z, vx, vy; };
constexpr Feature feature[]={
    {1.955f,1.65f,-.72f}, {1.99f,-.78f,.31f}, {2.03f,.49f,.22f},
    {2.065f,-1.12f,.55f}, {2.085f,0,0}
};
struct Image {
    int w,h,frame; bool farWall;
    float span,offset,baseline;
    Image(int width,int height,int f,bool distantBackground):w(width),h(height),frame(f),farWall(distantBackground) {
        const float rad=3.14159265f/180.f;
        const float outer=std::tan(57.f*rad),inner=std::tan(43.f*rad);
        // Two small sensor regions cut from the reported 1416px raster. Their
        // integer origins differ so both cover the same 2m foreground subject.
        constexpr float renderWidth=1416.f;
        span=outer+inner;const float principal=(outer-inner)*renderWidth/span;
        baseline=.064f*renderWidth/span;
        offset=principal-std::floor(principal+baseline/2.f);
    }
    float z(int i)const{return i==4&&farWall?4.2f:feature[i].z;}
    float shift(int i)const{return offset+baseline/z(i);}
    bool covers(int i,float x,float y)const {
        x-=frame*feature[i].vx;y-=frame*feature[i].vy;
        if(i==4)return true;
        // Overlapping moving locks, cheek, side of the face, and a jacket collar.
        const float ex=(x-76)/20.f,ey=(y-30)/22.f;
        if(i==0){
            const float band=std::fmod(x+.31f*y+1.4f*std::sin(y*.16f)+160,5.3f);
            return ex*ex+ey*ey<.94f && (y<23 || x<68) && band<1.35f;
        }
        if(i==1)return ex*ex+ey*ey<.83f && x>65+.13f*(y-30);
        if(i==2)return ex*ex+ey*ey<1.04f;
        return y>37+.25f*(x-72) && y<58 && x>43 && x<102;
    }
    int which(float x,float y,bool right)const {
        for(int i=0;i<4;i++) if(covers(i,x+(right?shift(i):0.f),y))return i;
        return 4;
    }
    bool observable(int x,int y,int id)const{
        const float px=x+shift(id);
        const int xi=(int)std::floor(px);
        if(xi<0||xi+1>=w)return false;
        const float f=px-xi;
        float cover=0;
        if(which(xi+.5f,y+.5f,false)==id)cover+=1-f;
        if(which(xi+1.5f,y+.5f,false)==id)cover+=f;
        return cover>=.251f;
    }
};
struct Result {
    unsigned samples=0,edges=0,bad=0,insideBad=0,edgeBad=0,unobservable=0,hidden=0,hiddenBorrowed=0;
    double err=0,detail=0; float maxPx=0;
    void note(const Image &im,int x,int y,float dx,float dy) {
        const int id=im.which(x+.5f,y+.5f,true);
        if(!im.observable(x,y,id)){
            unobservable++;
            const int ix=(int)std::floor(x+im.shift(id));
            if(ix>=0&&ix+1<im.w){
                const int a=im.which(ix+.5f,y+.5f,false),b=im.which(ix+1.5f,y+.5f,false);
                // The entire donor interval sees a different single material.
                // Only stationary-camera motion (zero) is independently known.
                if(a==b && a!=id){hidden++;hiddenBorrowed+=std::hypot(dx,dy)>.01f;}
            }
            return;
        }
        const float sx=x+im.shift(id),frac=sx-std::floor(sx); const int ix=(int)std::floor(sx);
        const bool edge=frac>.00001f && im.which(ix+.5f,y+.5f,false)!=im.which(ix+1.5f,y+.5f,false);
        const auto &v=feature[id];const float ex=dx-v.vx,ey=dy-v.vy,e=std::hypot(ex,ey);
        samples++;edges+=edge;err+=e;maxPx=std::max(maxPx,e);
        // A textured previous surface transported by the analytic material transform.
        auto luma=[&](float xx,float yy){return .5f+.5f*std::cos(xx*1.77f+yy*.91f);};
        detail+=std::fabs(luma(x-dx,y-dy)-luma(x-v.vx,y-v.vy));
        if(e>.01f){bad++;if(edge)edgeBad++;else insideBad++;}
    }
    bool report(const char *name)const{
        std::printf("%s observed %u (depth edges %u), unobservable %u, errors >.01 render pixel %u (%u edges, %u inside), max %.4f px, mean %.5f px, detail mean %.6f\n",name,samples,edges,unobservable,bad,edgeBad,insideBad,maxPx,err/samples,detail/samples);
        std::printf("  Fully disoccluded near another surface %u, incorrectly borrowed %u\n",hidden,hiddenBorrowed);
        return samples>1000&&edges>100&&hidden>0&&bad==0&&hiddenBorrowed==0;
    }
};
// A tilted plane in physical camera coordinates. Intersect each eye ray with
// Z = 2 + slopeX * X + slopeY * Y to create its own reversed-Z image.
struct Plane {
    int width,height;float a,b,c,s,nearLeft=.1f,nearRight,tx=.064f;
    static constexpr float horizontal=2.2f,vertical=2.f,leftX=.55f,rightX=.45f,midY=.5f;
    Plane(int w,int h,int variant):width(w),height(h){
        const float yaw=variant>=4?(variant&1?.17f:-.17f):0.f;
        c=std::cos(yaw);s=std::sin(yaw);a=variant&2?.21f:-.20f;b=variant&1?-.17f:.19f;
        nearRight=variant>=6?.089f:.1f;
    }
    float depth(float u,float v,bool right)const{
        const float x=((right?u-rightX:u-leftX))*horizontal,y=(v-midY)*vertical;
        const float dx=right?c*x+s:x,dz=right?c-s*x:1.f;
        return (right?nearRight:nearLeft)*(dz-a*dx-b*y)/(2.f+(right?a*tx:0.f));
    }
    void donor(float u,float v,float &x,float &y)const{
        const float z=nearRight/depth(u,v,true),rx=(u-rightX)*horizontal;
        const float X=(c*rx+s)*z+tx,Y=(v-midY)*vertical*z,Z=(c-s*rx)*z;
        x=X/Z/horizontal+leftX;y=Y/Z/vertical+midY;
    }
    void parameters(float *k)const{
        const float wx=-s*horizontal,w1=c+s*horizontal*rightX;
        k[36]=c+leftX*wx;k[37]=0;k[38]=tx/(horizontal*nearRight);
        k[39]=-c*rightX+s/horizontal+leftX*w1;
        k[40]=midY*wx;k[41]=1;k[42]=0;k[43]=-midY+midY*w1;
        k[44]=wx;k[45]=k[46]=0;k[47]=w1;k[18]=nearLeft/nearRight;
    }
    static float vectorX(float x,float y){return .9f+.45f*x+.14f*y;}
    static float vectorY(float x,float y){return -.3f-.22f*x+.24f*y;}
};
// A translating sphere projects a smooth convex cheek independently in each eye.
// Cast rays in the original 1416px sensor and compare the displayed vector of
// each binocular foreground point with its known lateral world displacement.
struct CurvedSubject {
    int width,height,layout;bool stationary;
    double spanX,spanY,leftCenter,rightCenter,verticalCenter,baseline;
    double cx,cy,cz,radius=.139,originL,originR,originY;
    static constexpr double pixels=1416.0;
    CurvedSubject(int w,int h,int frame):width(w),height(h),layout((frame/8)%4),stationary(frame>=32){
        const int sample=frame%8;const double rad=3.141592653589793/180;
        const double outer=std::tan((layout==1?54:layout==2?50:57)*rad);
        const double inner=std::tan((layout==1?40:layout==2?50:43)*rad);
        spanX=outer+inner;spanY=std::tan(47*rad)+std::tan(58*rad);
        verticalCenter=std::tan(47*rad)/spanY;leftCenter=outer/spanX;rightCenter=1-leftCenter;
        baseline=.064;
        if(layout==3){std::swap(leftCenter,rightCenter);baseline=-baseline;}
        cx=.0114*(sample-3);cy=.0257+sample*.000272;cz=1.5+sample*.006;
        originL=std::floor((leftCenter+(cx+baseline*.5)/(cz*spanX))*pixels-w*.5);
        originR=std::floor((rightCenter+(cx-baseline*.5)/(cz*spanX))*pixels-w*.5);
        originY=std::floor((verticalCenter+cy/(cz*spanY))*pixels-h*.5);
    }
    double distance(int x,int y,bool right)const{
        const double origin=right?originR:originL,principal=right?rightCenter:leftCenter;
        const double eye=right?baseline*.5:-baseline*.5;
        const double rx=((x+.5+origin)/pixels-principal)*spanX,ry=((y+.5+originY)/pixels-verticalCenter)*spanY;
        const double aa=rx*rx+ry*ry+1,bb=(eye-cx)*rx-cy*ry-cz;
        const double cc=(eye-cx)*(eye-cx)+cy*cy+cz*cz-radius*radius;
        const double disc=bb*bb-aa*cc;return disc<=0?0:(-bb-std::sqrt(disc))/aa;
    }
    double donorPixel(int x,double z)const{
        return x+originR-originL+(leftCenter-rightCenter)*pixels+baseline*pixels/(z*spanX);
    }
    float vx(double z)const{return z>0&&!stationary?float(.006*pixels/(spanX*z)):0.f;}
    float vy(double z)const{return z>0&&!stationary?float(-.0042*pixels/(spanY*z)):0.f;}
    float depth(double z)const{return z>0?float(.1/z):.018f;}
    void parameters(float *k)const{
        k[38]=float(baseline*pixels/(spanX*.1*width));
        k[39]=float((originR-originL+(leftCenter-rightCenter)*pixels)/width);k[43]=0;
    }
    bool binocular(int x,int y,double zr)const{
        if(zr<=0)return false;
        const int xi=int(std::floor(donorPixel(x,zr)));
        return xi>=0&&xi+1<width&&distance(xi,y,false)>0&&distance(xi+1,y,false)>0;
    }
};

}
