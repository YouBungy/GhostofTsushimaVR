// Draw the production controller models using the legacy Touch profile reported by VDXR.
static void verifyTexturedControllers(ID3D12Resource *readback, const D3D12_PLACED_SUBRESOURCE_FOOTPRINT &footprint) {
    using namespace first_steps_host;
    namespace art = first_steps_controller_art;
    namespace gpu = first_steps_gpu;
    using namespace first_steps_controller_model;
    struct Sample { const char *system; const char *name; Model model; };
    const Sample cases[] = {
        {"Meta Quest 2", "Touch Controller", Quest2}, {"Meta Quest 3", "Touch Controller", TouchPlus},
        {"Meta Quest 3", "Touch Pro Controller", TouchPro}, {"Oculus Rift", "Rift CV1 controller", RiftTouch},
        {"Oculus Quest", "Touch Controller", Quest1}, {"Meta Quest 3S", "Touch Plus V2", TouchPlusV2}
    };
    const unsigned width=gpu::eyeWidth,height=gpu::eyeHeight;
    const int hints[2]={-1,-1};
    XrView views[2]{};
    for (int e=0;e<2;++e) {
        views[e].pose.orientation.w=1; views[e].pose.position.x=e?.032f:-.032f;
        views[e].fov={-.76f,.76f,.72f,-.72f};
    }
    room={}; room.active=true; room.page(first_steps::Lesson::Controllers);
    rawHead={}; rawHead.orientation.w=1; bodyOrientation={}; bodyOrientation.w=1; posed={};
    for (const auto &sample:cases) {
        strcpy_s(xin::promptSystem,sample.system);
        for (unsigned h=0;h<2;++h) {
            strcpy_s(S->inProfile[h],"/interaction_profiles/oculus/touch_controller");
            strcpy_s(xin::promptController[h],sample.name);
            vrprompt::current.map.hand[h].family=vrprompt::Family::Touch;
            tracked[h]={}; tracked[h].poseValid=1; tracked[h].grip.q[0]=.42261826f; tracked[h].grip.q[3]=.90630779f;
            tracked[h].grip.p[0]=h?.125f:-.125f; tracked[h].grip.p[1]=-.095f; tracked[h].grip.p[2]=-.37f;
            demand(gpu::model(h)==sample.model,"correct art for the identified hand on a legacy Touch profile");
        }
        auto render=[&](bool capture) {
            demand(SUCCEEDED(alloc[0]->Reset())&&SUCCEEDED(cl->Reset(alloc[0],nullptr)),"begin controller frame");
            auto frame=gpu::record(cl,views,true,hints); demand(frame.drawn,"textured controller frame");
            if(capture) {
                auto *image=gpu::eyes.img[frame.index];
                auto b=barrier(image,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_COPY_SOURCE);
                cl->ResourceBarrier(1,&b);
                D3D12_TEXTURE_COPY_LOCATION from{image,D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,{}};
                D3D12_TEXTURE_COPY_LOCATION to{readback,D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT,{}};
                to.PlacedFootprint=footprint; cl->CopyTextureRegion(&to,0,0,0,&from,nullptr);
                std::swap(b.Transition.StateBefore,b.Transition.StateAfter); cl->ResourceBarrier(1,&b);
            }
            syncTest(); ::release(gpu::eyes);
        };
        render(false);
        for(unsigned hand=0;hand<2;++hand) {
            const auto *mesh=art::find(sample.model,hand); demand(mesh && mesh->indices>9000,"original controller triangles");
            const auto &skin=art::skins[mesh->skin]; demand(skin.width>=512 && skin.levels>=10,"paint and mip chain");
            auto &entry=gpu::controller_art_gpu::entries[mesh-art::meshes];
            if(entry.task) demand(WaitForSingleObject(entry.task,5000)==WAIT_OBJECT_0,"controller paint decode");
        }
        render(true);
        for(unsigned hand=0;hand<2;++hand) {
            auto &entry=gpu::controller_art_gpu::entries[art::find(sample.model,hand)-art::meshes];
            demand(entry.texture && entry.geometry && entry.texture->GetDesc().Format==DXGI_FORMAT_BC1_UNORM_SRGB,"authored texture resident on device");
        }
        unsigned char *pixels=nullptr;
        demand(SUCCEEDED(readback->Map(0,nullptr,reinterpret_cast<void**>(&pixels))),"read stereo controller image");
        unsigned surface[2][2]{},tones[2][2][16]{};
        double center[2]{};
        for(unsigned eye=0;eye<2;++eye)for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x) {
            const auto *p=pixels+footprint.Offset+size_t(y)*footprint.Footprint.RowPitch+(width*eye+x)*4;
            const unsigned value=(unsigned(p[0])+p[1]+p[2])/3;
            if(value<=4)continue;
            unsigned hand=x>=width/2;
            ++surface[eye][hand];++tones[eye][hand][value/16];center[eye]+=x;
        }
        for(unsigned eye=0;eye<2;++eye) {
            for(unsigned hand=0;hand<2;++hand) {
                unsigned bins=0;for(unsigned count:tones[eye][hand])if(count>=3)++bins;
                if(surface[eye][hand]<=500 || bins<4) std::fprintf(stderr,"Model %u eye %u hand %u: %u surface pixels in %u luminance bands\n",unsigned(sample.model),eye,hand,surface[eye][hand],bins);
                demand(surface[eye][hand]>500 && bins>=4,"paint and curved surface detail in both eyes and on both hands");
            }
            center[eye]/=surface[eye][0]+surface[eye][1];
        }
        demand(center[0]>center[1]+12,"authored controllers have stereo depth");
        if(const char *proof=std::getenv("GOTVR_CONTROLLER_PROOF_DIR")) {
            auto output=std::filesystem::path(proof)/("controller-"+std::to_string(sample.model)+".ppm");
            std::ofstream image(output,std::ios::binary); image<<"P6\n"<<2*width<<" "<<height<<"\n255\n";
            const bool bgra=gpu::eyes.fmt==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB||gpu::eyes.fmt==DXGI_FORMAT_B8G8R8A8_UNORM;
            for(unsigned y=0;y<height;++y)for(unsigned x=0;x<2*width;++x) {
                const auto *p=pixels+footprint.Offset+size_t(y)*footprint.Footprint.RowPitch+x*4;
                char rgb[]={char(p[bgra?2:0]),char(p[1]),char(p[bgra?0:2])}; image.write(rgb,3);
            }
        }
        readback->Unmap(0,nullptr);
        std::printf("Textured model %u: both authored hands rendered in each eye, %.1f px stereo disparity\n",unsigned(sample.model),center[0]-center[1]);
    }
}
