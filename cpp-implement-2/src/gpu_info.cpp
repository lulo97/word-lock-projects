#include "app.h"
#include <dxgi.h>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <thread>

namespace wordlock {
namespace {

std::mutex& CacheMutex() {
    static std::mutex* mutex = new std::mutex(); return *mutex;
}
std::wstring& Cache() {
    static std::wstring* cache = new std::wstring(L"{\"available\":false}"); return *cache;
}
std::wstring Mb(double megabytes) {
    std::wostringstream out;
    out << std::fixed << std::setprecision(1) << megabytes;
    return out.str();
}

bool QueryAdapter(std::wstring& name, UINT64& total) {
    ComPtr<IDXGIFactory1> factory;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return false;
    DXGI_ADAPTER_DESC1 desc{};
    bool found = false;
    for (UINT index = 0;; ++index) {
        ComPtr<IDXGIAdapter1> adapter;
        if (factory->EnumAdapters1(index, &adapter) == DXGI_ERROR_NOT_FOUND) break;
        if (!adapter) continue;
        DXGI_ADAPTER_DESC1 current{};
        if (FAILED(adapter->GetDesc1(&current))) continue;
        if (current.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;
        if (!found || current.DedicatedVideoMemory > desc.DedicatedVideoMemory) {
            desc = current;
            found = true;
        }
    }
    if (!found) return false;
    name = desc.Description;
    total = desc.DedicatedVideoMemory;
    return true;
}

std::wstring QueryGpuInfoJson() {
    std::wstring name;
    UINT64 total = 0;
    if (!QueryAdapter(name, total)) return L"{\"available\":false}";
    const double usedMb = QueryProcessTreeVramMb();
    std::wstring json = L"{\"available\":true,\"name\":" + JsLiteral(name) +
                        L",\"totalMb\":" + Mb(total / kBytesPerMb) +
                        L",\"usedMb\":";
    json += usedMb >= 0 ? Mb(usedMb) : L"null";
    return json + L"}";
}

void RefreshGpuInfo() {
    std::wstring json = QueryGpuInfoJson();
    std::lock_guard<std::mutex> lock(CacheMutex());
    Cache() = std::move(json);
}

}  // namespace

void StartGpuInfoMonitor() {
    std::thread([] {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        for (;;) {
            RefreshGpuInfo();
            Sleep(kGpuRefreshIntervalMs);
        }
    }).detach();
}

std::wstring GetGpuInfoJson() {
    std::lock_guard<std::mutex> lock(CacheMutex());
    return Cache();
}

}  // namespace wordlock
