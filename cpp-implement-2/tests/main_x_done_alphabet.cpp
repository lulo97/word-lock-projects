#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

TEST_CASE("Main X after alphabet is done records the session",
          "[main][alphabet][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.args = L"--test-open-alphabet";
    options.env = {{L"POMODOROLOCKCPP_TEST_COUNTDOWN_SECONDS", L"1"},
                   {L"POMODOROLOCKCPP_TEST_AUTO_THEME", L"0"},
                   {L"POMODOROLOCKCPP_ALPHABET_AUTO_DONE", L"1"}};
    options.countdownTickMs = 100;
    options.prefix = L"PomodoroLockMainXAlphabetDone";
    TestApp app(options);

    HWND mainWindow = WaitForWindow(app.mainClass, true, 5000);
    REQUIRE(mainWindow != nullptr);

    // The alphabet page loads directly and asks for a character.
    INFO("Host messages: " << ReadFile(app.messageLog));
    REQUIRE(app.WaitForMessage("japaneseDrawUnit:getRandom", 5000));

    // Drawing is "done" via the AUTO_DONE hook; press X.
    mainWindow = app.Main();
    REQUIRE(mainWindow != nullptr);
    REQUIRE(PostMessageW(mainWindow, WM_CLOSE, 0, 0));

    INFO("Host messages: " << ReadFile(app.messageLog));
    REQUIRE(app.WaitForMessage("test:task-session-recorded", 4000));
    REQUIRE(app.WaitVisible(app.countdownClass, 2000));
    app.Quit();
}