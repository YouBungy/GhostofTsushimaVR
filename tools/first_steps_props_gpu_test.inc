// Compile within the real D3D12 WARP tutorial harness. Read pixels for the
// props alone, with controller meshes hidden, through both production views.
static void verifyPracticeProps(ID3D12Resource *readback,const D3D12_PLACED_SUBRESOURCE_FOOTPRINT &footprint){
    using namespace first_steps;
    using namespace first_steps_host;
    const int size=first_steps_gpu::eyeWidth,height=first_steps_gpu::eyeHeight;
    room={};room.active=true;rawHead={};rawHead.orientation.w=1;bodyOrientation={};posed={};
    for(auto &c:tracked)c={};
    const int parts[2]{-1,-1};
    auto draw=[&](Point look,bool expectVisible,const char *name){
        XrView views[2]{};const Point forward{0,0,-1};const Point dir=unit(look);
        const auto axis=cross(forward,dir);float w=1+dot(forward,dir);
        const float length=std::sqrt(dot(axis,axis)+w*w);const float inv=1.f/length;
        const XrQuaternionf q{axis.x*inv,axis.y*inv,axis.z*inv,w*inv};
        for(unsigned e=0;e<2;e++){
            views[e].pose.orientation=q;views[e].pose.position.x=e?.032f:-.032f;views[e].fov={-.89f,.89f,.89f,-.89f};
        }
        demand(SUCCEEDED(alloc[0]->Reset())&&SUCCEEDED(cl->Reset(alloc[0],nullptr)),"reset prop command list");
        const auto frame=first_steps_gpu::record(cl,views,true,parts);demand(frame.drawn,"prop frame submitted");
        auto image=first_steps_gpu::eyes.img[frame.index];
        auto br=barrier(image,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_COPY_SOURCE);cl->ResourceBarrier(1,&br);
        D3D12_TEXTURE_COPY_LOCATION from{image,D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,{}},to{readback,D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT,{}};
        to.PlacedFootprint=footprint;cl->CopyTextureRegion(&to,0,0,0,&from,nullptr);std::swap(br.Transition.StateBefore,br.Transition.StateAfter);cl->ResourceBarrier(1,&br);
        syncTest();::release(first_steps_gpu::eyes);
        unsigned char *pixels=nullptr;demand(SUCCEEDED(readback->Map(0,nullptr,(void**)&pixels)),"read actual prop pixels");
        unsigned seen[2]{};uint64_t hash=1469598103934665603ull;double center[2]{};
        for(int e=0;e<2;e++)for(int y=0;y<height;y++)for(int x=0;x<size;x++){
            const unsigned char *p=pixels+footprint.Offset+y*footprint.Footprint.RowPitch+(e*size+x)*4;
            if(p[0]||p[1]||p[2]){++seen[e];center[e]+=x;hash=(hash^((x+1)*251u+(y+1)*53u+p[0]*7u+p[1]*3u+p[2]))*1099511628211ull;}
        }
        readback->Unmap(0,nullptr);
        if(expectVisible){demand(seen[0]>30&&seen[1]>30&&hash!=0,"prop visible in both eyes");}
        else demand(!seen[0]&&!seen[1],"no gear in controller-only lesson");
        printf("Practice prop %-16s L/R %u/%u pixels, signed disparity %.2f, image %llx\n",name,seen[0],seen[1],
            expectVisible?center[0]/seen[0]-center[1]/seen[1]:0.,(unsigned long long)hash);
        return hash;
    };
    room.page(Lesson::Controllers);draw({0,0,-1},false,"no equipment");
    room.page(Lesson::Draw);draw(room.gear.guard(),true,"sheath and hilt");
    room.page(Lesson::Scabbard);
    for(auto& h:posed.h)h.valid=true;
    auto& leftGrip=posed.h[0];
    leftGrip.p=room.gear.alongRail(room.gear.metres(room.gear.katana.leftAx-room.gear.katana.guardCm));
    leftGrip.grip=true;
    for(unsigned n=0;n<4;++n){
        leftGrip.trigger=(n%2)!=0;
        room.gear.carrySheathTick(posed,1.f/90.f,1000+n*50);
    }
    demand(room.gear.sheath.carried,"displayed prop uses the real double-trigger gesture");
    const Point view{0,-.23f,-.57f};
    leftGrip.p=add(leftGrip.p,subtract(view,room.gear.guard()));room.gear.carrySheathTick(posed,.011f,1211);
    const auto lifted=draw(view,true,"lifted scabbard");
    leftGrip.rotation={0,.5f,0,.8660254f};room.gear.carrySheathTick(posed,.011f,1222);
    demand(draw(view,true,"turned scabbard")!=lifted,"seated blade and sheath follow the left grip in stereo");
    posed={};
    room.page(Lesson::Swing);posed.h[1].valid=true;posed.h[1].p={.12f,-.15f,-.55f};
    const auto blade=draw({0,.07f,-.55f},true,"drawn katana");
    posed.h[1].rotation={0,.38268343f,0,.92387953f};
    demand(draw({0,.07f,-.55f},true,"rotated katana")!=blade,"blade follows hand orientation");
    room.page(Lesson::Bow);draw(room.gear.shoulder(0),true,"shoulder bow");
    room.page(Lesson::Arrow);room.gear.archery.bowSt=bow::B_HELD;room.gear.archery.arrow=bow::A_NOCKED;
    posed.h[0].valid=posed.h[1].valid=true;posed.h[0].p={-.13f,-.13f,-.66f};
    posed.h[1].p=room.gear.stringRest(posed.h[0]);const auto bow=draw({-.13f,-.13f,-.66f},true,"nocked arrow");
    posed.h[1].p=add(posed.h[1].p,{.07f,.04f,.28f});
    demand(draw({-.13f,-.13f,-.66f},true,"drawn bowstring")!=bow,"string and arrow deform across the draw");
    room.page(Lesson::SidePouch);const auto kunai=draw(room.gear.pouchLocation(false),true,"belt kunai");
    room.page(Lesson::BackPouch);demand(draw(room.gear.pouchLocation(true),true,"back pouch bomb")!=kunai,"pouch assets visibly distinct");
    room.page(Lesson::Standoff);room.challengeAt=1;room.phase=2;room.phaseAt=100;room.last=101;
    const auto guarded=draw({0,-.25f,-2.f},true,"standoff opponent");room.phase=3;room.last=room.phaseAt+250;
    demand(guarded!=draw({0,-.25f,-2.f},true,"opponent attacks"),"opponent physically swings during the attack cue");
}


