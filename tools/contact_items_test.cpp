#include <cassert>
#include <cstdio>
#include "../mod/src/contact_items.h"
int main(){
    using namespace contact_items;
    constexpr int count=18;
    int16_t parents[count]{-1,0,1,2,3,4,0,6,7,8,9,0,11,11,13,0,15,0};
    float pose[count*16]{};for(int j=0;j<count;++j)for(int k=0;k<4;++k)pose[j*16+k*5]=1;
    fbik::Arm arms[2]{};arms[0].sh=2;arms[0].hand=4;arms[1].sh=7;arms[1].hand=9;
    avatar_rig::Owner owner{0x100000,1,count};Publication p;
    contact_pose::Held held[2]{};uint64_t id[2]{};
    p.begin(false,{},0,nullptr,nullptr);assert(!p.subtree(1,Sword,11));
    p.begin(true,owner,10,pose,parents);
    const uint16_t sword[]{11,12,13,14},sheath[]{13,14};
    assert(p.record(1,Sword,sword,4,sheath,2));
    assert(p.held(owner,10,pose,arms,held,id)&&held[1].count==2&&id[1]&&id[0]==0);
    assert(held[1].joints[0]==11&&held[1].joints[1]==12);const auto first=id[1];
    assert(!p.held(owner,11,pose,arms,held,id));
    auto changed=owner;changed.epoch++;assert(!p.held(changed,10,pose,arms,held,id));
    float another[count*16]{};assert(!p.held(owner,10,another,arms,held,id));
    p.begin(true,owner,11,pose,parents);assert(!p.has(1,Sword)); // a failed placement cannot inherit yesterday's sword
    assert(p.record(1,Sword,sword,4,sheath,2));assert(p.held(owner,11,pose,arms,held,id)&&id[1]==first);
    p.begin(true,owner,12,pose,parents);
    assert(p.subtree(0,Bow,11)&&p.subtree(0,Bow,4)&&p.subtree(1,Arrow,15));
    assert(p.held(owner,12,pose,arms,held,id)&&held[0].count==4&&held[1].count==2);
    for(unsigned i=0;i<held[0].count;++i)assert(held[0].joints[i]>=11); // hand descendants are already carried by pose solver
    assert(!p.subtree(1,Arrow,13));assert(!p.held(owner,12,pose,arms,held,id)); // overlapping ownership rejects entire publication
    p.begin(true,owner,13,pose,parents);assert(p.subtree(0,Bow,7));
    assert(!p.held(owner,13,pose,arms,held,id)); // a mistaken item root may not claim another arm
    p.begin(true,owner,14,pose,parents);assert(!p.subtree(1,Sword,0));
    assert(!p.held(owner,14,pose,arms,held,id));
    p.begin(true,owner,15,pose,parents);const uint16_t nativeTrainingSocket=17;
    assert(p.record(1,TrainingSword,&nativeTrainingSocket,1));
    assert(p.held(owner,15,pose,arms,held,id)&&held[1].count==1&&held[1].joints[0]==17);
    float node[16]{};for(int k=0;k<4;++k)node[k*5]=1;
    SwordDimensions dims{0,72,25,1};contact_runtime::Frame f;f.hands=true;f.weapons=true;
    unsigned topology=0;float radii[64]{};
    for(int turn=0;turn<100;++turn){
        // The successful native placement can rotate/translate on every pose.
        // Numeric noise in uniform scale must not restart the sweep episode.
        const float a=turn*.01f,c=cosf(a)*(1+turn*.0000001f),s=sinf(a)*(1+turn*.0000001f);
        auto root=pose+17*16;root[0]=c;root[2]=-s;root[8]=s;root[10]=c;
        root[5]=1+turn*.0000001f;root[12]=100+turn*.1f;root[14]=80;
        p.begin(true,owner,100+turn,pose,parents);assert(p.record(1,TrainingSword,&nativeTrainingSocket,1));
        assert(p.sword(1,17,{root[12],0,80},{s,0,c},dims,node,100));
        f.hand[1].valid=true;f.hand[1].item=1;
        assert(p.geometry(pose,node,100,f)&&f.hand[1].weapons==2);
        const auto &blade=f.hand[1].weapon[0];
        assert(fabsf(blade.a.x-root[12]/100)<.00001f&&fabsf(blade.a.z-.8f)<.00001f);
        assert(fabsf(blade.b.x-(root[12]-s*72)/100)<.00001f&&fabsf(blade.b.z-(80-c*72)/100)<.00001f);
        contact_runtime::Group g;assert(g.append(f.hand[1],false,true));
        if(!turn){topology=g.count;for(unsigned k=0;k<g.count;++k)radii[k]=g.points[k].radius;}
        else {assert(g.count==topology);for(unsigned k=0;k<g.count;++k)assert(radii[k]==g.points[k].radius);}
    }
    p.begin(true,owner,201,pose,parents);assert(p.record(1,Sword,&nativeTrainingSocket,1));
    {auto root=pose+17*16;assert(p.sword(1,17,{root[12],root[13],root[14]},{0,0,1},dims,node,100));
     assert(p.geometry(pose,node,100,f)&&f.hand[1].weapons==3);
     assert(fabsf(f.hand[1].weapon[2].radius-.045f)<.00001f);}
    // Geometry comes from the FINAL anchor, including a later allowed rigid
    // pose adjustment, rather than the earlier controller or publication point.
    pose[17*16+12]+=10;assert(p.geometry(pose,node,100,f));
    assert(fabsf(f.hand[1].weapon[0].a.x-pose[17*16+12]/100)<.00001f);
    pose[17*16]=pose[17*16+5]=pose[17*16+10]=0;
    assert(!p.geometry(pose,node,100,f)); // a hidden/collapsed item is not a solid sword
    puts("held-item publication: exact moved/restored joints, paired ownership, native single socket, no stale pose/rig/frame, no body/sheath alias PASS");
}
