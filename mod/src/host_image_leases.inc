// Included after the host's shared memory, GPU fence and texture-generation state.
namespace borrowed_images {
struct Entry { uint32_t gen=0; uint64_t until=0; bool owned=false,keep=false,used=false; };
static Entry entries[GV_TEXCOUNT+GV_LAYCOUNT];
static void retire() {
    if(!S) return;
    const uint64_t completed=ownFence?ownFence->GetCompletedValue():0;
    for(int i=0;i<GV_TEXCOUNT+GV_LAYCOUNT;i++) { auto &e=entries[i];
        if(e.owned && !e.keep && completed>=e.until) {
            GvLeaseAtomic a{&S->imageLease[i]};
            image_lease::release(a,e.gen,image_lease::Reader);e=Entry{};
        }
    }
}
static bool owns(unsigned i) {
    if(!S || i>=GV_TEXCOUNT+GV_LAYCOUNT) return false;
    const auto &e=entries[i]; GvLeaseAtomic a{&S->imageLease[i]};
    return e.owned && e.gen==(uint32_t)texGen && a.load()==image_lease::token(e.gen,image_lease::Reader);
}
static void begin() {
    retire();
    for(auto &e:entries) {e.keep=false;e.used=false;}
}
static bool take(unsigned i) {
    if(!S || i>=GV_TEXCOUNT+GV_LAYCOUNT || texGen<=0 || S->texGen!=texGen) return false;
    auto &e=entries[i];
    if(e.owned && e.gen==(uint32_t)texGen) return true;
    GvLeaseAtomic a{&S->imageLease[i]};
    if(!image_lease::claim(a,(uint32_t)texGen,image_lease::Reader)) return false;
    e=Entry{};e.owned=true;e.gen=(uint32_t)texGen;return true;
}
static void dropUnread(unsigned i) {
    if(!S || i>=GV_TEXCOUNT+GV_LAYCOUNT)return;
    auto &e=entries[i];
    // Only a new CPU inspection claim, never selected or submitted GPU work.
    if(e.owned && !e.keep && !e.used && !e.until){
        GvLeaseAtomic a{&S->imageLease[i]};
        if(image_lease::release(a,e.gen,image_lease::Reader))e=Entry{};
    }
}
static void use(unsigned i,bool keep) {
    if(i>=GV_TEXCOUNT+GV_LAYCOUNT) return;
    auto &e=entries[i];if(e.owned) {e.used=true;e.keep=keep;}
}
static void submitted(uint64_t fence) {
    for(auto &e:entries) if(e.owned && e.used) e.until=fence;
    retire();
}
static void abandon() {
    for(auto &e:entries) e.keep=false;
    retire(); // A timeout/device stall does NOT release a live GPU borrow.
}
}
