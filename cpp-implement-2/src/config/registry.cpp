#include "config.h"

namespace wordlock {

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

// Environment flag values and name helpers.
const wchar_t kEnvFlagEnabledValue[] = L"1";
const wchar_t kTestClassSuffix[] = L"Test";
const wchar_t kNameSeparator[] = L"_";

// Error messages.
const wchar_t kRegisterClassMainError[] = L"RegisterClassW failed.";
const wchar_t kRegisterClassCountDownError[] = L"RegisterClassW for CountDownWindow failed.";
const wchar_t kRegisterClassSettingError[] = L"RegisterClassW for SettingWindows failed.";
const wchar_t kRegisterClassIgnoreError[] = L"RegisterClassW for IgnoreWordsWindows failed.";
const wchar_t kCreateCountDownWindowError[] = L"CreateWindowExW for CountDownWindow failed.";
const wchar_t kWebViewEnvironmentErrorMessage[] = L"WebView2 environment initialization failed.";
const wchar_t kWebViewControllerErrorMessage[] = L"WebView2 controller initialization failed.";
const wchar_t kForceGpuBrowserArgument[] = L"--force_high_performance_gpu";
const wchar_t kVirtualHostName[] = L"app";

}  // namespace wordlock
