// Both supported executables build a D3D12 RTV description on the stack, then
// resolve a separate resource wrapper. Intercept only the target selection immediately before those two COM calls.
#include "native_rtv_create.h"

extern "C" {
    void *gotvrRtvBindReturn = nullptr;
    void *gotvrRtvClearReturn = nullptr;
    void gotvrRtvBindSite();
    void gotvrRtvClearSite();
}

extern "C" void gotvrCreateGameRtv(ID3D12Device *device, ID3D12Resource *texture,
                                    const D3D12_RENDER_TARGET_VIEW_DESC *view,
                                    D3D12_CPU_DESCRIPTOR_HANDLE dst) {
    native_rtv::create(device, texture, view, dst,
        [](const D3D12_RESOURCE_DESC &backing, const D3D12_RENDER_TARGET_VIEW_DESC &original, DXGI_FORMAT corrected) {
            static std::atomic<unsigned> logged{0};
            if (logged.load(std::memory_order_relaxed) < 8 && logged.fetch_add(1, std::memory_order_relaxed) < 8)
                logf("GPU RTV format corrected: requested=%u backing=%u used=%u dimension=%u size=%llux%u slices=%u",
                     (unsigned)original.Format, (unsigned)backing.Format, (unsigned)corrected,
                     (unsigned)original.ViewDimension, (unsigned long long)backing.Width,
                     backing.Height, (unsigned)backing.DepthOrArraySize);
        });
}

// Keep the actual native CALL and its return address in the game. Redirect only
// its method pointer, replaying the argument setup covered by the detour. This
// preserves both ordinary x64 unwinding and the hardware shadow stack.
struct GotvrRtvMethods {
    void *unused[20];
    decltype(&gotvrCreateGameRtv) create;
};
static_assert(offsetof(GotvrRtvMethods, create) == 0xa0);
extern "C" const GotvrRtvMethods gotvrRtvMethods = {{}, &gotvrCreateGameRtv};
__asm__(".text\n"
        ".globl gotvrRtvBindSite\n"
        "gotvrRtvBindSite:\n"
        "leaq gotvrRtvMethods(%rip), %rax\n"
        "leaq 0x30(%rsp), %r8\n"
        "jmpq *gotvrRtvBindReturn(%rip)\n"
        ".globl gotvrRtvClearSite\n"
        "gotvrRtvClearSite:\n"
        "leaq gotvrRtvMethods(%rip), %rax\n"
        "movq %rbx, %r9\n"
        "jmpq *gotvrRtvClearReturn(%rip)\n");

