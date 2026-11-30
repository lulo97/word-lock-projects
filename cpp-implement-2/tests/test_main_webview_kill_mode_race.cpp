#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

TEST_CASE("Kill mode does not let an old WebView creation destroy the next task",
          "[webview][lifecycle][kill-mode][race][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    // Keep the countdown from expiring naturally. The third queued message
    // reopens the main window and cancels the countdown immediately.
    options.env = {
        {L"POMODOROLOCKCPP_TEST_COUNTDOWN_SECONDS", L"30"},
        {L"POMODOROLOCKCPP_TEST_AUTO_THEME", L"0"},
    };
    options.countdownTickMs = 100;
    options.prefix = L"PomodoroLockMainWebViewKillRace";
    TestApp app(options);

    HWND mainWindow = WaitForWindow(app.mainClass, false, 5000);
    REQUIRE(mainWindow != nullptr);

    // Queue all three messages before waiting for any WebView event:
    //   1. Open the first task (English in test data).
    //   2. Finish it while its asynchronous WebView creation may still be in
    //      flight. Kill mode invalidates that creation request.
    //   3. Immediately open the next task (MCQ in test data).
    //
    // Posting them in order gives the UI thread the transition sequence
    // without waiting for the first page to finish loading.
    REQUIRE(PostMessageW(mainWindow, pomodorolockcpp::kTrayMessage, 0, WM_LBUTTONUP));
    REQUIRE(PostMessageW(mainWindow, WM_CLOSE, 0, 0));
    REQUIRE(PostMessageW(mainWindow, pomodorolockcpp::kTrayMessage, 0, WM_LBUTTONUP));

    // The second task must be able to create and navigate its own WebView.
    // With the old shared-output-pointer implementation, the first
    // asynchronous creation callback can overwrite g_mainViewController and
    // its stale onReady callback can destroy/invalidate the newer request.
    REQUIRE(WaitForFileContains(app.messageLog, "test:task-finish", 5000));
    REQUIRE(WaitForFileContains(app.messageLog, "mcq:getRandom", 15000));
    REQUIRE(WaitForFileContains(
        app.messageLog, "test:main-controller-visible:mcq.html", 10000));

    // Give any delayed callback from the first request a chance to run before
    // checking the final event order.
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    const std::string log = ReadFile(app.messageLog);
    INFO("Host and test events:\n" << log);

    const std::size_t taskFinished = log.find("test:task-finish");
    REQUIRE(taskFinished != std::string::npos);

    const std::size_t mcqRequested = log.find("mcq:getRandom", taskFinished);
    REQUIRE(mcqRequested != std::string::npos);

    const std::size_t mcqVisible =
        log.find("test:main-controller-visible:mcq.html", taskFinished);
    REQUIRE(mcqVisible != std::string::npos);

    // A late callback from the first request must not navigate back to the
    // English page after the task transition has started.
    REQUIRE(log.find("test:main-controller-visible:english.html", taskFinished) ==
            std::string::npos);

    app.Quit();
}
