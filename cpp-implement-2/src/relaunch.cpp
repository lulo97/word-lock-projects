#include "app.h"

#include <vector>

namespace wordlock {
namespace {

const wchar_t kRelaunchArg[] = L"--relaunch-pid=";

}  // namespace

// The portable wrapper's real launcher must be used; GetModuleFileNameW would
// otherwise return the extracted inner exe and lose the portable setup.
bool RelaunchApp() {
    std::wstring exe = GetEnvironmentValue(kPortableExecutableEnv);
    if (exe.empty()) {
        wchar_t path[MAX_PATH * 2]{};
        const DWORD length = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
        if (length == 0 || length >= ARRAYSIZE(path)) return false;
        exe = path;
    }

    std::wstring command = L"\"" + exe + L"\" " + kRelaunchArg +
                           std::to_wstring(GetCurrentProcessId());
    std::vector<wchar_t> mutableCommand(command.begin(), command.end());
    mutableCommand.push_back(L'\0');

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe.c_str(), mutableCommand.data(), nullptr, nullptr, FALSE,
                        0, nullptr, nullptr, &startup, &process)) {
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

// Runs before the single-instance mutex is taken. Windows releases that mutex
// only when the old process exits, so waiting on its PID is sufficient.
void WaitForPreviousInstanceIfRelaunched() {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return;
    const size_t prefix = wcslen(kRelaunchArg);
    for (int i = 1; i < argc; ++i) {
        if (wcsncmp(argv[i], kRelaunchArg, prefix) != 0) continue;
        const DWORD pid = static_cast<DWORD>(_wtoi(argv[i] + prefix));
        if (pid != 0) {
            HANDLE old = OpenProcess(SYNCHRONIZE, FALSE, pid);
            if (old) {
                WaitForSingleObject(old, 15000);
                CloseHandle(old);
            }
            Sleep(500);  // let old msedgewebview2 children release the profile
        }
        break;
    }
    LocalFree(argv);
}

}  // namespace wordlock
