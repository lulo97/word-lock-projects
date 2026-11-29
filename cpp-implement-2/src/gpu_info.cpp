#include "app.h"

#include <iomanip>
#include <mutex>
#include <sstream>
#include <thread>

namespace wordlock {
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
                      bool available, double rtxUsed, double rtxTotal,
                      double igpuUsed) {
    std::wstring json = L"{\"mode\":" + JsLiteral(mode) + L",\"available\":" +
                        std::wstring(BoolLiteral(available)) + L",\"name\":" +
                        JsLiteral(name) + L",\"rtx4050UsedMb\":" + Mb(rtxUsed) +
                        L",\"rtx4050TotalMb\":" + Mb(rtxTotal) +
                        L",\"igpuUsedMb\":";
    json += igpuUsed < 0 ? L"null" : Mb(igpuUsed);
    return json + L"}";
}

std::wstring QueryGpuInfoJson() {
    const std::wstring mode = NormalizeYoloDevice(g_settings.yoloDevice);
    if (mode == L"cpu") {
        return ModeJson(mode, L"CPU (WASM)", false, 0, 0, 0);
    }
    if (mode == L"igpu") {
        return ModeJson(mode, L"Integrated GPU (iGPU)", true, 0, 0, -1);
    }

    // RTX 4050 numbers come from nvidia-smi only; generic GPU counters are
    // deliberately not mixed into this report.
    const NvidiaSmiResult smi = QueryNvidiaSmi();
    if (!smi.available) {
        return ModeJson(mode, L"RTX 4050 unavailable", false, 0, 0, 0);
    }
    return ModeJson(mode, smi.name, true, smi.usedMb, smi.totalMb, 0);
}

void RefreshGpuInfo() {
    const std::wstring json = QueryGpuInfoJson();
    const std::wstring mode = NormalizeYoloDevice(g_settings.yoloDevice);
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
    const std::wstring mode = NormalizeYoloDevice(g_settings.yoloDevice);
    {
        std::lock_guard<std::mutex> lock(CacheMutex());
        if (CacheMode() == mode && !Cache().empty()) return Cache();
    }
    RefreshGpuInfo();
    std::lock_guard<std::mutex> lock(CacheMutex());
    return Cache();
}

}  // namespace wordlock
