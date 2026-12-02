#include "app.h"

#include <iomanip>
#include <mutex>
#include <sstream>
#include <thread>

namespace pomodorolockcpp {
namespace {

std::mutex& CacheMutex() {
    static std::mutex* mutex = new std::mutex();
    return *mutex;
}
std::wstring& Cache() {
    static std::wstring* cache = new std::wstring();
    return *cache;
}
std::wstring& CacheMode() {
    static std::wstring* mode = new std::wstring();
    return *mode;
}

std::wstring Mb(double megabytes) {
    std::wostringstream out;
    out << std::fixed << std::setprecision(1) << megabytes;
    return out.str();
}

std::wstring ModeJson(const std::wstring& mode, const std::wstring& name,
                      bool available, double gpuUsed, double gpuTotal,
                      double igpuUsed, const std::wstring& gpuName) {
    std::wstring json = L"{\"mode\":" + JsLiteral(mode) + L",\"available\":" +
                        std::wstring(BoolLiteral(available)) + L",\"name\":" +
                        JsLiteral(name) + L",\"gpuName\":" + JsLiteral(gpuName) +
                        L",\"gpuUsedMb\":" + Mb(gpuUsed) +
                        L",\"gpuTotalMb\":" + Mb(gpuTotal) +
                        L",\"igpuUsedMb\":";
    json += igpuUsed < 0 ? L"null" : Mb(igpuUsed);
    return json + L"}";
}

std::wstring QueryGpuInfoJson() {
    const std::wstring mode = EffectiveYoloDevice();
    const std::wstring gpuName = g_settings.gpuName;
    if (mode == L"cpu") {
        return ModeJson(mode, L"CPU (WASM)", false, 0, 0, 0, gpuName);
    }
    if (mode == L"cpu-lerp-ema") {
        return ModeJson(mode, L"CPU (Lerp EMA / WASM)", false, 0, 0, 0, gpuName);
    }
    if (mode == L"igpu") {
        return ModeJson(mode, L"Integrated GPU (iGPU)", true, 0, 0, -1, gpuName);
    }

    // Dedicated GPU numbers come from nvidia-smi only; generic GPU counters
    // are deliberately not mixed into this report.
    const NvidiaSmiResult smi = QueryNvidiaSmi();
    if (!smi.available) {
        return ModeJson(mode, L"GPU unavailable", false, 0, 0, 0, gpuName);
    }
    const std::wstring label = gpuName.empty() ? smi.name : gpuName;
    return ModeJson(mode, label, true, smi.usedMb, smi.totalMb, 0, gpuName);
}

void RefreshGpuInfo() {
    const std::wstring json = QueryGpuInfoJson();
    const std::wstring mode = EffectiveYoloDevice();
    std::lock_guard<std::mutex> lock(CacheMutex());
    Cache() = json;
    CacheMode() = mode;
}

}  // namespace

void StartGpuInfoMonitor() {
    std::thread([] {
        for (;;) {
            RefreshGpuInfo();
            Sleep(kGpuRefreshIntervalMs);
        }
    }).detach();
}

std::wstring GetGpuInfoJson() {
    const std::wstring mode = EffectiveYoloDevice();
    {
        std::lock_guard<std::mutex> lock(CacheMutex());
        if (CacheMode() == mode && !Cache().empty()) return Cache();
    }
    RefreshGpuInfo();
    std::lock_guard<std::mutex> lock(CacheMutex());
    return Cache();
}

}  // namespace pomodorolockcpp
