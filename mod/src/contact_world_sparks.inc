// Included inside fp::contacts. Only confirmed pose publication can emit.
static world_spark_event::Gate worldSparkGate;
static std::mutex worldSparkMutex;
static void (*worldSparkOutput)(world_spark_event::Event)=nullptr;
static bool worldSparkPosted=false;
static void stopSparkPublication(){
    if(worldSparkPosted&&worldSparkOutput){worldSparkOutput({});worldSparkPosted=false;}
}
static void worldSparksStop(){
    std::unique_lock<std::mutex> lock(worldSparkMutex,std::try_to_lock);
    if(!lock.owns_lock())return;
    worldSparkGate.clear();stopSparkPublication();
}
static void worldSparksSample(u64 epoch,u64 item,u64 ns,u64 now,u32 renderEpoch,float units,
                            bool verified,bool metal,const contact_constraints::Result &result){
    if(!worldSparkOutput)return;
    std::unique_lock<std::mutex> lock(worldSparkMutex,std::try_to_lock);
    if(!lock.owns_lock())return;
    world_spark_event::Contact hit{};u64 id=0;
    if(worldSparkGate.step(epoch,item,ns,verified,metal,result.bladeWorld,result.bladeWorldCount,hit,id)){
        world_spark_event::Event event{};event.id=id;event.issuedMs=now;event.epoch=renderEpoch;event.units=units;
        for(int k=0;k<3;++k){event.point[k]=hit.point[k];event.normal[k]=hit.normal[k];}
        event.power=std::min(1.f,.35f+(hit.speed-1.5f)*.12f);
        worldSparkOutput(event);worldSparkPosted=true;
    }else if(!verified||!metal)stopSparkPublication();
}
