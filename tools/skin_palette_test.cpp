#include "../mod/src/skin_palette_math.h"
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
struct Capture {
    std::uint32_t magic,joints,frame,pad;std::uint64_t node,source;
    float world[16],origin[4],pose[1024*16],inverseBind[1024*12],output[1024*12];
};
int main(int argc,char **argv) {
    float p[16]={0,1,0,0,-1,0,0,0,0,0,1,0,10,20,30,1};
    float w[16]={1,0,0,0,0,1,0,0,0,0,1,0,1000,2000,3000,1};
    float ib[12]={1,0,0,-2,0,1,0,-3,0,0,1,-4},origin[3]={999,1998,2997},out[12];
    bool ok=skin_palette_math::build(p,ib,w,origin,out);
    const float expected[12]={0,-1,0,14,1,0,0,20,0,0,1,29};
    for(int i=0;i<12;++i)ok=ok&&std::fabs(out[i]-expected[i])<1e-6f;
    float unchanged[12];std::memcpy(unchanged,out,sizeof out);
    const float saved=ib[5];ib[5]=std::numeric_limits<float>::quiet_NaN();
    ok=ok&&!skin_palette_math::build(p,ib,w,origin,out)&&!std::memcmp(out,unchanged,sizeof out);ib[5]=saved;
    std::printf("skin palette rotation, inverse bind and relative origin: %s\n",ok?"PASS":"FAIL");
    if(argc>1) {
        static Capture c;FILE *f=std::fopen(argv[1],"rb");
        if(!f){std::puts("capture unavailable");return 2;}
        const auto n=std::fread(&c,1,sizeof c,f);const int extra=std::fgetc(f);std::fclose(f);
        if(n!=sizeof c||extra!=EOF||c.magic!=0x48575032||c.joints<1||c.joints>1024)return 3;
        float maximum=0;unsigned bad=0;
        for(unsigned j=0;j<c.joints;++j) {
            if(!skin_palette_math::build(c.pose+j*16,c.inverseBind+j*12,c.world,c.origin,out))return 4;
            for(unsigned k=0;k<12;++k){const float d=std::fabs(out[k]-c.output[j*12+k]);maximum=std::fmax(maximum,d);if(d>.002f)++bad;}
        }
        std::printf("native captured palette: joints=%u max_difference=%.9g components_over_0.002=%u\n",c.joints,maximum,bad);
        ok=ok&&!bad;
    }
    return ok?0:1;
}
