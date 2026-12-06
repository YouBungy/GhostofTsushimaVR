// Exercise the actual host input transport with a fake OpenXR function table.
// No loader, runtime, headset, window, GPU or game is started.
#include <windows.h>
#include <openxr/openxr.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "../mod/src/gotvr_shared.h"
using u32 = uint32_t;
using u64 = uint64_t;
static wchar_t g_dir[MAX_PATH]=L".";
static GvShared shared{};
static GvShared *S = &shared;
static XrInstance inst{};
static XrSession sess{};
static XrSpace local{};
static PFN_xrGetInstanceProcAddr gipa{};
static PFN_xrLocateSpace xrLocateSpace_{};
static void logf(const char *, ...) {}
static bool ok(XrResult r, const char *) { return XR_SUCCEEDED(r); }
#include "../mod/src/xrinput.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
template<class T> static T handle(uintptr_t n) { return reinterpret_cast<T>(n); }
static constexpr XrSpaceLocationFlags valid = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
static constexpr XrSpaceLocationFlags tracked = XR_SPACE_LOCATION_POSITION_TRACKED_BIT | XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
struct PoseReply {
    XrResult stateResult = XR_SUCCESS, locateResult = XR_SUCCESS;
    XrBool32 active = XR_TRUE;
    XrSpaceLocationFlags flags = valid | tracked;
    XrPosef value{};
    unsigned queries = 0, locates = 0;
};
static PoseReply reply[2][2];
static unsigned syncs = 0, calls = 0, commits = 0;
static bool synchronized = false;
static XrResult syncResult = XR_SUCCESS;
static XrTime target = 1000000000;
static int hand(XrPath p) { CHECK(p == xin::handPath[0] || p == xin::handPath[1]); return p == xin::handPath[1]; }
static int poseKind(XrAction a) { CHECK(a == xin::act[xin::A_GRIP] || a == xin::act[xin::A_AIM]); return a == xin::act[xin::A_AIM]; }
static XrResult XRAPI_CALL syncActions(XrSession, const XrActionsSyncInfo *s) {
    CHECK(!synchronized); CHECK(s->countActiveActionSets == 1); CHECK(s->activeActionSets[0].actionSet == xin::set);
    CHECK(s->activeActionSets[0].subactionPath == XR_NULL_PATH);
    ++syncs; synchronized = XR_SUCCEEDED(syncResult) && syncResult != XR_SESSION_NOT_FOCUSED;
    return syncResult;
}
static XrResult XRAPI_CALL booleanState(XrSession, const XrActionStateGetInfo *g, XrActionStateBoolean *s) {
    CHECK(synchronized); hand(g->subactionPath); s->isActive = XR_TRUE; s->currentState = g->action == xin::act[xin::A_PRIMARY]; return XR_SUCCESS;
}
static XrResult XRAPI_CALL floatState(XrSession, const XrActionStateGetInfo *g, XrActionStateFloat *s) {
    CHECK(synchronized); hand(g->subactionPath); s->isActive = g->action != xin::act[xin::A_SQZFORCE];
    s->currentState = g->action == xin::act[xin::A_TRIGGER] ? .25f : .75f; return XR_SUCCESS;
}
static XrResult XRAPI_CALL vectorState(XrSession, const XrActionStateGetInfo *g, XrActionStateVector2f *s) {
    CHECK(synchronized); hand(g->subactionPath); s->isActive = XR_TRUE; s->currentState = {.2f, -.4f}; return XR_SUCCESS;
}
static XrResult XRAPI_CALL poseState(XrSession, const XrActionStateGetInfo *g, XrActionStatePose *s) {
    CHECK(synchronized); CHECK(s->type == XR_TYPE_ACTION_STATE_POSE);
    auto &r = reply[hand(g->subactionPath)][poseKind(g->action)]; ++r.queries;
    s->isActive = r.active; return r.stateResult;
}
static XrResult XRAPI_CALL locate(XrSpace sp, XrSpace base, XrTime time, XrSpaceLocation *s) {
    CHECK(synchronized); CHECK(base == local); CHECK(time == target);
    for (int h = 0; h < 2; ++h) for (int k = 0; k < 2; ++k) if (sp == (k ? xin::aimSp[h] : xin::gripSp[h])) {
        auto &r = reply[h][k]; ++r.locates;
        // A runtime is allowed to return this valid pose even when the action is inactive.
        s->pose = r.value; s->locationFlags = r.flags; return r.locateResult;
    }
    CHECK(false); return XR_ERROR_HANDLE_INVALID;
}
static void run(bool focused = true) {
    synchronized = false;
    for (auto &hands : reply) for (auto &r : hands) r.queries = r.locates = 0;
    unsigned before = commits;
    xin::frame(target, focused, [&](auto publish) { ++commits; CHECK((S->inSeq & 1) == 0); publish(); CHECK((S->inSeq & 1) == 0); });
    CHECK(commits == before + 1); ++calls; target += 11111111;
}
static GvPose expectedPose(int h, int k) {
    const auto &p = reply[h][k].value;
    return {{p.orientation.x,p.orientation.y,p.orientation.z,p.orientation.w},{p.position.x,p.position.y,p.position.z}};
}
static void fullHand(int h) {
    GvHand expected{}; expected.grip = expectedPose(h, 0); expected.aim = expectedPose(h, 1);
    expected.poseValid = 31; expected.stick[0] = .2f; expected.stick[1] = -.4f;
    expected.trigger = .25f; expected.squeeze = .75f; expected.buttons = GV_BTN_PRIMARY | GV_BTN_GRIP;
    CHECK(std::memcmp(&S->hand[h], &expected, sizeof expected) == 0);
}
static void absent(int h, int k) {
    const GvPose zero{};
    CHECK(!(S->hand[h].poseValid & ((1u << k) | (4u << k))));
    CHECK(std::memcmp(k ? &S->hand[h].aim : &S->hand[h].grip, &zero, sizeof zero) == 0);
}
static void allNeutral() {
    const GvHand zero{};
    CHECK(!S->inActive && !S->handStill);
    for (auto &h : S->hand) CHECK(std::memcmp(&h, &zero, sizeof zero) == 0);
    for (auto &hands : reply) for (auto &r : hands) CHECK(!r.queries && !r.locates);
}
int main() {
    local = handle<XrSpace>(99); xin::set = handle<XrActionSet>(1);
    for (int a = 0; a < xin::A_N; ++a) xin::act[a] = handle<XrAction>(100 + a);
    for (int h = 0; h < 2; ++h) {
        xin::handPath[h] = 10 + h; xin::gripSp[h] = handle<XrSpace>(20 + h * 2); xin::aimSp[h] = handle<XrSpace>(21 + h * 2);
        for (int k = 0; k < 2; ++k) reply[h][k].value = {{.1f,.2f,.3f,.92736185f},{.1f + h,.8f + k,-.4f}};
    }
    xin::ready = true; xin::profDirty = false;
    xin::sSync = syncActions; xin::sBool = booleanState; xin::sFloat = floatState; xin::sVec2 = vectorState;
    xin::sPose = poseState; xrLocateSpace_ = locate;
    run(); fullHand(0); fullHand(1);
    for (auto &hands : reply) for (auto &r : hands) CHECK(r.queries == 1 && r.locates == 1);
    CHECK(S->inActive && S->inTime == target - 11111111);

    // Independent left/right and grip/aim inactivity, including valid+tracked stale spaces.
    for (int h = 0; h < 2; ++h) for (int k = 0; k < 2; ++k) {
        auto &r = reply[h][k]; r.active = XR_FALSE; run(); absent(h, k); fullHand(1 - h);
        CHECK(r.queries == 1 && r.locates == 0);
        CHECK(S->hand[h].poseValid & (1u << (1 - k))); // other pose on this controller is unchanged
        CHECK(S->hand[h].buttons == (GV_BTN_PRIMARY | GV_BTN_GRIP));
        r.active = XR_TRUE; run(); fullHand(0); fullHand(1);
    }
    // Failed query must not trust a runtime-written true isActive or leak the previous pose.
    reply[0][0].stateResult = XR_ERROR_RUNTIME_FAILURE; run(); absent(0, 0); fullHand(1);
    CHECK(reply[0][0].queries == 1 && !reply[0][0].locates); reply[0][0].stateResult = XR_SUCCESS;
    reply[1][1].locateResult = XR_ERROR_RUNTIME_FAILURE; run(); absent(1, 1); fullHand(0); reply[1][1].locateResult = XR_SUCCESS;
    reply[0][1].flags = XR_SPACE_LOCATION_ORIENTATION_VALID_BIT; run(); absent(0, 1); reply[0][1].flags = valid | tracked;
    // Valid inferred poses remain publishable, but do not falsely acquire tracked bits.
    reply[1][0].flags = valid; run(); CHECK((S->hand[1].poseValid & 5) == 1);
    const GvPose inferred = expectedPose(1, 0); CHECK(std::memcmp(&S->hand[1].grip, &inferred, sizeof inferred) == 0);
    reply[1][0].flags = valid | tracked;

    // Losing activity resets stillness immediately; reconnect needs a fresh settling history.
    for (int i = 0; i < 7; ++i) run(); CHECK(S->handStill);
    reply[0][0].active = XR_FALSE; run(); CHECK(!S->handStill && !xin::stillness.count);
    reply[0][0].active = XR_TRUE; run(); CHECK(!S->handStill); fullHand(0); fullHand(1);

    unsigned before = syncs; run(false); allNeutral(); CHECK(syncs == before);
    run(false); allNeutral(); CHECK(syncs == before); run(); fullHand(0); fullHand(1);
    syncResult = XR_SESSION_NOT_FOCUSED; run(); allNeutral();
    syncResult = XR_ERROR_RUNTIME_FAILURE; run(); allNeutral();
    syncResult = XR_SUCCESS; run(); fullHand(0); fullHand(1);
    std::printf("xrinput actual frame: %u cases PASS (active bytes preserved, inactive/query/locate/focus gates, per-hand grip/aim, recovery, stillness)\n", calls);
}
