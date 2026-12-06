// Included inside first_steps_gpu, after upload(). Model I/O only starts inside practice.
struct DeviceGeometry {
    first_steps_controller_model::Driver kind{};
    int hand=0;
    HANDLE task=nullptr;
    bool attempted=false;
    first_steps_driver_geometry::Mesh pending;
    ID3D12Resource *buffer=nullptr;
    first_steps_models::Range range{};
};
static DeviceGeometry deviceGeometry[4][2];

static DWORD WINAPI readDeviceModel(LPVOID context) {
    using namespace first_steps_driver_geometry;
    auto &slot=*static_cast<DeviceGeometry*>(context);
    wchar_t appData[32768];
    DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",appData,32768);
    if(!n || n>=32768)return 0;
    auto roots=driverRoots(fs::path(appData)/L"openvr"/L"openvrpaths.vrpath");
    const auto file=findModel(roots,slot.kind,slot.hand);
    if(!file.empty())loadModel(file,slot.pending);
    return 0;
}
static void clearDeviceModels(){
    for(auto &pair:deviceGeometry)for(auto &cell:pair){
        if(cell.task){WaitForSingleObject(cell.task,INFINITE);CloseHandle(cell.task);}
        drop(cell.buffer);cell=DeviceGeometry{};
    }
}
static DeviceGeometry *deviceModel(int hand) {
    using namespace first_steps_controller_model;
    const auto kind=driver(S->inProfile[hand],xin::promptController[hand],vrprompt::profileFamily(hand));
    if(kind==Driver::None)return nullptr;
    auto &cell=deviceGeometry[unsigned(kind)-1][hand];
    if(!cell.attempted){
        cell.attempted=true;cell.kind=kind;cell.hand=hand;
        cell.task=CreateThread(nullptr,0,readDeviceModel,&cell,0,nullptr);
    }
    if(cell.task && WaitForSingleObject(cell.task,0)==WAIT_OBJECT_0){
        CloseHandle(cell.task);cell.task=nullptr;
        auto mesh=std::move(cell.pending);
        size_t vertexBytes=mesh.vertices.size()*sizeof(mesh.vertices[0]);
        size_t indexBytes=mesh.indices.size()*sizeof(mesh.indices[0]);
        if(!mesh.indices.empty() && upload(&cell.buffer,vertexBytes+indexBytes)){
            D3D12_RANGE read{0,0};void *mapped=nullptr;
            if(SUCCEEDED(cell.buffer->Map(0,&read,&mapped))){
                std::memcpy(mapped,mesh.vertices.data(),vertexBytes);
                std::memcpy(static_cast<unsigned char*>(mapped)+vertexBytes,mesh.indices.data(),indexBytes);
                cell.buffer->Unmap(0,nullptr);cell.range={0,unsigned(mesh.vertices.size()),unsigned(mesh.indices.size())};
            }else drop(cell.buffer);
        }
        logf("VR practice: %s controller, %s model (%u triangles)",hand?"right":"left",
             cell.buffer?"installed driver":"generic",cell.range.indices/3);
    }
    return cell.buffer?&cell:nullptr;
}
