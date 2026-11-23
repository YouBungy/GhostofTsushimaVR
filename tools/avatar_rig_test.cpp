#include "../mod/src/avatar_rig.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <map>
#include <cstring>
int main() {
    using namespace avatar_rig;
    const Owner adult{0x10000,1,655},child{0x20000,2,634};
    assert(adult.matches(adult) && child.matches(child));
    assert(!adult.matches(child) && !child.matches(adult));
    assert(!adult.matches(Owner{adult.model,3,655})); // reused address
    assert(!adult.matches(Owner{adult.model,adult.epoch,634}));
    assert(!Owner{}.matches(Owner{}));
    assert(swordAttachment(634,7,616)); // captured held training sword
    assert(swordAttachment(634,41,583)); // captured hip training sword
    assert(swordAttachment(634,7,583)); // native sheathed slot
    assert(!swordAttachment(634,7,591) && !swordAttachment(634,41,592)); // child leg helpers
    assert(!swordAttachment(634,3,616) && !swordAttachment(634,10,583));
    assert(!swordAttachment(655,7,616) && !swordAttachment(0,7,616));
    assert(swordAttachment(655,7,592) && swordAttachment(655,41,591) && swordAttachment(655,7,637));
    struct Calibration { int home=0,timer=0; };
    CalibrationBank<Calibration> bank;
    Calibration value{17,18000};
    assert(bank.enter(child,634,value) && value.home==0 && value.timer==0);
    value={29,9000};
    assert(!bank.enter(child,634,value) && value.home==29);
    assert(bank.enter(adult,655,value) && value.home==17 && value.timer==18000);
    value.home=18;
    assert(bank.enter(Owner{adult.model,4,655},655,value) && value.home==18);
    assert(bank.enter(Owner{adult.model,5,700},0,value) && value.home==0);
    value={999,999};
    assert(bank.enter(Owner{child.model,6,634},634,value) && value.home==29 && value.timer==9000);
    assert(bank.enter(Owner{adult.model,7,655},655,value) && value.home==18);
    assert(bank.enter(Owner{child.model,8,634},0,value) && value.home==0);
    assert(bank.enter(Owner{child.model,8,634},634,value) && value.home==29);
    int16_t parents[634]{};parents[0]=-1;parents[9]=8;parents[15]=14;
    parents[78]=15;parents[582]=4;parents[583]=582;parents[616]=0;parents[633]=632;
    assert(youngJin(parents,634));assert(!youngJin(parents,633));
    assert(!youngJin(nullptr,634));parents[583]=0;assert(!youngJin(parents,634));parents[583]=582;
    int reads=0;bool missing=false;
    auto read=[&](uintptr_t address,void *out,size_t bytes){
        ++reads;if(missing)return false;
        uintptr_t value=address==0x102f8?0x20000:address==0x20660?0x30000:address==0x30048?0x40000:0;
        if(value && bytes==sizeof value){std::memcpy(out,&value,bytes);return true;}
        if(address==0x40000 && bytes==sizeof parents){std::memcpy(out,parents,bytes);return true;}
        return false;
    };
    assert(knownHead(0x10000,634,read)==78 && reads==4);
    reads=0;assert(knownHead(0x10000,655,read)==123 && reads==0);
    missing=true;assert(knownHead(0x10000,634,read)==-1);missing=false;
    parents[616]=4;assert(knownHead(0x10000,634,read)==-1);parents[616]=0;
    assert(knownHead(0x10000,633,read)==-1 && knownHead(0,655,read)==-1);
    std::map<std::wstring,int> ini{{L"fp_head_joint",123},{L"fp_head_joints",655},{L"fp_neck_joint",552}};
    wchar_t key[64];
    headCacheKey(key,64,L"fp_neck_joint",634);ini[key]=9;
    headCacheKey(key,64,L"fp_head_joint",634);ini[key]=78;
    headCacheKey(key,64,L"fp_head_joints",634);ini[key]=634;
    // Real adult -> young -> adult transition. The old global neck write
    // corrupted 552 to 9 even when the global head/count remained 123/655.
    headCacheKey(key,64,L"fp_neck_joint",655);assert(ini[key]==552);
    headCacheKey(key,64,L"fp_head_joint",655);assert(ini[key]==123);
    headCacheKey(key,64,L"fp_neck_joint",634);assert(ini[key]==9);
    headCacheKey(key,64,L"fp_head_joint",634);assert(ini[key]==78);
    assert(!legacyHeadMatches(634,655,123));
    assert(legacyHeadMatches(634,634,78));
    assert(!legacyHeadMatches(634,634,637));
    assert(!legacyHeadMatches(634,634,-1));
    puts("PASS: child head cache preserves adult calibration, legacy reads require matching rig");
}
