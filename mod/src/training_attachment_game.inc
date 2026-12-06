// Included inside gwr; runs on the native game thread with the gadget inventory.
static training_attachment::State trainingAttachment;
static void trainingAttachmentTick(u8 *hero) {
    if(fp::rigKind.load()!=634 || !hero){trainingAttachment={};return;}
    const u64 epoch=fp::rigEpoch.load();
    if(!epoch || GetCurrentThreadId()!=t_tick.load())return;
    static int signatures=0;
    if(!signatures && g_base){
        static const u8 attach[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
        static const u8 local[]={0x0f,0x10,0x02,0x0f,0x11,0x81,0x20,0x01,0,0,0x41,0x0f,0x10,0x08};
        signatures=!memcmp(g_base+GV_RVA(0x93dec0),attach,sizeof attach)&&!memcmp(g_base+GV_RVA(0x93ee40),local,sizeof local)?1:-1;
        logf("TRAINING ATTACHMENT: native parent/local setters %s",signatures==1?"verified":"unavailable; untouched");
    }
    if(signatures!=1)return;
    u8 *items[64];int slots[64];const int count=gadgets(hero,items,slots,64);
    u8 *item=nullptr;
    for(int i=0;i<count;i++)if(slots[i]==7 && *(u8**)(items[i]+0x38)==hero){
        if(item)return; // ambiguous inventory must not pick an arbitrary sword
        item=items[i];
    }
    // A scene may temporarily remove slot7 from the inventory. Keep the learned
    // local fit for that exact actor/item/rig epoch; no setter is called while
    // absent, and State::plan still rejects a different item when it returns.
    if(!item)return;
    training_attachment::Snapshot before;
    before.hero=(uintptr_t)hero;before.item=(uintptr_t)item;before.epoch=epoch;
    before.rig=634;before.slot=7;before.joint=*(int*)(item+0xf0);
    memcpy(before.rotation,item+0x110,16);memcpy(before.position,item+0x120,16);
    const bool active=g_cfg.xr==4 && !g_playFlat && !g_flatRender.load() && shade::gameplayNow() &&
        !activityBody() && !vrin::trainingCinematic() && swd::on && g_vrKatanaDrawn.load() &&
        g_trainingSwordEpoch.load()==epoch;
    training_attachment::Snapshot desired;
    if(!trainingAttachment.plan(before,active,desired))return;
    // Native 87CA70 uses these two setters in this order, flags=0. The second
    // invalidates the transform through its own virtual callback. Never poke F0.
    ((void(*)(u8*,u8*,int,int))(g_base+GV_RVA(0x93dec0)))(item,hero,desired.joint,0);
    if(*(u8**)(item+0x38)!=hero || *(int*)(item+0xf0)!=desired.joint)return;
    ((void(*)(u8*,const float*,const float*))(g_base+GV_RVA(0x93ee40)))(item,desired.position,desired.rotation);
    trainingAttachment.committed(before,desired);
    logf("TRAINING ATTACHMENT: slot7 %d -> %d (%s); original hand fit retained",
        before.joint,desired.joint,active?"VR hand":"native scene ownership");
}
