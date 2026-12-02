#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

TestApp::Options TaskLogCountdownOptions() {
    TestApp::Options options;
    options.args = L"--test-open-task-log";
    options.env = {{L"POMODOROLOCKCPP_TEST_COUNTDOWN_SECONDS", L"1"}};
    options.countdownTickMs = 20;
    options.prefix = L"PomodoroLockTaskLogCountdown";
    return options;
}

void WaitForMainVisible(HWND mainWindow) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(6000);
    while (std::chrono::steady_clock::now() < deadline && !IsWindowVisible(mainWindow)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
    REQUIRE(IsWindowVisible(mainWindow));
}

}  // namespace

TEST_CASE("Task log window stops the countdown and closing it resumes the countdown",
          "[task-log][countdown][runtime_parallel]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp app(TaskLogCountdownOptions());
    const HWND taskLog = WaitForWindow(app.taskLogClass, true, 5000);
    REQUIRE(taskLog != nullptr);
    const HWND countdown = WaitForWindow(app.countdownClass, true, 5000);
    REQUIRE(countdown != nullptr);
    const HWND mainWindow = app.Main();
    REQUIRE(mainWindow != nullptr);
    REQUIRE(!IsWindowVisible(mainWindow));
    REQUIRE(app.WaitForMessage("test:task-log-open-requested", 3000));

    // Longer than the whole countdown: if the timer were still running while
    // the task log were open, the main window would have replaced it by now.
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    REQUIRE(IsWindow(countdown));
    REQUIRE(IsWindowVisible(countdown));
    REQUIRE(!IsWindowVisible(mainWindow));

    PostMessageW(taskLog, WM_CLOSE, 0, 0);
    REQUIRE(WaitForHiddenWindow(taskLog, 3000));
    WaitForMainVisible(mainWindow);
    REQUIRE(!IsWindowVisible(countdown));

    app.Quit();
}

TEST_CASE("Settings and task log pauses are released independently",
          "[task-log][settings][countdown][runtime_parallel]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp app(TaskLogCountdownOptions());
    const HWND taskLog = WaitForWindow(app.taskLogClass, true, 5000);
    REQUIRE(taskLog != nullptr);
    const HWND countdown = WaitForWindow(app.countdownClass, true, 5000);
    REQUIRE(countdown != nullptr);
    const HWND mainWindow = app.Main();
    REQUIRE(mainWindow != nullptr);
    REQUIRE(!IsWindowVisible(mainWindow));

    PostMessageW(mainWindow, pomodorolockcpp::kTestOpenSettingsMessage, 0, 0);
    const HWND settings = WaitForWindow(app.settingClass, true, 5000);
    REQUIRE(settings != nullptr);

    PostMessageW(taskLog, WM_CLOSE, 0, 0);
    REQUIRE(WaitForHiddenWindow(taskLog, 3000));

    // The task log closed, but Settings still holds its own pause.
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    REQUIRE(IsWindowVisible(countdown));
    REQUIRE(!IsWindowVisible(mainWindow));

    PostMessageW(settings, WM_CLOSE, 0, 0);
    REQUIRE(WaitForHiddenWindow(settings, 3000));
    WaitForMainVisible(mainWindow);
    REQUIRE(!IsWindowVisible(countdown));

    app.Quit();
}
