// Included inside frozen_render_pose. Never mutate attachments from the palette
// hook or the pose job: everything here runs on the game tick thread, at the start of the tick.
// 22 Nov, third headset run (owner: "drawing my sword didn't draw it visually while time was frozen ... the sword STILL
// won't draw after"): the update written here on 21-22 Nov never ran in the game - its search for the katana gadget
// (prologue_target_blade::attached) stopped after 64 of Jin's child entities and every refusal was silent. Rewritten on
// katana_gadget.h: the gadget is found once per tick (up to 512 children), every refusal is logged once per lesson,
// and the same tick-start step hangs the katana on the hand joint when the game leaves a draw unanswered.
using SetLocal=void(*)(u8*,const float*,const float*);
static SetLocal bladeSetLocal=nullptr;
static katana_gadget::Policy katanaPolicy;
static katana_gadget::Seen katanaSeen;
static uint64_t katanaSeenTick=0,katanaEpoch=0;
static u8 *katanaHero=nullptr;
static bool katanaRead(uintptr_t address,void*out,size_t size){
    return address&&gv_safe_copy(out,(const void*)address,size)!=0;
}
// The gadget is ours to touch only while it is still what the search saw: the gadget class, Jin's child, on that joint.
static bool katanaStill(uintptr_t entity,u8 *hero,int joint){
    unsigned char raw[0xf8];
    return entity&&!(entity&7)&&katanaRead(entity,raw,sizeof raw)&&
        katana_gadget::field<uintptr_t>(raw,0)==(uintptr_t)g_base+katana_gadget::gadgetVtableRva&&
        katana_gadget::field<uintptr_t>(raw,0x38)==(uintptr_t)hero&&
        katana_gadget::field<int>(raw,0xf0)==joint&&raw[0xf4]!=0;
}
// Remake the gadget's world place from the joint it rides, now (the game's own setter: local place, then its update).
static bool katanaUpdate(uintptr_t entity){
    float local[8];uintptr_t update=0;
    if(!bladeSetLocal||!katanaRead(entity+0x110,local,sizeof local)||!katana_gadget::finiteLocal(local)||
       !katanaRead((uintptr_t)g_base+katana_gadget::gadgetVtableRva+0x160,&update,sizeof update)||
       update!=(uintptr_t)g_base+0x592f50)return false;
    bladeSetLocal((u8*)entity,local+4,local);return true;
}
static bool katanaMove(uintptr_t entity,u8 *hero,int from,int to,const float *local){
    if(!katanaStill(entity,hero,from))return false;
    *(int*)(entity+0xf0)=to;
    if(local)memcpy((void*)(entity+0x110),local,8*sizeof(float));
    return true;
}
static bool jointWorldOk(u8 *nd,int joint){
    uintptr_t worlds=0;float world[16];
    if(!katanaRead((uintptr_t)nd+0x278,&worlds,sizeof worlds)||!worlds||!katanaRead(worlds+size_t(joint+1)*64,world,sizeof world))return false;
    for(float value:world)if(!std::isfinite(value))return false;
    for(unsigned r=0;r<3;++r){const float*p=world+r*4;if(p[0]*p[0]+p[1]*p[1]+p[2]*p[2]<.0001f)return false;}
    return true;
}
// Every game tick, first thing: where the katana gadget is, and whether the mod hangs it on the hand joint or back.
static void katanaTick(){
    if(GetCurrentThreadId()!=t_tick.load()||g_playFlat||g_cfg.xr!=4||g_freezeNow.load()||g_zPhase.load()>0)return;
    u8 *hero=heroPtr();const uint64_t tick=g_simTicks.load(),epoch=rigEpoch.load();
    if(hero!=katanaHero||epoch!=katanaEpoch){katanaHero=hero;katanaEpoch=epoch;katanaPolicy.reset();}
    katana_gadget::Seen seen;
    if(hero&&hero==node&&rigKind.load()==655)seen=katana_gadget::find((uintptr_t)g_base,(uintptr_t)hero,katanaRead);
    katanaSeen=seen;katanaSeenTick=tick;
    SwordPub sword{};
    const bool have=hero&&swordSnapshot(sword)>=0&&sword.owner.matches(rigOwner(hero,655));
    katana_gadget::Policy::In in;
    in.found=seen.ok();in.joint=seen.joint;in.local=seen.local;
    in.bladeOut=have&&sword.state!=sword::S_SHEATHED&&activeNow&&!activityBody()&&!g_flatRender.load();
    in.canPlace=have&&sword.gameBlade==katana_gadget::handJoint&&homeOk.load()&&parState.load()>0&&!hideGameBlade.load();
    in.gameOut=gameDrawn.load()!=0;in.nowMs=GetTickCount64();in.tick=tick;
    const bool hadHand=katanaPolicy.handKnown,hadHip=katanaPolicy.hipKnown;
    const auto act=katanaPolicy.step(in);
    if(katanaPolicy.handKnown&&!hadHand){const float*l=katanaPolicy.handLocal;
        logf("KATANA GADGET: on the hand joint 637 the game keeps it at rotation %.4f %.4f %.4f %.4f, position %.3f %.3f %.3f (learned from the game's own draw)",l[0],l[1],l[2],l[3],l[4],l[5],l[6]);}
    if(katanaPolicy.hipKnown&&!hadHip){const float*l=katanaPolicy.hipLocal;
        logf("KATANA GADGET: on the hip joint 592 the game keeps it at rotation %.4f %.4f %.4f %.4f, position %.3f %.3f %.3f (%u child entities walked)",l[0],l[1],l[2],l[3],l[4],l[5],l[6],seen.children);}
    int joint=seen.joint;
    if(act==katana_gadget::Policy::ToHand){
        const bool world=jointWorldOk(hero,katana_gadget::handJoint);
        if(world&&katanaMove(seen.entity,hero,katana_gadget::hipJoint,katana_gadget::handJoint,katanaPolicy.handKnown?katanaPolicy.handLocal:nullptr)){
            joint=katana_gadget::handJoint;katanaPolicy.wroteLocal=katanaPolicy.handKnown;
            const bool updated=katanaUpdate(seen.entity);
            static unsigned told=0;if(told++<30)
                logf("KATANA GADGET: your katana is out and the game left its own on the hip - the katana (gadget %p) is hung on the hand joint 637 by the mod%s; the scabbard stays on the hip (%s)",
                     (void*)seen.entity,katanaPolicy.handKnown?"":", its place on that joint not yet seen from the game (the hip's is kept)",updated?"updated at once":"the game's next update shows it");
        }else{
            katanaPolicy.forced=false;
            static unsigned told=0;if(told++<10)
                logf("KATANA GADGET: not hung on the hand joint - %s",world?"the gadget changed while it was looked at":"joint 637 has no usable place yet");
        }
    }else if(act==katana_gadget::Policy::ToHip){
        if(katanaMove(seen.entity,hero,katana_gadget::handJoint,katana_gadget::hipJoint,katanaPolicy.wroteLocal&&katanaPolicy.hipKnown?katanaPolicy.hipLocal:nullptr)){
            joint=katana_gadget::hipJoint;katanaPolicy.wroteLocal=false;
            const bool updated=katanaUpdate(seen.entity);
            static unsigned told=0;if(told++<30)
                logf("KATANA GADGET: your katana is home - the katana (gadget %p) is hung back on the hip joint 592 (%s)",(void*)seen.entity,updated?"updated at once":"the game's next update shows it");
        }else{
            static unsigned told=0;if(told++<10)logf("KATANA GADGET: not hung back on the hip - the gadget changed while it was looked at");
        }
    }
    katanaShared.publish(seen,joint,katanaPolicy.armed(),katanaPolicy.forced,tick);
}
// The frozen lesson: nothing remakes the katana's place from joint 637 while game time stands still, so it is remade
// here each tick from the pose the body refresh has just written. No refusal is silent (once per reason per lesson).
static uint64_t bladeWhyGeneration=0,bladeToldGeneration=0;static int bladeWhyLast=-1,bladeWhyLines=0;
static void bladeRefused(uint64_t generation,int why,const char *text,int value=0){
    if(bladeWhyGeneration!=generation){bladeWhyGeneration=generation;bladeWhyLast=-1;bladeWhyLines=0;}
    if(bladeWhyLast!=why&&bladeWhyLines<12){bladeWhyLast=why;++bladeWhyLines;
        logf("PROLOGUE TARGETING BLADE: generation %llu katana not refreshed - %s (%d)",(unsigned long long)generation,text,value);}
}
static void lessonBlade(bool applied){
    if(!applied||GetCurrentThreadId()!=t_tick.load())return;   // refreshTick has said why the body was left alone
    const uint64_t generation=prologue_targeting_game::generation();if(!generation)return;
    u8 *nd=node;const uint64_t tick=g_simTicks.load();
    if(!bladeSetLocal){bladeRefused(generation,20,"the game's attachment setter was not found at start-up");return;}
    if(katanaSeenTick!=tick||katanaHero!=nd){bladeRefused(generation,21,"the katana gadget was not looked for this tick");return;}
    if(!katanaSeen.ok()){bladeRefused(generation,30+int(katanaSeen.why),katana_gadget::text(katanaSeen.why),int(katanaSeen.children));return;}
    const int joint=katanaShared.joint.load();
    if(joint!=katana_gadget::handJoint){bladeRefused(generation,22,"the katana gadget rides this joint, not the hand joint 637",joint);return;}
    if(!(katanaSeen.flags&4)){bladeRefused(generation,23,"the katana gadget is switched off for updates (+0xE2)",int(katanaSeen.flags));return;}
    if(!jointWorldOk(nd,katana_gadget::handJoint)){bladeRefused(generation,24,"joint 637 has no usable place in Jin's joint array");return;}
    if(!katanaStill(katanaSeen.entity,nd,katana_gadget::handJoint)){bladeRefused(generation,25,"the katana gadget changed since it was found this tick");return;}
    if(!katanaUpdate(katanaSeen.entity)){bladeRefused(generation,26,"the gadget's local place or its update routine is not as expected");return;}
    if(bladeToldGeneration!=generation){bladeToldGeneration=generation;
        logf("PROLOGUE TARGETING BLADE: generation %llu - the katana (gadget %p on the hand joint 637, %u child entities walked) is placed from the refreshed pose at the start of each tick",
             (unsigned long long)generation,(void*)katanaSeen.entity,katanaSeen.children);}
}
static void installBladeSetter(){
    const u8 signature[]={0x0f,0x10,0x02,0x0f,0x11,0x81,0x20,0x01,0x00,0x00,
        0x41,0x0f,0x10,0x08,0x0f,0x11,0x89,0x10,0x01,0x00,0x00,
        0x48,0x8b,0x01,0x48,0xff,0xa0,0x60,0x01,0x00,0x00};   // 93EE58 is 48 FF A0 (REX.W jmp): the 22 Nov build left the 48 out and the setter was refused
    if(readable(g_base+0x93ee40,sizeof signature)&&!memcmp(g_base+0x93ee40,signature,sizeof signature))
        bladeSetLocal=(SetLocal)(g_base+0x93ee40);
    else logf("TARGETING VRIK: native attachment setter signature mismatch; unchanged");
}
