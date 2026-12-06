// Included inside z0 after the camera helpers. No resource or saved-setting changes.
namespace celestialQuery {
using AngularQuery = void (*)(u8 *,u8 *,u8 *,int,const float *,float,int);
static AngularQuery angularQuery=nullptr;
static void hAngularQuery(u8 *self,u8 *ctx,u8 *cam,int index,const float *direction,float angle,int flags) {
    const auto caller=(u8 *)__builtin_return_address(0);
    // These two calls are the celestial direction/reference queries only.
    // Local lamps use the separate finite-position query path (797290).
    // Native 796F00 builds a unit directional quad then projects it with +430.
    // Our right-eye +430 contains the finite-world origin shift in its last
    // row. Applying that centimetre-scale shift to a UNIT sky direction can
    // put the entire quad behind the eye (live: right reference query 0 pixels).
    // Use this eye's rotation/projection but its projection-only last row.
    if(g_flareDirectionalQuery.load() && g_zPhase.load()==1 && !g_flatRender.load() && !g_afw.load() &&
       self==g_base+GV_RVA(0x34B63C0) && (caller==g_base+GV_RVA(0x6118AD)||caller==g_base+GV_RVA(0x6118DD)) &&
       cam && readable(cam,taa::CAMSZ)) {
        alignas(16) u8 copy[taa::CAMSZ];memcpy(copy,cam,sizeof copy);
        if (!celestial_projection::angular((float *)(copy+0x430),(const float *)(cam+0x430),(const float *)(cam+0x200))) { angularQuery(self,ctx,cam,index,direction,angle,flags); return; }
        angularQuery(self,ctx,copy,index,direction,angle,flags);
    } else angularQuery(self,ctx,cam,index,direction,angle,flags);
}
static void install() {
    const Sig q={"celestial angular occlusion query",GV_RVA(0x796F00),"48 8B C4 53 55 56 57 41 56 48 81 EC 50 01 00 00"};
    const Sig a={"celestial visibility call",GV_RVA(0x6118A8),(game_layout::updated ? "E8 93 55 18 00" : "E8 53 56 18 00")};
    const Sig b={"celestial reference call",GV_RVA(0x6118D8),(game_layout::updated ? "E8 63 55 18 00" : "E8 23 56 18 00")};
    const auto status=checkSig(q)&&checkSig(a)&&checkSig(b)?MH_CreateHook(g_base+q.rva,(void *)hAngularQuery,(void **)&angularQuery):MH_ERROR_NOT_EXECUTABLE;
    logf("CELESTIAL QUERY: direction-only projection %s; native stereo only",MH_StatusToString(status));
}
}
