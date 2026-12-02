#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

TEST_CASE("Main X after alphabet is done records the session",
          "[main][skip][alphabet][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.env = {{L"POMODOROLOCKCPP_TEST_COUNTDOWN_SECONDS", L"1"},
                   {L"POMODOROLOCKCPP_TEST_AUTO_THEME", L"0"},
                   {L"POMODOROLOCKCPP_ALPHABET_AUTO_DONE", L"1"}};
    options.countdownTickMs = 100;
    options.prefix = L"PomodoroLockMainXAlphabetDone";
    TestApp app(options);

    HWND mainWindow = WaitForWindow(app.mainClass, true, 5000);
    REQUIRE(mainWindow != nullptr);
    REQUIRE(app.WaitForMessage("word:getRandom", 3000));  // English

    // Skip English, MCQ, Japanese and Dumbbell with X to reach Alphabet.
    for (int skip = 1; skip <= 4; ++skip) {
        mainWindow = app.Main();
        REQUIRE(mainWindow != nullptr);
        REQUIRE(PostMessageW(mainWindow, WM_CLOSE, 0, 0));
        REQUIRE(app.WaitForMessage("test:task-finish", 4000, skip));
        REQUIRE(app.WaitVisible(app.mainClass, 5000));
    }
    REQUIRE(app.WaitForMessage("japaneseDrawUnit:getRandom", 4000));

    // Skips must not record sessions.
    INFO("Host messages: " << ReadFile(app.messageLog));
    REQUIRE(CountOccurrences(ReadFile(app.messageLog), "test:task-session-recorded") == 0);

    // The alphabet drawing is "done"; press X.
    mainWindow = app.Main();
    REQUIRE(mainWindow != nullptr);
    REQUIRE(PostMessageW(mainWindow, WM_CLOSE, 0, 0));

    INFO("Host messages: " << ReadFile(app.messageLog));
    REQUIRE(app.WaitForMessage("test:task-session-recorded", 4000));
    REQUIRE(app.WaitVisible(app.countdownClass, 2000));
    app.Quit();
}
