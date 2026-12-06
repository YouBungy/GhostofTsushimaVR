// Included inside xin. OpenXR 1.0 bound sources report the user's effective bindings.
// Query once after sync on focus or binding changes. No calls on the render path.
static PFN_xrEnumerateBoundSourcesForAction promptSources=nullptr;
static PFN_xrGetInputSourceLocalizedName promptLocalized=nullptr;
static char promptSystem[XR_MAX_SYSTEM_NAME_SIZE]{};
static char promptController[2][128]{};
static constexpr int promptAction[vrprompt::controlCount]={
    A_PRIMARY,A_SECONDARY,A_TRIGGER,A_SQUEEZE,A_STICK,A_STICKCLICK,A_MENU,
    A_PAD_UP,A_PAD_LEFT,A_PAD_RIGHT,A_PAD_X,A_PAD_Y,A_PAD_MENU,A_PAD_SHOULDER};
static void sourceName(XrPath source,XrInputSourceLocalizedNameFlags flags,char *out,u32 capacity) {
    if(!promptLocalized)return;
    XrInputSourceLocalizedNameGetInfo info{XR_TYPE_INPUT_SOURCE_LOCALIZED_NAME_GET_INFO};
    info.sourcePath=source;info.whichComponents=flags;
    u32 count=0;
    if(XR_FAILED(promptLocalized(sess,&info,capacity,&count,out)) || !count || count>capacity)out[0]=0;
    out[capacity-1]=0;
}
static int promptLocalizedHand(const char *name,const char (&known)[2][96]){
    if(!name[0])return -1;
    const bool left=known[0][0]&&!strcmp(known[0],name),right=known[1][0]&&!strcmp(known[1],name);
    if(left!=right)return right?1:0;
    if(!_stricmp(name,"left")||!_stricmp(name,"left hand")||!strcmp(name,"/user/hand/left"))return 0;
    if(!_stricmp(name,"right")||!_stricmp(name,"right hand")||!strcmp(name,"/user/hand/right"))return 1;
    return -1;
}
static vrprompt::Key promptLocalizedKey(vrprompt::Family family,int hand,const char *name){
    using namespace vrprompt;
    if(!name[0])return Key::None;
    const auto shoulder=localizedShoulder(family,hand,name);
    if(shoulder!=Key::Other)return shoulder;
    // Opaque bound sources may still have a fully recognizable button name.
    // Preserve any other localized or vendor-specific name verbatim.
    constexpr const char *letters[]={"A","B","X","Y"};
    constexpr const char *paths[]={"/input/a/click","/input/b/click","/input/x/click","/input/y/click"};
    for(int i=0;i<4;++i)if(!_strnicmp(name,letters[i],1)&&(!name[1]||!_stricmp(name+1," button")))
        return physicalKey(family,hand,paths[i]);
    for(unsigned k=unsigned(Key::Cross);k<unsigned(Key::Other);++k)
        if(!_stricmp(name,keyName(Key(k))))return Key(k);
    return Key::Other;
}
static void refreshPrompts(const char (&profiles)[2][XR_MAX_PATH_LENGTH]) {
    using namespace vrprompt;
    struct Source {char path[XR_MAX_PATH_LENGTH]{};char component[96]{};bool localizedOnly=false;};
    struct UnknownHand {XrPath source;int control;};
    Source sources[2][controlCount]{};
    UnknownHand unassigned[32*controlCount]{};unsigned pending=0;
    char hardware[2][128]{},handName[2][96]{};
    bool enumerated[controlCount]{};
    auto accept=[&](int c,int h,XrPath source,const char *path){
        char component[96]{};sourceName(source,XR_INPUT_SOURCE_LOCALIZED_NAME_COMPONENT_BIT,component,sizeof component);
        const bool opaque=!path;const char *stable=opaque?component:path;
        if(!stable[0])return;
        auto &src=sources[h][c];
        // Multiple physical sources can be valid. Prefer a recognized path,
        // then choose a deterministic label or path within that group.
        if(src.path[0]&&((!src.localizedOnly&&opaque)||(src.localizedOnly==opaque&&strcmp(src.path,stable)<=0)))return;
        std::snprintf(src.path,sizeof src.path,"%s",stable);
        std::snprintf(src.component,sizeof src.component,"%s",component);src.localizedOnly=opaque;
        if(!hardware[h][0])sourceName(source,XR_INPUT_SOURCE_LOCALIZED_NAME_INTERACTION_PROFILE_BIT,hardware[h],sizeof hardware[h]);
    };
    for(int c=0;c<controlCount;++c){
        if(!promptSources)break;
        XrBoundSourcesForActionEnumerateInfo info{XR_TYPE_BOUND_SOURCES_FOR_ACTION_ENUMERATE_INFO};
        info.action=act[promptAction[c]];
        XrPath paths[32];u32 count=0;
        if(XR_FAILED(promptSources(sess,&info,32,&count,paths))||count>32)continue;
        enumerated[c]=true;
        for(u32 i=0;i<count;++i){
            char path[XR_MAX_PATH_LENGTH]{};u32 bytes=0;int h=-1;
            if(sPathToStr&&XR_SUCCEEDED(sPathToStr(inst,paths[i],sizeof path,&bytes,path))&&bytes>=2&&bytes<=sizeof path)
                h=!strncmp(path,"/user/hand/left/",16)?0:!strncmp(path,"/user/hand/right/",17)?1:-1;
            if(h<0){unassigned[pending++]={paths[i],c};continue;}
            if(!handName[h][0])sourceName(paths[i],XR_INPUT_SOURCE_LOCALIZED_NAME_USER_PATH_BIT,handName[h],sizeof handName[h]);
            accept(c,h,paths[i],path);
        }
    }
    // OpenXR bound-source paths are opaque. Localize against resolved hand
    // names even if an action listed the unknown source before the known one.
    for(unsigned i=0;i<pending;++i){
        const auto &u=unassigned[i];char name[96]{};
        sourceName(u.source,XR_INPUT_SOURCE_LOCALIZED_NAME_USER_PATH_BIT,name,sizeof name);
        const int h=promptLocalizedHand(name,handName);
        if(h>=0)accept(u.control,h,u.source,nullptr);
    }
    Cache next{};
    for(int h=0;h<2;++h){
        const auto f=identify(profiles[h],hardware[h],promptSystem);
        next.map.hand[h].family=f;
        const Profile *profile=nullptr;
        for(const auto &p:kProfiles)if(!strcmp(p.path,profiles[h])){profile=&p;break;}
        for(int c=0;c<controlCount;++c){
            const auto ctrl=Control(c);
            const auto &src=sources[h][c];
            const char *path=src.path;
            if(!*path && !enumerated[c] && profile){
                for(int b=0;b<profile->n;++b){
                    const auto &binding=profile->b[b];
                    if(binding.act==promptAction[c] && (binding.hand==h || binding.hand==2)){path=binding.path;break;}
                }
            }
            Key key=Key::None;
            if(path[0] && profiles[h][0]){
                key=src.localizedOnly ? promptLocalizedKey(f,h,src.component) : physicalKey(f,h,path);
                if(!src.localizedOnly && key==Key::Other && src.component[0])key=promptLocalizedKey(f,h,src.component);
            }
            next.bind(h,ctrl,key,src.component);
        }
        auto &hand=next.map.hand[h];
        if(f==Family::Vive && hand.key[unsigned(Control::Primary)]==Key::None &&
           hand.key[unsigned(Control::StickClick)]==Key::PadClick)
            next.bind(h,Control::Primary,Key::PadCenter);
        if(f==Family::Frame && !h && hand.key[unsigned(Control::Secondary)]==Key::None){
            for(Control alternative:{Control::PadUp,Control::PadLeft,Control::PadRight}){
                const auto key=hand.key[unsigned(alternative)];
                if(key!=Key::None){next.bind(h,Control::Secondary,key,sources[h][unsigned(alternative)].component);break;}
            }
        }
    }
    std::memcpy(promptController,hardware,sizeof(promptController));
    current=next;
}

