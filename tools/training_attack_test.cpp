#include "../mod/src/training_attack.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
int main(int argc,char **argv){
    std::array<uint8_t,0x120> source{};
    for(unsigned i=0;i<source.size();i++)source[i]=uint8_t(i*17+3);
    for(int path=0;path<6;path++){
        auto copy=source;uint64_t tags[32];for(auto &tag:tags)tag=123;
        int count=3;
        const bool changed=training_attack::ordinaryHeavy(path==0?655:634,path!=1,path!=2,path==3,path==4,copy.data(),tags,count);
        if(path<5){assert(!changed && copy==source && count==3);for(auto tag:tags)assert(tag==123);}
        else {
            assert(changed && training_attack::get<uint64_t>(copy.data(),0x80)==training_attack::heavyId);
            assert(training_attack::get<uint64_t>(copy.data(),0x70)==training_attack::heavyId);
            assert(training_attack::get<int32_t>(copy.data(),0x34)==-1);
            assert(training_attack::get<float>(copy.data(),0xe0)==25 && training_attack::get<float>(copy.data(),0xe8)==50);
            assert(count==6 && tags[1]==0xf2874a9522ull && tags[2]==0x10b270f67787a36bull);
            // Runtime owners and contact geometry must still come from the
            // caller/resolver, never from the offline sample.
            for(unsigned off:{0u,0x48u,0x50u,0x58u,0x60u,0x68u,0x78u,0x90u,0xa0u,0xb0u})
                assert(!std::memcmp(copy.data()+off,source.data()+off,8));
        }
    }
    // Optional native fixture: record plus tags from an actual unguarded child
    // heavy. Compare all profile-owned fields; pointers/positions stay private.
    if(argc>=2){
        std::ifstream f(argv[1],std::ios::binary);std::array<uint8_t,0x120> native{},copy{};uint64_t expected[6]{},tags[32]{};
        f.read(reinterpret_cast<char*>(native.data()),native.size());f.read(reinterpret_cast<char*>(expected),sizeof expected);
        assert(f && f.peek()==std::char_traits<char>::eof());int count=0;
        assert(training_attack::ordinaryHeavy(634,true,true,false,false,copy.data(),tags,count));
        for(unsigned off:{0x30u,0x38u,0x3cu,0x40u,0x70u,0x74u,0x80u,0x84u,0xe0u,0xe4u,0xe8u,0xecu,0xf8u,0xfcu,0x100u,0x104u})
            assert(!std::memcmp(copy.data()+off,native.data()+off,4));
        assert(!std::memcmp(tags,expected,sizeof expected));
    }
    for(int path=0;path<6;path++){
        auto original=source;training_attack::put<uint64_t>(original.data(),0x70,training_attack::thrustId);
        training_attack::put<uint64_t>(original.data(),0x80,path==4?training_attack::heavyId:training_attack::thrustId);
        auto copy=original;uint64_t tags[32]{};int count=0;
        const bool changed=training_attack::thrust(path==0?655:634,path!=1,path==2,path==3,copy.data(),tags,count);
        if(path<5){assert(!changed && copy==original && count==0);}
        else {
            assert(changed && count==7);
            assert(training_attack::get<uint64_t>(copy.data(),0x80)==training_attack::thrustId);
            assert(training_attack::get<float>(copy.data(),0xe0)==75 && training_attack::get<float>(copy.data(),0xe8)==6.25f);
            assert(tags[4]==0x2d08a123full && tags[6]==0xe30fa22201ef0978ull);
            for(unsigned off:{0u,0x48u,0x50u,0x58u,0x60u,0x68u,0x78u,0x90u,0xa0u,0xb0u})
                assert(!std::memcmp(copy.data()+off,original.data()+off,8));
        }
    }
    // Optional captured child thrust after the ordinary-heavy fixture.
    if(argc==3){
        std::ifstream f(argv[2],std::ios::binary);std::array<uint8_t,0x120> native{},copy{};uint64_t expected[7]{},tags[32]{};
        f.read(reinterpret_cast<char*>(native.data()),native.size());f.read(reinterpret_cast<char*>(expected),sizeof expected);
        assert(f && f.peek()==std::char_traits<char>::eof());int count=0;
        training_attack::put<uint64_t>(copy.data(),0x70,training_attack::thrustId);
        training_attack::put<uint64_t>(copy.data(),0x80,training_attack::thrustId);
        assert(training_attack::thrust(634,true,false,false,copy.data(),tags,count));
        for(unsigned off:{0x30u,0x38u,0x3cu,0x40u,0x70u,0x74u,0x80u,0x84u,0xe0u,0xe4u,0xe8u,0xecu,0xf8u,0xfcu,0x100u,0x104u})
            assert(!std::memcmp(copy.data()+off,native.data()+off,4));
        assert(!std::memcmp(tags,expected,sizeof expected));
    }
    std::puts("training attack: native heavy/thrust profiles, pointer isolation, adult/light/guard/kill preservation PASS");
}
