#include "app.h"

namespace pomodorolockcpp {
namespace {

bool TestAvailabilityOverride(const wchar_t* name, bool& value) {
    if (!IsTestModeEnabled()) return false;
    const std::wstring text = LowerWide(GetEnvironmentValue(name));
    for (std::size_t i = 0; i < kEnvFalseValueCount; ++i) {
        if (text == kEnvFalseValues[i]) {
            value = false;
            return true;
        }
    }
    for (std::size_t i = 0; i < kEnvTrueValueCount; ++i) {
        if (text == kEnvTrueValues[i]) {
            value = true;
            return true;
        }
    }
    return false;
}

std::wstring ProcessorName() {
    HKEY key = nullptr;
    const LSTATUS opened = RegOpenKeyExW(
        HKEY_LOCAL_MACHINE, kProcessorRegistryKey, 0, KEY_READ, &key);
    if (opened != ERROR_SUCCESS) return L"";

    wchar_t name[kProcessorNameBufferChars]{};
    DWORD size = sizeof(name);
    const LSTATUS queried = RegQueryValueExW(
        key, kProcessorNameValue, nullptr, nullptr,
        reinterpret_cast<BYTE*>(name), &size);
    RegCloseKey(key);
    if (queried != ERROR_SUCCESS) return L"";

    name[255] = L'\0';
    return Trim(LowerWide(std::wstring(name)));
}

bool MatchesIgpuCpu(const std::wstring& cpuName) {
    for (const std::wstring& keyword : IgpuCpuKeywords()) {
        if (cpuName.find(keyword) != std::wstring::npos) return true;
    }
    return false;
}

int& IgpuCache() { static int value = -1; return value; }
int& GpuCache() { static int value = -1; return value; }

}  // namespace

void SetGpuAvailability(bool available) { GpuCache() = available ? 1 : 0; }

bool IsIGPU() {
    bool overrideValue = true;
    if (TestAvailabilityOverride(kTestIgpuAvailableEnv, overrideValue)) {
        return overrideValue;
    }
    int& cached = IgpuCache();
    if (cached >= 0) return cached == 1;
    if (IsTestModeEnabled()) {
        cached = 1;  // Tests default to all options unless they force a probe result.
    } else {
        cached = MatchesIgpuCpu(ProcessorName()) ? 1 : 0;
    }
    return cached == 1;
}

bool IsGPU() {
    bool overrideValue = true;
    if (TestAvailabilityOverride(kTestGpuAvailableEnv, overrideValue)) {
        return overrideValue;
    }
    int& cached = GpuCache();
    if (cached >= 0) return cached == 1;
    if (IsTestModeEnabled()) {
        cached = 1;  // Tests default to all options unless they force a probe result.
    } else {
        std::string output;
        DWORD exitCode = 1;
        RunHiddenCommand(L"cmd.exe /c nvidia-smi", output, exitCode);
        cached = exitCode == 0 && !output.empty() ? 1 : 0;
    }
    return cached == 1;
}

WorkoutDeviceCapabilities GetDeviceCapabilities() {
    return WorkoutDeviceCapabilities{IsIGPU(), IsGPU()};
}

std::wstring EffectiveYoloDevice() {
    return NormalizeYoloDeviceForCapabilities(g_settings.yoloDevice,
                                              GetDeviceCapabilities());
}

}  // namespace pomodorolockcpp
