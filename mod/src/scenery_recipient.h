#pragma once
#include <cstddef>
#include <cstdint>

namespace scenery_recipient {
constexpr uint64_t recordedDoorKey=0x618569291a1aULL;
constexpr uintptr_t doorTableRva=0x1275698;
// The retail melee receiver calls virtual +1d8; 58A1E0 forwards the exact
// collider row to 769390. The image contains three terminal callbacks for
// that shared receiver: ordinary scenery, the door, and class 34.
template<class Read> bool stockTable(Read read,uintptr_t vt,uintptr_t image,std::size_t bytes){
    if(!image || bytes<0x210 || vt<image || vt-image>bytes-0x210)return false;
    uintptr_t hit=0,stage=0;
    if(!read(vt+0x1d8,&hit,sizeof hit) || hit!=image+0x58a1e0 ||
       !read(vt+0x208,&stage,sizeof stage))return false;
    return stage==image+0x76cd40 || (vt==image+doorTableRva && stage==image+0xbb2d60) ||
           (vt==image+0x1149a88 && stage==image+0x76cbd0);
}
struct Target {uintptr_t actor=0,member=0,shape=0;int row=-1;};
// Some world query entries are registrations of the actor's native collider,
// rather than the member array address returned by the melee key lookup. Map
// a registration only when its definition, binding, world and local transforms
// all agree with one unique member of the identified actor.
template<class Read> bool member(Read read,uintptr_t collider,uintptr_t classTable,Target &out){
    if(!collider||!classTable)return false;
    uintptr_t fields[5]{},actor=0,vt=0,members=0;int count=0,selector=-1;
    if(!read(collider,fields,sizeof fields)||!fields[0]||!fields[2]||!fields[3]||
       !read(fields[2]+0x10,&actor,sizeof actor)||!actor||!read(actor,&vt,sizeof vt)||vt!=classTable||
       !read(actor+0x318,&members,sizeof members)||!members||!read(actor+0x320,&count,sizeof count)||
       count<=0||count>65536||!read(fields[0]+0x9c,&selector,sizeof selector))return false;
    uintptr_t member=0;
    if(collider>=members&&(collider-members)%0x28==0&&(collider-members)/0x28<unsigned(count))member=collider;
    else{
        if(count>256)return false;
        for(int i=0;i<count;++i){
            uintptr_t candidate[4]{};const auto p=members+uintptr_t(i)*0x28;
            if(!read(p,candidate,sizeof candidate))return false;
            if(candidate[0]!=fields[0]||candidate[1]!=fields[1]||candidate[2]!=fields[2]||candidate[3]!=fields[3])continue;
            if(member)return false;
            member=p;
        }
        if(!member)return false;
    }
    out={actor,member,fields[0],selector};return true;
}
template<class Read> bool find(Read read,uintptr_t collider,uintptr_t classTable,Target &out,bool recordedDoor=true){
    Target target;
    if(!member(read,collider,classTable,target))return false;
    uintptr_t definition=0,table=0,rows=0;int rowCount=0;
    if(!read(target.actor+0x28,&definition,sizeof definition)||!definition||
       !read(definition+0x2d8,&table,sizeof table)||!table||!read(table+8,&rowCount,sizeof rowCount)||
       rowCount<=0||rowCount>4096||!read(table,&rows,sizeof rows)||!rows)return false;
    if(target.row==-1){
        // The stock resolver at 9E26A0 returns the FIRST member whose authored
        // collider key (+70) matches. A query shell can share that key with the
        // proper melee member. Never pick an arbitrary stage on a compound prop.
        uintptr_t members=0;int count=0;uint64_t key=0;
        if(!read(target.shape+0x70,&key,sizeof key))return false;
        if(key && read(target.actor+0x318,&members,sizeof members) && members &&
           read(target.actor+0x320,&count,sizeof count) && count>0 && count<=256){
            for(int i=0;i<count;++i){
                const uintptr_t m=members+uintptr_t(i)*0x28;
                uintptr_t shape=0;uint64_t other=0;
                if(!read(m,&shape,sizeof shape) || !shape || !read(shape+0x70,&other,sizeof other))return false;
                if(other!=key)continue;
                if(shape!=target.shape){
                    Target canonical;
                    if(member(read,m,classTable,canonical) && canonical.actor==target.actor &&
                       canonical.row>=0 && canonical.row<rowCount){
                        target.row=canonical.row;out=target;return true;
                    }
                }
                break;
            }
        }
        // A door may supply an untagged physical shell in addition to its
        // damage collider. No ambiguity exists on the recorded single-row door.
        if(!recordedDoor)return false;
        uint64_t rowKey=0;
        if(rowCount!=1||!read(rows,&rowKey,sizeof rowKey)||rowKey!=recordedDoorKey)return false;
        target.row=0;
    }
    if(target.row<0||target.row>=rowCount)return false;
    out=target;return true;
}
}
