#include <windows.h>
#include <cstdio>
#include <cstdarg>
#include <limits>
static void logf(const char *, ...) {}
#include "../mod/src/render_bridge.h"
static int failures, requests, publications;
static OFXR_ControlSnapshotV2 state;
static OFXR_DlssGuidePublicationV2 publication;
static void check(bool ok, const char *name) { if (!ok) { ++failures; printf("FAIL: %s\n", name); } }
static int controlGet(OFXR_ControlSnapshotV2 *p) noexcept { *p = state; return 1; }
static int controlSet(const OFXR_ControlSettingsV2 *p) noexcept { state.desired = *p; ++requests; return 1; }
static int guide(const OFXR_DlssGuidePublicationV2 *p) noexcept { publication = *p; ++publications; return 1; }
int main() {
    using namespace render_bridge;
    getControl = controlGet; setControl = controlSet; publish = guide; requested = true; cfg.frameGen = 2;
    control(false, false, true, false); check(!state.desired.enabled, "startup FG disabled");
    control(true, false, false, true); check(active && state.desired.enabled && state.desired.frame_generation == 2 && state.desired.motion_vectors == 1, "native DLSSG enabled");
    int n = requests; control(true, false, false, true); check(requests == n, "unchanged control has no new request");
    // OFXR forces backend 0 with DLSS frame generation in its own settings code; a provider request must ask for the same
    check(state.desired.backend == 0, "DLSS generation is requested with backend 0");
    state.desired.backend = 2; n = requests; control(true, false, false, true); check(requests == n + 1 && state.desired.backend == 0, "a profile backend of 2 is corrected to 0");
    cfg.ofxrBackend = -1; state.desired.backend = 2; n = requests; control(true, false, false, true); check(requests == n && state.desired.backend == 2, "ofxr_dlssg_backend=-1 leaves the profile backend");
    cfg.ofxrBackend = 0; control(true, false, false, true); check(state.desired.backend == 0, "back to backend 0");
    auto send = [](int eye, unsigned frame, unsigned depth, unsigned motion, float ms = 16) {
        guides(eye, (ID3D12Resource*)1, (ID3D12Resource*)2, (ID3D12Resource*)3,
               (ID3D12CommandQueue*)4, (ID3D12GraphicsCommandList*)5, 2816, 2816,
               frame, depth, motion, 1877, 1877, 1877, 1877, .1f, ms);
    };
    send(0, 100, 98, 100); send(0, 100, 100, 98); send(0, 100, 100, 100, 0);
    check(publications == 0, "reject mismatched or untimed guides");
    send(0, 100, 100, 100); check(publications == 1 && publication.reset && publication.depth_inverted && publication.depth_infinite && publication.scale_x == -1877, "first left guides reset and units");
    check(std::isfinite(publication.camera_far) && publication.camera_far > publication.camera_near, "OFXR native validation requires finite far greater than near even with infinite depth");
    send(0, 100, 100, 100); check(publications == 1, "repeat image not republished");
    send(1, 100, 100, 100); check(publications == 2 && publication.reset && publication.stream == 0x475456520002ull, "independent right history");
    send(0, 102, 102, 102); check(!publication.reset, "continuous pair keeps history");
    send(0, 108, 108, 108); check(publication.reset, "skipped pairs reset history");
    control(true, true, false, true); n = publications; send(0, 110, 110, 110);
    check(!active && !state.desired.enabled && publications == n, "AFW disables generator and guide publication");
    control(false, false, false, true); check(!active, "AER disabled");
    control(true, false, true, true); check(!active, "flat menu disabled");
    control(true, false, false, false); check(!active, "stale pair disabled");
    cfg.frameGen = 1; control(true, false, false, true);
    check(active && state.desired.frame_generation == 0 && state.desired.motion_vectors == 0, "optical comparison mode");
    n = publications; send(0, 112, 112, 112); check(publications == n, "optical mode does not publish DLSS guides");
    // optical frame generation: the backend follows the multiplier OFXR's profile holds - FidelityFX (0) at 2x, the NVIDIA route that can do 3x (3) at 3x
    check(state.desired.backend == 0, "optical 2x is requested with backend 0");
    cfg.ofxrTriple = true; n = requests; control(true, false, false, true); check(requests == n + 1 && state.desired.backend == 3, "optical 3x is requested with backend 3");
    n = requests; control(true, false, false, true); check(requests == n, "no second request while nothing changes");
    cfg.ofxrOptical3xBackend = -1; state.desired.backend = 1; n = requests; control(true, false, false, true); check(requests == n && state.desired.backend == 1, "ofxr_optical_3x_backend=-1 leaves the profile backend");
    cfg.ofxrOptical3xBackend = 3; cfg.ofxrTriple = false; control(true, false, false, true); check(state.desired.backend == 0, "back at 2x: backend 0 again");
    cfg.frameGen = 2; cfg.ofxrTriple = true; state.desired.backend = 3; control(true, false, false, true); check(state.desired.backend == 0, "DLSS generation keeps backend 0 whatever the multiplier"); cfg.frameGen = 1; cfg.ofxrTriple = false; control(true, false, false, true);
    const float a[4] = {-.8f,.6f,.7f,-.65f}, b[4] = {-.6f,.9f,.6f,-.7f};
    const float f = render_policy::coverageFov(.9f, a, b, 1, 5);
    check(f > 1.97f && f < 1.98f, "shadow coverage includes outer right eye plus margin");
    check(render_policy::coverageFov(2.5f, a, b, 1, 5) == 2.5f, "never shrink original coverage");
    check(render_policy::coverageFov(.9f, a, b, 0, 5) == .9f, "invalid aspect leaves camera unchanged");
    float bad[4] = {NAN,.6f,.7f,-.7f};
    check(render_policy::coverageFov(.9f, bad, b, 1, 5) == .9f, "invalid headset FOV leaves camera unchanged");
    check(render_policy::flatFallback(false, false, false, false, false), "startup without camera publishes flat image");
    check(render_policy::flatFallback(true, false, false, false, false), "empty matching startup packet also publishes flat image");
    check(render_policy::flatFallback(false, true, false, true, true), "loading context publishes flat image");
    check(!render_policy::flatFallback(false, true, false, true, false), "gameplay mismatch cannot fabricate stereo");
    float h = .5f, v = .5f; render_policy::coverageTangents(h, v, a, b, 5);
    check(h > 1.51f && v > 1.0f, "culling tangents cover outer headset angles");
    check(render_policy::nativePace(true,true,true,false,false), "native FG takes pacing ownership");
    check(!render_policy::nativePace(false,true,true,false,false), "no bridge leaves game pacing unchanged");
    check(!render_policy::nativePace(true,false,true,false,false), "dead host cannot hold game pacing");
    check(!render_policy::nativePace(true,true,false,false,false), "non-native mode not paced by FG");
    check(!render_policy::nativePace(true,true,true,true,false), "AFW keeps its own pacer");
    check(!render_policy::nativePace(true,true,true,false,true), "menu cannot wait on native FG");
    check(render_policy::nativeConsumedTicket(42,44,true)==44,"camera's newer host packet is consumed by this tick");
    check(render_policy::nativeConsumedTicket(44,42,true)==44,"reused tracking cannot move consumed packet backwards");
    check(render_policy::nativeConsumedTicket(42,43,true)==42,"incomplete packet cannot advance pacing");
    check(render_policy::nativeConsumedTicket(42,44,false)==42,"non-native modes keep their pacer");
    check(render_policy::nativeConsumedTicket(0xfffffffeu,0,true)==0,"host sequence wrap still advances");
    const auto pairId=[](uint32_t epoch,uint32_t frame){return uint64_t(epoch)<<32|frame;};
    check(!render_policy::nativeBacklogFull(pairId(2,100),0),"unprimed bridge cannot block producer");
    check(!render_policy::nativeBacklogFull(pairId(2,100),pairId(1,96)),"old epoch acknowledgment cannot block new scene");
    check(!render_policy::nativeBacklogFull(pairId(2,100),pairId(2,100)),"consumed pair leaves queue empty");
    check(!render_policy::nativeBacklogFull(pairId(2,102),pairId(2,100)),"one queued pair permits another render");
    check(render_policy::nativeBacklogFull(pairId(2,104),pairId(2,100)),"two queued pairs prevent overwriting next history");
    check(!render_policy::nativeBacklogFull(pairId(2,98),pairId(2,100)),"newer acknowledgment cannot create false backlog");
    check(render_policy::nativeBacklogFull(pairId(2,2),pairId(2,0xfffffffe)),"queue bound survives frame wrap");
    check(!render_policy::nativeBacklogFull(pairId(2,0),pairId(2,0xfffffffe)),"single pending wrapped pair stays eligible");
    check(!render_policy::retireGuides(true,true,true,false,false), "no acquired eye preserves valid history");
    check(!render_policy::retireGuides(true,true,false,false,false), "no replacement color preserves last history even if candidate has missing guides");
    check(render_policy::retireGuides(true,true,true,true,false), "partial left replacement retires history");
    check(render_policy::retireGuides(true,true,true,false,true), "partial right replacement retires history");
    check(render_policy::retireGuides(true,true,false,true,true), "new unguided color retires history");
    check(render_policy::retireGuides(true,false,true,false,false), "stalled producer still retires history");
    check(render_policy::retireGuides(false,true,true,false,false), "leaving native gameplay retires history");
    check(!render_policy::retireGuides(true,true,true,true,true), "complete guided stereo preserves history");
    check(render_policy::repeatNativeFg(true,true,true,true,true,true,true,true), "unchanged guided pair reuses released images");
    for (int missing=0;missing<8;++missing) {
        bool guards[8]={true,true,true,true,true,true,true,true};guards[missing]=false;
        check(!render_policy::repeatNativeFg(guards[0],guards[1],guards[2],guards[3],guards[4],guards[5],guards[6],guards[7]),
              "new, stale, unprimed or partial pair must not reuse released images");
    }
    printf("render bridge: %d failures\n", failures); return failures ? 1 : 0;
}
