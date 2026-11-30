#include "app.h"

namespace pomodorolockcpp {

std::wstring GetLaunchExecutablePath() {
    wchar_t portable[MAX_PATH]{};
    const DWORD portableLength = GetEnvironmentVariableW(
        kPortableExecutableEnv, portable, static_cast<DWORD>(std::size(portable)));
    if (portableLength > 0 && portableLength < std::size(portable)) {
        return std::wstring(portable);
    }

    wchar_t executable[MAX_PATH]{};
    GetModuleFileNameW(nullptr, executable, MAX_PATH);
    return std::wstring(executable);
}

bool IsAutoStartDisabledByWindows(const std::wstring& valueName) {
    HKEY key = nullptr;
    if (RegOpenKeyExW(
            HKEY_CURRENT_USER,
            kStartupApprovedRunKey,
            0, KEY_READ, &key) != ERROR_SUCCESS) {
        return false;
    }

    std::vector<BYTE> data(kRegistryBinaryBufferBytes);
    DWORD size = static_cast<DWORD>(data.size());
    DWORD type = 0;
    const LSTATUS result =
        RegQueryValueExW(key, valueName.c_str(), nullptr, &type, data.data(), &size);
    RegCloseKey(key);
    return result == ERROR_SUCCESS && type == REG_BINARY && size > 0 &&
           data[0] == kStartupApprovedEnabledFlag;
}

void RemoveLegacyAutoStartEntry(HKEY key, const std::wstring& launchPath) {
    std::wstring raw(kRegistryStringBufferChars, L'\0');
    DWORD size = static_cast<DWORD>(raw.size() * sizeof(wchar_t));
    DWORD type = 0;
    if (RegQueryValueExW(key, kLegacyRunValue, nullptr, &type,
                         reinterpret_cast<BYTE*>(raw.data()), &size) != ERROR_SUCCESS ||
        type != REG_SZ) {
        return;
    }

    std::wstring command(raw.c_str());
    if (!command.empty() && command.front() == L'"') {
        const size_t quote = command.find(L'"', 1);
        if (quote != std::wstring::npos) {
            command = command.substr(1, quote - 1);
        }
    }
    if (_wcsicmp(command.c_str(), launchPath.c_str()) == 0) {
        RegDeleteValueW(key, kLegacyRunValue);
    }
}

void ApplyAutoStartPreference(bool enabled) {
    if (IsTestModeEnabled()) {
        return;
    }

    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS) {
        return;
    }

    RemoveLegacyAutoStartEntry(key, GetLaunchExecutablePath());

    if (IsAutoStartDisabledByWindows(kRunValue)) {
        RegCloseKey(key);
        return;
    }

    if (enabled) {
        const std::wstring command = L"\"" + GetLaunchExecutablePath() + L"\"";
        RegSetValueExW(key, kRunValue, 0, REG_SZ,
                       reinterpret_cast<const BYTE*>(command.c_str()),
                       static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteValueW(key, kRunValue);
    }
    RegCloseKey(key);
}

void SyncAutoStartOnStartup() {
    ApplyAutoStartPreference(g_settings.autoStart);
}

}  // namespace pomodorolockcpp
