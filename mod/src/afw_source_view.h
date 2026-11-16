#pragma once
// A native texture keeps its camera even after its display record describes a
// reconstructed view. Pose and projection must come from the same record.
namespace afw_source_view {
template <class Camera, class Record>
inline void set(Camera &camera, const Record &record, bool imageOwn) {
    camera.pose = imageOwn ? record.imgPose : record.pose;
    const auto *fov = imageOwn ? record.imgFov : record.fov;
    for (int i = 0; i < 4; ++i) camera.fov[i] = fov[i];
}
template<class Record> inline void restoreNative(Record& r) {
    set(r,r,true);r.frame=r.imgFrame;r.flags=r.imgFlags;
}
}