static void verifyRemappedPracticeNavigation(){
    using namespace first_steps;using namespace first_steps_host;
    vrprompt::current={};
    for(int h=0;h<2;h++){
        vrprompt::current.map.hand[h].family=Family::Touch;
        vrprompt::current.bind(h,Control::Secondary,h?vrprompt::Key::B:vrprompt::Key::Y);
    }
    const auto oldWheel=wheel,oldHud=hud;
    wheel={1,Control::Secondary,false};hud={1,Control::Secondary,false};
    room={};room.active=true;titleAllowed=panelVisible=cfg.enabled=true;renderFailed=false;
    rawHead={};rawHead.orientation.w=1;first_steps_host::tapPending=false;replayUntil=0;
    uint64_t clock=2000;
    auto tick=[&](bool pressed,float x=0){
        GvHand hands[2]{};
        for(auto &h:hands){h.poseValid=1;h.grip.q[3]=1;}
        hands[1].buttons=pressed?GV_BTN_SECONDARY:0u;hands[1].stick[0]=x;
        S->gameBeat=clock+=16;sample(hands,clock);
        demand(!hands[1].buttons&&!hands[1].stick[0],"remapped exercise consumes native input");
    };
    room.page(Lesson::Wheel);tick(false);tick(true);
    demand(room.lesson==Lesson::Wheel&&room.phase==1,"B-bound wheel stays on its lesson");
    for(int i=0;i<22;i++)tick(true,.8f);
    demand(room.phase==2&&room.wheelOpen,"B-bound wheel selects while held");tick(true);tick(false);
    demand(room.success&&room.lesson==Lesson::Wheel,"B-bound wheel succeeds after release");
    for(int i=0;i<56;i++)tick(false);
    demand(room.lesson==Lesson::Hud,"wheel displays success before HUD");tick(true);
    demand(room.success&&room.lesson==Lesson::Hud,"B-bound HUD activates without skipping");
    for(int i=0;i<30;i++)tick(true);
    demand(room.lesson==Lesson::Hud,"held HUD control cannot skip its success message");
    for(int i=0;i<30;i++)tick(true);
    demand(room.lesson==Lesson::CombatHud&&!room.fresh,"held HUD control cannot answer the next lesson");
    tick(false);demand(room.fresh,"release rearms navigation");tick(true);
    demand(room.lesson==Lesson::Draw,"fresh mapped Next advances from the combat HUD panel");
    tick(true);tick(false);tick(true);
    demand(room.lesson==Lesson::Swing,"an ordinary new B press still skips");
    wheel=oldWheel;hud=oldHud;puts("Production input PASS: custom right navigation wheel and HUD click, hold, release and next-page isolation");
}
