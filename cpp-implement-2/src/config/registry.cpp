#include "config.h"

namespace pomodorolockcpp {

// Registry keys and values.
const wchar_t kStartupApprovedRunKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";
const wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const wchar_t kLegacyRunValue[] = L"PomodoroLock";
const wchar_t kRunValue[] = L"PomodoroLockCpp";

// Process identity and data location.
const wchar_t kSingleInstanceMutexName[] = L"Local\\PomodoroLockCppSingleInstance";
const wchar_t kChromeProcessName[] = L"chrome.exe";
const wchar_t kPortableExecutableEnv[] = L"PORTABLE_EXECUTABLE_FILE";
const wchar_t kUserProfileEnv[] = L"USERPROFILE";
const wchar_t kDataDirectoryName[] = L"pomodoro_lock_cpp\\";

// Hardware probe locations.
const wchar_t kProcessorRegistryKey[] =
    L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";
const wchar_t kProcessorNameValue[] = L"ProcessorNameString";

// Hardware probes can be forced in tests so UI options stay deterministic.
const wchar_t kTestIgpuAvailableEnv[] = L"POMODOROLOCKCPP_TEST_IGPU_AVAILABLE";
const wchar_t kTestGpuAvailableEnv[] = L"POMODOROLOCKCPP_TEST_GPU_AVAILABLE";
const wchar_t kTestGpuNameEnv[] = L"POMODOROLOCKCPP_TEST_GPU_NAME";

// Environment flag values and name helpers.
const wchar_t kEnvFlagEnabledValue[] = L"1";
const wchar_t kTestClassSuffix[] = L"Test";
const wchar_t kNameSeparator[] = L"_";

// Error messages.
const wchar_t kRegisterClassMainError[] = L"RegisterClassW failed.";
const wchar_t kRegisterClassCountDownError[] = L"RegisterClassW for CountDownWindow failed.";
const wchar_t kRegisterClassSettingError[] = L"RegisterClassW for SettingWindows failed.";
const wchar_t kRegisterClassIgnoreError[] = L"RegisterClassW for IgnoreWordsWindows failed.";
const wchar_t kRegisterClassTaskLogError[] = L"RegisterClassW for TaskLogWindows failed.";
const wchar_t kRegisterClassEnglishWordLogError[] = L"RegisterClassW for EnglishWordLogWindows failed.";
const wchar_t kCreateCountDownWindowError[] = L"CreateWindowExW for CountDownWindow failed.";
const wchar_t kWebViewEnvironmentErrorMessage[] = L"WebView2 environment initialization failed.";
const wchar_t kWebViewControllerErrorMessage[] = L"WebView2 controller initialization failed.";
std::wstring BrowserArgumentsForDevice(const std::wstring& device) {
    if (device == L"cpu") {
        return L"--disable-gpu --disable-gpu-compositing";
    }
    if (device == L"cpu-lerp-ema") {
        // Only inference runs on the CPU. Keep WebView compositing accelerated
        // so camera/video presentation stays smooth.
        return L"";
    }
    if (device == L"igpu") {
        return L"--use-angle=d3d11 --force_low_power_gpu --ignore-gpu-blocklist";
    }
    return L"--use-angle=d3d11 --use-adapter=nvidia --gpu-vendor-id=0x10de "
           L"--force_high_performance_gpu --ignore-gpu-blocklist";
}
const wchar_t kVirtualHostName[] = L"app";

}  // namespace pomodorolockcpp