namespace native_rtv_sites {
// Native display initialization and resize converge here. The function has
// one exit, no return-value consumer, and three arguments on both images.
// Forward RAX as well. Never keep a wrapper or texture across the native call.
using BuildDisplay = uintptr_t (*)(u8 *, u32, u32);
static BuildDisplay originalBuildDisplay = nullptr;

static uintptr_t buildDisplay(u8 *display, u32 width, u32 height) {
    const uintptr_t result = originalBuildDisplay(display, width, height);
    if (display != g_base + (game_layout::updated ? 0x1cf5160 : 0x1ce0450)) return result;
    u8 *record = *(u8 **)(display + 0x28);
    ID3D12Resource *resource = taa::nativeRec(record);
    if (!resource) return result;
    const auto desc = resource->GetDesc();
    if (*(u8 **)(display + 0x28) != record ||
        *(u32 *)(record + 0x44) != desc.Width || *(u32 *)(record + 0x48) != desc.Height)
        return result;
    auto &packed = *(u32 *)(display + 0x24);
    const unsigned before = packed;
    if (native_rtv::alignDisplayView(packed, *(u32 *)(display + 0x30), *(u32 *)(record + 0x40),
                                     *(u32 *)(display + 0x10), *(u32 *)(display + 0x14), desc))
        logf("GPU display view aligned: packed=%x -> %x backing=%u size=%llux%u",
             before, packed, unsigned(desc.Format), (unsigned long long)desc.Width, desc.Height);
    return result;
}

using BindColor = void (*)(u8 *, unsigned, u8 *);
static BindColor originalBindColor = nullptr;

static void bindColor(u8 *ctx, unsigned slot, u8 *target) {
    originalBindColor(ctx, slot, target);
    if (!target || slot != 0 || *(u8 **)(ctx + 0x2c8) != target) return;
    const auto offset = uintptr_t(target) - uintptr_t(g_base + RVA_SCHED);
    if (!native_rtv::presentationKeyCandidate(slot, offset, *(u32 *)(target + 0x14), ctx[0xc0])) return;
    // Resolve only after the native resource transition. Use this context's
    // key, never write shared targets or leave a cached pointer across resize.
    ID3D12Resource *resource = taa::nativeRec(*(u8 **)(target + 0x18));
    if (!resource) return;
    const auto desc = resource->GetDesc();
    if (native_rtv::alignPresentationKey(ctx[0xc0], ctx[0x171], desc)) {
        static std::atomic<unsigned> logged{0};
        if (logged.load(std::memory_order_relaxed) < 4 && logged.fetch_add(1, std::memory_order_relaxed) < 4)
            logf("GPU presentation pipeline corrected before lookup: requested=28 used=%u size=%llux%u",
                 unsigned(ctx[0xc0]), (unsigned long long)desc.Width, desc.Height);
    }
}

static bool install() {
    const u32 bind = game_layout::updated ? 0x4fe9f5 : 0x4febf5;
    const u32 clear = game_layout::updated ? 0x4fa792 : 0x4fa992;
    const Sig bindSig{"native color target bind", bind - 15,
        "49 8B 02 4C 8D 44 24 30 48 8B 52 08 49 8B CA FF 90 A0 00 00 00 FF C6 49 83 C6 08"};
    const Sig clearSig{"native color target clear", clear - 6,
        "48 8B 01 4C 8B CB FF 90 A0 00 00 00 0F 10 55 00 4C 8D 44 24 48"};
    if (!checkSig(bindSig) || !checkSig(clearSig)) return false;
    void *sites[2] = {g_base + bind - 15, g_base + clear - 6};
    void *handlers[2] = {(void *)gotvrRtvBindSite, (void *)gotvrRtvClearSite};
    gotvrRtvBindReturn = g_base + bind - 7;
    gotvrRtvClearReturn = g_base + clear;
    for (unsigned i = 0; i < 2; ++i) {
        const MH_STATUS made = MH_CreateHook(sites[i], handlers[i], nullptr);
        const MH_STATUS status = made == MH_OK ? MH_EnableHook(sites[i]) : made;
        if (status != MH_OK) {
            if (made == MH_OK) MH_RemoveHook(sites[i]);
            if (i) MH_RemoveHook(sites[0]);
            logf("GPU RTV compatibility: %s site unavailable (%s)", i ? "clear" : "bind", MH_StatusToString(status));
            return false;
        }
    }
    const u32 build = game_layout::updated ? 0x5057a0 : 0x5059a0;
    const Sig entry{"native display builder", build,
        "48 89 5C 24 10 48 89 6C 24 18 56 57 41 54 41 56 41 57 48 81 EC D0 00 00 00"};
    const Sig actual{"native display backing", build + 0xb3,
        "41 FF 50 50 48 8B 5F 28 45 33 E4 8B 8C 24 A8 00 00 00 89 4F 30 48 85 DB"};
    const Sig record{"native display record", build + 0x248,
        "89 4B 40 8B 84 24 98 00 00 00 89 43 44 8B 84 24 A0 00 00 00 89 43 48 48 63 43 38"};
    const Sig packed{"native display view", build + 0x2b2,
        "45 84 FF 44 89 64 24 20 B8 0A 00 00 00 C7 44 24 74 01 00 00 00 B9 08 00 00 00 0F 45 C1 "
        "48 8D 4F 10 88 44 24 20 8B 44 24 20 25 FF A0 B1 FF 0D 00 A0 B1 00 89 44 24 78"};
    if (checkSig(entry) && checkSig(actual) && checkSig(record) && checkSig(packed)) {
        const auto created = MH_CreateHook(g_base + build, (void *)buildDisplay, (void **)&originalBuildDisplay);
        const auto enabled = created == MH_OK ? MH_EnableHook(g_base + build) : created;
        if (created == MH_OK && enabled != MH_OK) MH_RemoveHook(g_base + build);
        logf("GPU display view builder: %s", MH_StatusToString(enabled));
    } else logf("GPU display view builder: unavailable (signature)");
    const u32 color = game_layout::updated ? 0x50e230 : 0x50e430;
    const Sig colorSig{"native color pipeline key", color,
        "40 53 48 83 EC 20 48 8B D9 8B CA 4D 85 C0 74 56 4C 89 84 CB C8 02 00 00 80 BB 71 01 00 00 00 "
        "4D 8B 48 18 41 8B 51 40 75 10 0F B6 84 19 C0 00 00 00 3B C2 75 04 32 C0 EB 02 B0 01 88 83 71 01 00 00"};
    const Sig keyWrite{"native color pipeline write", color + 0x47, "88 94 19 C0 00 00 00 49 8B D1"};
    if (checkSig(colorSig) && checkSig(keyWrite)) {
        const auto created = MH_CreateHook(g_base + color, (void *)bindColor, (void **)&originalBindColor);
        const auto enabled = created == MH_OK ? MH_EnableHook(g_base + color) : created;
        if (created == MH_OK && enabled != MH_OK) MH_RemoveHook(g_base + color);
        logf("GPU presentation pipeline key: %s", MH_StatusToString(enabled));
    } else logf("GPU presentation pipeline key: unavailable (signature)");
    return true;
}
} // namespace native_rtv_sites
