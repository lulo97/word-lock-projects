#include "app.h"
#include <pdh.h>
#include <pdhmsg.h>
#include <tlhelp32.h>
#include <cstdio>
#include <map>
#include <set>
#include <vector>

namespace wordlock {
namespace {

std::set<DWORD> DescendantPids(DWORD root) {
    std::map<DWORD, DWORD> parent;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return {root};
    PROCESSENTRY32W process{sizeof(process)};
    if (Process32FirstW(snapshot, &process)) {
        do {
            parent[process.th32ProcessID] = process.th32ParentProcessID;
        } while (Process32NextW(snapshot, &process));
    }
    CloseHandle(snapshot);

    std::set<DWORD> result{root};
    for (bool grew = true; grew;) {
        grew = false;
        for (const auto& entry : parent) {
            if (!result.count(entry.first) && result.count(entry.second)) {
                result.insert(entry.first);
                grew = true;
            }
        }
    }
    return result;
}

struct VramCounterState {
    PDH_HQUERY query = nullptr;
    PDH_HCOUNTER counter = nullptr;
};

VramCounterState& VramState() {
    static VramCounterState* state = new VramCounterState();
    return *state;
}

bool EnsureVramCounter() {
    auto& state = VramState();
    if (state.query != nullptr) return true;
    if (PdhOpenQueryW(nullptr, 0, &state.query) != ERROR_SUCCESS) return false;
    const PDH_STATUS added = PdhAddEnglishCounterW(
        state.query, L"\\GPU Process Memory(*)\\Dedicated Usage", 0, &state.counter);
    if (added != ERROR_SUCCESS) {
        PdhCloseQuery(state.query);
        state.query = nullptr;
        return false;
    }
    return true;
}

}  // namespace

double QueryProcessTreeVramMb() {
    if (!EnsureVramCounter()) return -1;
    auto& state = VramState();
    if (PdhCollectQueryData(state.query) != ERROR_SUCCESS) return -1;

    DWORD size = 0;
    DWORD count = 0;
    PDH_STATUS status = PdhGetFormattedCounterArrayW(
        state.counter, PDH_FMT_LARGE, &size, &count, nullptr);
    if (status != PDH_MORE_DATA && status != ERROR_SUCCESS) return -1;
    if (size == 0) return 0;

    std::vector<BYTE> buffer(size);
    auto* items = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buffer.data());
    status = PdhGetFormattedCounterArrayW(state.counter, PDH_FMT_LARGE,
                                          &size, &count, items);
    if (status != ERROR_SUCCESS) return -1;

    const std::set<DWORD> pids = DescendantPids(GetCurrentProcessId());
    double total = 0;
    for (DWORD i = 0; i < count; ++i) {
        DWORD pid = 0;
        // Instance names look like "pid_1234_luid_0x..._phys_0".
        if (swscanf_s(items[i].szName, L"pid_%lu", &pid) == 1 && pids.count(pid)) {
            total += static_cast<double>(items[i].FmtValue.largeValue);
        }
    }
    return total / (1024.0 * 1024.0);
}

}  // namespace wordlock
