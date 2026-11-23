#include "../mod/src/contact_geometry.h"
#include <cstdio>
#include <cstdlib>
using namespace contact_geometry;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static bool near(float a,float b){return std::fabs(a-b)<.0001f;}
int main(){
    Touch t;
    check(sphere({-2,0,0},{2,0,0},.1f,{},.4f,t)==Status::Hit&&near(t.fraction,.375f)&&near(t.point.x,-.4f),"swept sphere analytic hit");
    check(capsule({-2,0,0},{2,0,0},.1f,{0,-1,0},{0,1,0},.4f,t)==Status::Hit&&near(t.fraction,.375f),"capsule barrel");
    check(capsule({0,3,0},{0,0,0},.1f,{0,-1,0},{0,1,0},.4f,t)==Status::Hit&&near(t.fraction,.5f)&&near(t.normal.y,1),"capsule end cap axial sweep");
    check(capsule({-2,2,0},{2,2,0},.1f,{0,-1,0},{0,1,0},.4f,t)==Status::Miss,"capsule miss");
    check(capsule({.45f,0,0},{.6f,0,0},.1f,{0,-1,0},{0,1,0},.4f,t)==Status::Hit&&near(t.fraction,0)&&near(t.normal.x,1),"initial overlap");
    check(capsule({0,0,0},{0,0,0},.1f,{0,-1,0},{0,1,0},.4f,t)==Status::Invalid,"ambiguous embedded centre refused");
    const V a{0,-1,-1},b{0,1,-1},c{0,0,1};
    check(triangle({-2,0,0},{2,0,0},.1f,a,b,c,t)==Status::Hit&&near(t.fraction,.475f)&&near(t.normal.x,-1),"triangle face continuous hit");
    check(triangle({2,0,0},{-2,0,0},.1f,a,b,c,t)==Status::Hit&&near(t.fraction,.475f)&&near(t.normal.x,1),"triangle two-sided hit");
    // The centre ray misses this edge completely; a finite hand still hits it.
    check(triangle({-1,0,-1.05f},{1,0,-1.05f},.1f,a,b,c,t)==Status::Hit&&t.fraction<.5f,"volume catches grazing edge missed by centre ray");
    check(triangle({-1,1.05f,-1.05f},{1,1.05f,-1.05f},.1f,a,b,c,t)==Status::Hit,"volume catches vertex");
    check(triangle({-1,0,-1.2f},{1,0,-1.2f},.1f,a,b,c,t)==Status::Miss,"clear edge miss");
    check(triangle({-1,0,0},{1,0,0},.1f,{0,-1,0},{0,1,0},{0,1,0},t)==Status::Hit,"degenerate triangle retains edge");
    check(triangle({-100,0,0},{100,0,0},.01f,a,b,c,t)==Status::Hit&&t.fraction<.5f,"fast tip does not tunnel through thin face");
    const V origin{5000,4000,3000};
    check(triangle(add(origin,{-2,.1234f,.2345f}),add(origin,{2,.1234f,.2345f}),.1f,add(origin,a),add(origin,b),add(origin,c),t)==Status::Hit&&near(t.fraction,.475f),"distant world origin does not lose face contact");
    // Analytic rectangle assembled from long thin rotated triangles. Such native
    // wall faces exposed float-only barycentric cancellation in the live capture.
    const V side{.6f,-.8f,0},normalToWall{.8f,.6f,0};
    const V corners[]={{0,0,0},mul(side,.06f),add(mul(side,.06f),{0,0,6}),{0,0,6}};
    for(unsigned i=0;i<2000;++i){
        const float y=.001f+.058f*float(i%97)/96,z=.001f+5.998f*float(i)/1999;
        const V middle=add(mul(side,y),{0,0,z});
        Touch first,second;const V from=sub(middle,normalToWall),to=add(middle,normalToWall);
        const auto sa=triangle(from,to,.0001f,corners[0],corners[1],corners[2],first);
        const auto sb=triangle(from,to,.0001f,corners[0],corners[2],corners[3],second);
        const bool correct=(sa==Status::Hit&&std::fabs(first.fraction-.49995f)<1e-5f)||(sb==Status::Hit&&std::fabs(second.fraction-.49995f)<1e-5f);
        if(!correct)std::fprintf(stderr,"thin case %u y %.8f z %.8f status %d/%d t %.8f/%.8f\n",i,y,z,int(sa),int(sb),first.fraction,second.fraction);
        check(correct,"thin rotated wall has no cracks in face contacts");
    }
    // Independent geometric invariants on a deterministic spread of paths.
    // Every reported non-overlap entry must lie one radius from the triangle;
    // a larger sphere must not arrive later. No random test flakiness.
    uint32_t seed=7;auto random=[&](){seed=seed*1664525u+1013904223u;return float(seed>>8)*(1.f/16777216.f);};
    for(unsigned i=0;i<12000;++i){
        V from{-1.f-random(),random()*4-2,random()*4-2};
        V to{1.f+random(),random()*4-2,random()*4-2};const float radius=.02f+random()*.18f;
        const auto status=triangle(from,to,radius,a,b,c,t);
        check(status!=Status::Invalid,"ordinary finite sweep valid");
        if(status!=Status::Hit)continue;
        const V at=add(from,mul(sub(to,from),t.fraction));
        const float distance=length(sub(at,closestTriangle(at,a,b,c)));
        check(std::fabs(distance-radius)<.0005f&&unit(t.normal),"contact lies on expanded triangle boundary");
        Touch larger;check(triangle(from,to,radius+.01f,a,b,c,larger)==Status::Hit&&larger.fraction<=t.fraction+.0001f,"larger volume hits no later");
    }
    std::puts("contact geometry: continuous spheres/capsules/triangles, caps, edges, vertices, overlaps PASS");
}
