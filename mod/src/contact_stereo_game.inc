namespace contacts {
static contact_stereo::Pair stereoPair;

static bool frozenView(){
    return contact_stereo::frozenView(g_freezeNow.load(std::memory_order_relaxed)!=0,
                                      g_zPhase.load(std::memory_order_relaxed));
}

static bool applyForView(u8 *nd,float *pose,int count,u32 worldEpoch,bool transition,
                         bool nativeRecoilPose,bool copied){
    const bool partner=frozenView();
    if(!contact_control::enabled.load(std::memory_order_relaxed) && scabbard_scene_link::link.neededNow()){
        stereoPair.clear();
        if(!partner&&!transition&&!activityBody())sampleLooseWorld(nd,count,worldEpoch,contact_control::nowNs());
        return false;
    }
    const bool eligible=nd&&pose&&count>0&&count<=JOINT_CAP&&!transition&&!g_playFlat&&!activityBody()&&
                        contact_control::enabled.load(std::memory_order_relaxed);
    if(!eligible){
        stereoPair.clear();
        if(partner)return false;
        return copied?applyCopied(nd,pose,count,worldEpoch,transition,nativeRecoilPose):
                      apply(nd,pose,count,worldEpoch,transition,nativeRecoilPose);
    }
    const contact_stereo::Tick stamp{rigOwner(nd,count),g_simTicks.load(std::memory_order_relaxed),worldEpoch};
    const float *nodeMatrix=reinterpret_cast<const float*>(nd+0x150);
    if(partner){
        const auto replay=stereoPair.show(stamp,nodeMatrix,pose);
        if(replay==contact_stereo::Replay::DifferentPose)
            return applyCopiedAt(nd,pose,count,worldEpoch,transition,contact_control::nowNs(),nativeRecoilPose,true);
        return replay==contact_stereo::Replay::Applied;
    }
    static thread_local std::vector<float> beforeContact;
    beforeContact.assign(pose,pose+size_t(count)*16);
    const bool moved=copied?applyCopied(nd,pose,count,worldEpoch,transition,nativeRecoilPose):
                            apply(nd,pose,count,worldEpoch,transition,nativeRecoilPose);
    stereoPair.remember(stamp,nodeMatrix,beforeContact.data(),pose,moved,copied);
    return moved;
}
}
