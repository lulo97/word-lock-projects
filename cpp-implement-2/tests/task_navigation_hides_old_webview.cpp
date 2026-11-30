#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

TEST_CASE("Task transition never reveals the old page with the next theme",
          "[webview][navigation][theme][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.env = {
        {L"POMODOROLOCKCPP_TEST_COUNTDOWN_SECONDS", L"1"},
        {L"POMODOROLOCKCPP_TEST_AUTO_THEME", L"1"},
    };
    options.countdownTickMs = 100;
    options.prefix = L"PomodoroLockTaskTransitionAtomicity";
    TestApp app(options);

    HWND hiddenMain = WaitForWindow(app.mainClass, false, 5000);
    REQUIRE(hiddenMain != nullptr);

    // Test-data task order starts with English and then MCQ.
    REQUIRE(PostMessageW(hiddenMain, pomodorolockcpp::kTrayMessage, 0, WM_LBUTTONUP));
    REQUIRE(app.WaitForMessage("word:getRandom", 5000));
    REQUIRE(WaitForFileContains(
        app.messageLog, "test:main-controller-visible:english.html", 5000));

    HWND mainWindow = app.Main();
    REQUIRE(mainWindow != nullptr);
    REQUIRE(IsWindowVisible(mainWindow));

    // Finish the English task. The next task gets a different theme because
    // auto-theme is enabled.
    SendMessageW(mainWindow, WM_CLOSE, 0, 0);
    REQUIRE(WaitForHiddenWindow(mainWindow, 2000));
    REQUIRE(app.WaitForMessage("mcq:getRandom", 10000));
    REQUIRE(WaitForFileContains(
        app.messageLog, "test:main-controller-visible:mcq.html", 5000));

    const std::string log = ReadFile(app.messageLog);
    INFO("Host and test events:\n" << log);

    const std::size_t taskFinished = log.find("test:task-finish");
    const std::size_t mcqVisible = log.find("test:main-controller-visible:mcq.html", taskFinished);
    REQUIRE(taskFinished != std::string::npos);
    REQUIRE(mcqVisible != std::string::npos);

    // A delayed completion from the previous navigation must not make the old
    // English document visible after the task transition has begun.
    REQUIRE(log.find("test:main-controller-visible:english.html", taskFinished) ==
            std::string::npos);

    // Auto-theme must not be delivered to the old main document while its
    // controller is still visible. The probe logs the actual controller
    // visibility at the moment BroadcastTheme sends the message.
    REQUIRE(log.find("test:theme-broadcast") != std::string::npos);
    REQUIRE(log.find("test:main-theme-message:visible:1", taskFinished) ==
            std::string::npos);

    app.Quit();
}
