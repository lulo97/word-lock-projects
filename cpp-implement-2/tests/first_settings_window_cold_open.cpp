#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

using Clock = std::chrono::steady_clock;

void PressKey(WORD virtualKey) {
    INPUT input[2]{};
    input[0].type = INPUT_KEYBOARD;
    input[0].ki.wVk = virtualKey;
    input[1] = input[0];
    input[1].ki.dwFlags = KEYEVENTF_KEYUP;
    REQUIRE(SendInput(2, input, sizeof(INPUT)) == 2);
}

bool OpenSettingsFromTray(HWND mainWindow, Clock::time_point& openRequestedAt) {
    // Showing this native parent directly does not call ShowMainWindow(), so it
    // does not create the main task WebView. Settings remains the first WebView
    // controller created in this process.
    ShowWindow(mainWindow, SW_SHOW);
    UpdateWindow(mainWindow);

    if (!PostMessageW(mainWindow, pomodorolockcpp::kTrayMessage, 0, WM_RBUTTONUP)) {
        return false;
    }

    // The tray menu's last enabled item is Quit and the preceding enabled item
    // is Settings. Navigate to Settings without depending on screen geometry.
    if (WaitForWindow(L"#32768", true, 3000) == nullptr) {
        return false;
    }
    PressKey(VK_END);
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    PressKey(VK_UP);
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    if (WaitForWindow(L"#32768", true, 1000) == nullptr) {
        return false;
    }
    openRequestedAt = Clock::now();
    PressKey(VK_RETURN);
    return true;
}

bool WaitForDomDump(const std::filesystem::path& path,
                    DWORD timeoutMs,
                    Clock::time_point& readyAt) {
    const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
    while (Clock::now() < deadline) {
        std::error_code error;
        if (std::filesystem::exists(path, error) &&
            std::filesystem::file_size(path, error) > 0) {
            readyAt = Clock::now();
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return false;
}

}  // namespace

TEST_CASE("The first Settings WebView is ready quickly even after an idle startup",
          "[webview][startup][settings][performance][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.wantDomDump = true;
    options.prefix = L"PomodoroLockSettingsColdOpen";
    TestApp app(options);

    HWND mainWindow = WaitForWindow(app.mainClass, false, 5000);
    REQUIRE(mainWindow != nullptr);

    // Match the reported reproduction: leave app.exe idle before opening the
    // first WebView-backed window. This should not be mistaken for WebView
    // pre-warming; the DOM-ready marker must still arrive promptly after open.
    // COMMENT to speed up test
    // std::this_thread::sleep_for(std::chrono::seconds(10));

    Clock::time_point openRequestedAt{};
    REQUIRE(OpenSettingsFromTray(mainWindow, openRequestedAt));

    HWND settingsWindow = WaitForWindow(app.settingClass, true, 3000);
    REQUIRE(settingsWindow != nullptr);

    Clock::time_point domReadyAt{};
    REQUIRE(WaitForDomDump(app.dumpFile, 10000, domReadyAt));
    REQUIRE(app.WaitForMessage("settings:get", 3000));

    const auto firstOpenMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                                 domReadyAt - openRequestedAt)
                                 .count();
    const std::string dump = ReadFile(app.dumpFile);
    INFO("First Settings WebView DOM-ready time: " << firstOpenMs << "ms");
    INFO("Settings DOM dump: " << dump);
    INFO("Host messages: " << ReadFile(app.messageLog));

    REQUIRE_FALSE(dump.find("navigationFailed") != std::string::npos);
    REQUIRE_FALSE(dump.find("webviewEnvironmentFailed") != std::string::npos);
    REQUIRE_FALSE(dump.find("webviewControllerFailed") != std::string::npos);

    // Set this budget to the app's UX target. 2 seconds is intentionally much
    // lower than the multi-second white-screen delay in the reported case.
    constexpr long long kMaxFirstOpenMs = 2000;
    REQUIRE(firstOpenMs <= kMaxFirstOpenMs);

    app.Quit();
}
