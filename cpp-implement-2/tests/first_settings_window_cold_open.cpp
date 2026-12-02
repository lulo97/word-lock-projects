#include <catch2/catch_test_macros.hpp>

#include "support/first_settings_window_cold_open_helpers.h"

using namespace first_settings_cold_open;

TEST_CASE("The first Settings WebView is ready quickly even after an idle startup",
          "[webview][startup][settings][performance][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));
    TestApp::Options options;
    options.wantDomDump = true;
    options.prefix = L"PomodoroLockSettingsColdOpen";
    TestApp app(options);

    HWND mainWindow = WaitForWindow(app.mainClass, false, 5000);
    REQUIRE(mainWindow != nullptr);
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
    constexpr long long kMaxFirstOpenMs = 2000;
    REQUIRE(firstOpenMs <= kMaxFirstOpenMs);
    app.Quit();
}
