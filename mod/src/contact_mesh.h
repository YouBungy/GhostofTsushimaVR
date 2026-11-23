#pragma once
#include "contact_solid_mesh.h"
#include <vector>
#include <numeric>

// Immutable per-scene collision acceleration. Build when verified geometry is
// acquired/changes; queries allocate nothing and test only nearby leaf triangles.
namespace contact_mesh {
using namespace contact_geometry;
using Triangle=contact_solid_mesh::Triangle;
struct Bounds {V minimum{},maximum{};};
inline V min(V a,V b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
inline V max(V a,V b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
inline Bounds merge(Bounds a,Bounds b){return {min(a.minimum,b.minimum),max(a.maximum,b.maximum)};}
inline Bounds bounds(const Triangle &t){return {min(min(t.a,t.b),t.c),max(max(t.a,t.b),t.c)};}
inline float axis(V v,unsigned i){return i==0?v.x:i==1?v.y:v.z;}
inline bool intersects(Bounds b,V from,V to,float radius,float last,float &first){
    double enter=0,leave=last;
    for(unsigned i=0;i<3;++i){
        const double x=axis(from,i),d=double(axis(to,i))-x;
        const double low=double(axis(b.minimum,i))-radius,high=double(axis(b.maximum,i))+radius;
        if(std::fabs(d)<1e-15){if(x<low||x>high)return false;continue;}
        double a=(low-x)/d,z=(high-x)/d;if(a>z)std::swap(a,z);
        enter=std::max(enter,a);leave=std::min(leave,z);if(enter>leave)return false;
    }
    first=float(enter);return true;
}
struct Stats {unsigned nodes=0,triangles=0;};
class Mesh {
    struct Node {Bounds box;unsigned first=0,count=0,left=0,right=0;};
    std::vector<Triangle> triangles;
    std::vector<unsigned> order;
    std::vector<Node> tree;
    unsigned branch(unsigned first,unsigned count){
        const unsigned at=unsigned(tree.size());tree.push_back({});Bounds b=bounds(triangles[order[first]]);
        Bounds centers{mul(add(b.minimum,b.maximum),.5f),mul(add(b.minimum,b.maximum),.5f)};
        for(unsigned i=1;i<count;++i){const auto tb=bounds(triangles[order[first+i]]);b=merge(b,tb);
            const V c=mul(add(tb.minimum,tb.maximum),.5f);centers=merge(centers,{c,c});}
        tree[at].box=b;tree[at].first=first;tree[at].count=count;
        if(count<=8)return at;
        const V extent=sub(centers.maximum,centers.minimum);unsigned split=extent.y>extent.x?1:0;if(extent.z>axis(extent,split))split=2;
        const unsigned half=count/2;
        std::nth_element(order.begin()+first,order.begin()+first+half,order.begin()+first+count,[&](unsigned a,unsigned z){
            const auto ab=bounds(triangles[a]),zb=bounds(triangles[z]);
            const float ac=axis(ab.minimum,split)+axis(ab.maximum,split),zc=axis(zb.minimum,split)+axis(zb.maximum,split);
            return ac==zc?a<z:ac<zc;
        });
        const auto left=branch(first,half),right=branch(first+half,count-half);
        tree[at].left=left;tree[at].right=right;tree[at].count=0;return at;
    }
public:
    size_t ownedBytes()const{
        return triangles.capacity()*sizeof(Triangle)+order.capacity()*sizeof(unsigned)+tree.capacity()*sizeof(Node);
    }
    void clear(){triangles.clear();order.clear();tree.clear();}
    bool build(const Triangle *input,unsigned count){
        clear();if(!input||!count||count>65536)return false;
        for(unsigned i=0;i<count;++i)if(!finite(input[i].a)||!finite(input[i].b)||!finite(input[i].c))return false;
        triangles.assign(input,input+count);order.resize(count);std::iota(order.begin(),order.end(),0u);
        tree.reserve(count*2);branch(0,count);return true;
    }
    Status sweep(V from,V to,float radius,Touch &out,Stats *stats=nullptr)const{
        out={};if(stats)*stats={};
        if(tree.empty()||!finite(from)||!finite(to)||!std::isfinite(radius)||radius<=0)return Status::Invalid;
        struct Work {unsigned index;float first;};Work stack[64];unsigned n=0;float start;
        if(!intersects(tree[0].box,from,to,radius,1,start))return Status::Miss;
        stack[n++]={0,start};bool found=false;Touch best{};
        while(n){
            const auto w=stack[--n];if(w.first>best.fraction)continue;const auto &node=tree[w.index];if(stats)++stats->nodes;
            if(node.count){for(unsigned i=0;i<node.count;++i){const auto &t=triangles[order[node.first+i]];float early;
                if(!intersects(bounds(t),from,to,radius,best.fraction,early))continue;
                if(stats)++stats->triangles;Touch hit;const auto status=triangle(from,to,radius,t.a,t.b,t.c,hit);
                if(status==Status::Invalid)return status;
                if(status==Status::Hit&&(!found||hit.fraction<best.fraction)){best=hit;found=true;}
            }}else{
                float a,b;const bool left=intersects(tree[node.left].box,from,to,radius,best.fraction,a);
                const bool right=intersects(tree[node.right].box,from,to,radius,best.fraction,b);
                if(n+unsigned(left)+unsigned(right)>64)return Status::Invalid;
                if(left&&right){if(a<=b){stack[n++]={node.right,b};stack[n++]={node.left,a};}
                    else {stack[n++]={node.left,a};stack[n++]={node.right,b};}}
                else if(left)stack[n++]={node.left,a};else if(right)stack[n++]={node.right,b};
            }
        }
        if(found){out=best;return Status::Hit;}return Status::Miss;
    }
};
}
