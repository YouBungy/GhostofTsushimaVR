#pragma once
#include <atomic>
#include <windows.h>

// Called from the OpenXR frame thread. One worker owns initialization until
// available() publishes it to the renderer at a frame boundary.
namespace host_pipeline_startup {
class Once {
public:
    using Prepare = bool (*)(unsigned format, bool prepareCheapPair);
    Once() = default;
    Once(const Once&) = delete;
    Once& operator=(const Once&) = delete;

    bool begin(unsigned format, bool prepareCheapPair, Prepare prepare) {
        if (attempted || !prepare) return false;
        attempted = true;
        work = prepare;
        target = format;
        cheap = prepareCheapPair;
        worker = CreateThread(nullptr, 0, run, this, 0, nullptr);
        return worker != nullptr;
    }
    bool available() {
        if (!worker) return true;
        if (!finished.load(std::memory_order_acquire)) return false;
        CloseHandle(worker);
        worker = nullptr;
        return true;
    }
    // The host owns the D3D device until its process exits. This is called
    // only at final teardown, after the frame loop, never on a display frame.
    void finishOnExit() {
        if (!worker) return;
        WaitForSingleObject(worker, 3000);
        CloseHandle(worker);
        worker = nullptr;
    }
private:
    static DWORD WINAPI run(void *context) {
        auto &job = *static_cast<Once*>(context);
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        const bool ok = job.work(job.target, job.cheap);
        job.finished.store(true, std::memory_order_release);
        return ok ? 0 : 1;
    }
    std::atomic<bool> finished{false};
    HANDLE worker = nullptr;
    Prepare work = nullptr;
    unsigned target = 0;
    bool cheap = false;
    bool attempted = false;
};
}
