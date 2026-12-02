#pragma once

#include "app_harness.h"

namespace first_settings_cold_open {

using Clock = std::chrono::steady_clock;

inline void PressKey(WORD virtualKey) {
    INPUT input[2]{};
    input[0].type = INPUT_KEYBOARD;
    input[0].ki.wVk = virtualKey;
    input[1] = input[0];
    input[1].ki.dwFlags = KEYEVENTF_KEYUP;
    REQUIRE(SendInput(2, input, sizeof(INPUT)) == 2);
}

inline bool OpenSettingsFromTray(HWND mainWindow, Clock::time_point& openRequestedAt) {
    ShowWindow(mainWindow, SW_SHOW);
    UpdateWindow(mainWindow);
    if (!PostMessageW(mainWindow, pomodorolockcpp::kTrayMessage, 0, WM_RBUTTONUP)) return false;
    if (WaitForWindow(L"#32768", true, 3000) == nullptr) return false;
    PressKey(VK_END);
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    PressKey(VK_UP);
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    if (WaitForWindow(L"#32768", true, 1000) == nullptr) return false;
    openRequestedAt = Clock::now();
    PressKey(VK_RETURN);
    return true;
}

inline bool WaitForDomDump(const std::filesystem::path& path, DWORD timeoutMs,
                           Clock::time_point& readyAt) {
    const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
    while (Clock::now() < deadline) {
        std::error_code error;
        if (std::filesystem::exists(path, error) && std::filesystem::file_size(path, error) > 0) {
            readyAt = Clock::now();
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return false;
}

}  // namespace first_settings_cold_open
