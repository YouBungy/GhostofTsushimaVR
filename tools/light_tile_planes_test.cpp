#include "../mod/src/light_tile_planes.h"
#include "../mod/src/environment_region.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <algorithm>
int main() {
    // Interior and exterior probe projection stays separate; only one native
    // environment region observer is shared between the two eye updates.
    const float left[4]={-22899,-393046,6470,42},right[4]={-22893,-393046,6470,42};
    const float head[4]={-22896,-393046,6470,1};
    for (const float* eye : {left,right}) {
        const auto observer=environment_region::Observer::capture(15,321,4,eye,head,100);
        float result[4]{};
        assert(observer.select(15,321,4,eye,result));
        assert(result[0]==head[0] && result[1]==head[1] && result[2]==head[2] && result[3]==eye[3]);
        assert(!observer.select(16,321,4,eye,result));
        assert(!observer.select(15,322,4,eye,result));
        assert(!observer.select(15,321,5,eye,result));
        assert(!observer.select(15,321,4,head,result));
        assert(!environment_region::Observer::capture(15,321,4,eye,head,1).select(15,321,4,eye,result));
    }
    for (int eye : {0,1}) {
        assert(light_tile_planes::sourceView(4,false,true,eye,-1));
        assert(light_tile_planes::sourceView(4,false,true,-1,eye));
        assert(!light_tile_planes::sourceView(4,true,true,-1,eye));
        assert(!light_tile_planes::sourceView(4,false,false,eye,eye));
        assert(!light_tile_planes::sourceView(0,false,true,-1,eye));
    }
    assert(!light_tile_planes::sourceView(4,false,true,-1,-1));
    float vp[16]={1,0,0,0, 0,1,0,0, .2f,-.1f,-1e-6f,1, -6.4f,0,10,0};
    const int viewport[4]={13,7,77,71},rect[4]={13,7,73,55};
    float x[24],y[24],beforeX[24],beforeY[24];
    std::fill_n(x,24,1234.f);std::fill_n(y,24,5678.f);
    assert(light_tile_planes::grid(vp,viewport,rect,4,3,6,x,6,y));
    for(int i=20;i<24;++i)assert(x[i]==1234.f);
    for(int i=16;i<24;++i)assert(y[i]==5678.f);
    for(int i=0;i<=4;++i)assert(std::fabs(x[i*4]*6.4f-x[i*4+3])<1e-6);
    for(int i=0;i<=3;++i)assert(std::fabs(y[i*4]*6.4f-y[i*4+3])<1e-6);
    std::memcpy(beforeX,x,sizeof x);std::memcpy(beforeY,y,sizeof y);
    auto unchanged=[&]{assert(!std::memcmp(x,beforeX,sizeof x)&&!std::memcmp(y,beforeY,sizeof y));};
    assert(!light_tile_planes::grid(vp,viewport,rect,4,3,4,x,6,y));unchanged();
    assert(!light_tile_planes::grid(vp,viewport,rect,0,3,6,x,6,y));unchanged();
    assert(!light_tile_planes::grid(vp,viewport,rect,513,3,514,x,6,y));unchanged();
    assert(!light_tile_planes::grid(vp,viewport,rect,4,3,6,x,6,x));unchanged();
    float bad[16];std::memcpy(bad,vp,sizeof bad);bad[5]=std::numeric_limits<float>::quiet_NaN();
    assert(!light_tile_planes::grid(bad,viewport,rect,4,3,6,x,6,y));unchanged();
    // X completes but Y degenerates at its first boundary: neither commits.
    std::memcpy(bad,vp,sizeof bad);bad[5]=0;bad[9]=1;
    assert(!light_tile_planes::grid(bad,viewport,rect,4,3,6,x,6,y));unchanged();
    const int inverted[4]={73,7,13,55},outside[4]={11,7,73,55};
    assert(!light_tile_planes::grid(vp,viewport,inverted,4,3,6,x,6,y));unchanged();
    assert(!light_tile_planes::grid(vp,viewport,outside,4,3,6,x,6,y));unchanged();
    assert(!light_tile_planes::grid(vp,viewport,rect,3,3,6,x,6,y));unchanged();
    // Unproject the centre of every pixel and check membership in the GPU's
    // actual workgroup. Cover aligned, cropped, offset and partial viewports.
    const int sizes[][4]={{1288,1288,0,0},{1280,1296,0,0},{1288,1311,3,7},{19,37,3,4}};
    for(const auto& size:sizes) {
        const int v[4]={13,7,13+size[0],7+size[1]};
        const int p[4]={v[0]+size[2],v[1]+size[3],v[2]-size[2],v[3]-size[3]};
        const int cols=(p[2]-p[0]+15)/16,rows=(p[3]-p[1]+15)/16;
        float px[100][4],py[100][4];
        assert(light_tile_planes::grid(vp,v,p,cols,rows,100,*px,100,*py));
        for(int axis=0;axis<2;++axis) for(int pixel=p[axis];pixel<p[axis+2];++pixel) {
            const int group=(pixel-p[axis])/16;
            const double ndc=(axis?-1:1)*(2.0*(pixel+.5-v[axis])/size[axis]-1);
            double point[3]={6.4,0,200};
            point[axis]+=point[2]*(ndc-vp[8+axis]);
            auto distance=[&](const float *plane) {
                return point[0]*plane[0]+point[1]*plane[1]+point[2]*plane[2]-plane[3];
            };
            const auto planes=axis?py:px;
            assert(distance(planes[group])>0 && distance(planes[group+1])<0);
        }
    }
    puts("light tile planes: translated apex, padding, capacity, alias and transactional guards PASS");
}
