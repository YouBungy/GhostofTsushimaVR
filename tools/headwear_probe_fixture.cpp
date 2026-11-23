// Included by headwear_probe_test.py after the actual binder fixture support.
// Observed native pair phase is not proof of asynchronous eye ownership, and
// the diagnostic binding remains explicitly labeled last_seen. This tests
// evidence retention, not rendering correctness or complete capture coverage.
static int callNative(unsigned start,void *handle){
    // A private CPU stub models the verified call site's actual return RVA.
    // Production headwear::descriptor obtains it with __builtin_return_address.
    const auto target=(void*)headwear::descriptor;
    u8 bytes[]={0x48,0x83,0xec,0x28,0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xd0,0x48,0x83,0xc4,0x28,0xc3};
    memcpy(bytes+6,&target,8);memcpy(g_base+start,bytes,sizeof bytes);
    FlushInstructionCache(GetCurrentProcess(),g_base+start,sizeof bytes);
    return ((int(*)(void*))(g_base+start))(handle);
}
int main(int argc,char **argv){
    assert(argc==2);mbstowcs(g_dir,argv[1],MAX_PATH-1);
    g_base=(u8*)VirtualAlloc(nullptr,0xb00000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);assert(g_base);
    *(u32*)(g_base+RVA_FRAMECTR)=10;
    alignas(16)u8 context[0x2a60]{},view[0x13c0]{},view2[0x13c0]{},record[128]{},object[512]{},binding[512]{};
    alignas(16)u8 pal[2][0x60]{},handle[2][32]{};
    u64 keys[1]{};u8 *range[4]{context,view,nullptr,nullptr};
    put((u8*)range,0x18,int(0));put((u8*)range,0x1c,int(1));
    put(view,0x13b0,record);put(view,0x13b8,keys);memcpy(view2,view,sizeof view);
    put(record,8,object);put(record,0x10,binding);put(binding,0x68,fp::hero);put(binding,0x20,fp::hero+0x500);
    for(unsigned i=0;i<2;++i){put(binding,8+8*i,pal[i]);put(pal[i],8,handle[i]);put(handle[i],0,uintptr_t(0x10000+17+i));}
    put(context,0x2a50,int(2));tick=20;g_zPhase=0;
    headwear_probe::collect(range,nullptr);assert(headwear_probe::count==0&&logCalls==0);
    headwear_probe::until=GetTickCount64()+4000;
    headwear_probe::collect(range,nullptr);assert(headwear_probe::count==1);
    headwear_probe::collect(range,nullptr);assert(headwear_probe::count==1); // exact duplicate only
    put(context,0x2a50,int(5));headwear_probe::collect(range,nullptr);assert(headwear_probe::count==2);
    g_zPhase=1;tick=21;headwear_probe::collect(range,nullptr);assert(headwear_probe::count==3);
    range[1]=view2;headwear_probe::collect(range,nullptr);assert(headwear_probe::count==4);
    assert(headwear_probe::records[0].pass==2&&headwear_probe::records[0].phase==0);
    assert(headwear_probe::records[1].pass==5&&headwear_probe::records[1].phase==0);
    assert(headwear_probe::records[2].phase==1&&headwear_probe::records[2].frame==21);
    assert(headwear_probe::records[3].view==(u64)view2&&headwear_probe::records[3].nativeFrame==10);
    *(u32*)(g_base+RVA_FRAMECTR)=11;
    headwear_probe::collect(range,nullptr);assert(headwear_probe::count==4); // bounded one native frame
    *(u32*)(g_base+RVA_FRAMECTR)=10;
    headwear_probe::count=0;headwear_probe::frame=0;
    for(unsigned i=0;i<110;++i){tick=100+i;headwear_probe::collect(range,nullptr);}
    assert(headwear_probe::count==96&&logCalls==0);
    headwear_probe::until=0;headwear_probe::count=0;headwear_probe::frame=0;
    headwear_probe::collect(range,nullptr);assert(headwear_probe::count==0);

    headwear::originalDescriptor=descriptor;headwear::descriptorObserver=headwear_probe::descriptor;
    headwear_probe::ownedBinding=(u64)binding;headwear_probe::descriptorUntil=GetTickCount64()+4000;
    tick=20;g_zPhase=0;
    assert(callNative(0xaad526,handle[0])==17);assert(headwear_probe::descriptorCount==1);
    assert(headwear_probe::descriptors[0].caller==0xaad536&&headwear_probe::descriptors[0].previous==0);
    assert(callNative(0xaad526,handle[0])==17);assert(headwear_probe::descriptorCount==1);
    assert(callNative(0xaad56c,handle[1])==18);assert(headwear_probe::descriptorCount==2);
    assert(headwear_probe::descriptors[1].caller==0xaad57c&&headwear_probe::descriptors[1].previous==1);
    g_zPhase=1;tick=21;assert(callNative(0xaad526,handle[0])==17);assert(headwear_probe::descriptorCount==3);
    assert(headwear_probe::descriptors[2].phase==1&&headwear_probe::descriptors[2].frame==21);
    assert(callNative(0xaad56c,handle[1])==18);assert(headwear_probe::descriptorCount==4);
    // The direct production observer receives the real caller even when native
    // selection has no override; unknown caller RVAs remain distinguishable.
    assert(callNative(0x1000,handle[0])==17);assert(headwear_probe::descriptorCount==5);
    assert(headwear_probe::descriptors[4].caller==0x1010);
    for(unsigned i=0;i<80;++i){tick=100+i;assert(callNative(0xaad526,handle[0])==17);}
    assert(headwear_probe::descriptorCount==64&&logCalls==0);
    headwear_probe::descriptorPending=true;headwear_probe::descriptorUntil=GetTickCount64()-1;
    headwear_probe::poll();assert(logCalls==65&&!headwear_probe::descriptorPending);
    headwear_probe::descriptorUntil=0;
    assert(callNative(0xaad526,handle[0])==17&&logCalls==65);
    assert(headwear_probe::descriptorCount==64);
    VirtualFree(g_base,0,MEM_RELEASE);
    puts("PASS: actual probe retains both virtual eye frames, passes and view identities inside one native frame; exact duplicates collapse; real wrapper caller reaches observer; 96/64 record bounds and opt-in-only 65-line descriptor flush preserved.");
}
