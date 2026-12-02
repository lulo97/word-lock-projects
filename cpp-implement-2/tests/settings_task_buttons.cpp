#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"
#include "support/settings_task_buttons_script.h"

TEST_CASE("Settings quick buttons check and uncheck every task",
          "[settings][runtime][webview]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));
    TestApp::Options options;
    options.args = L"--test-open-settings";
    options.commandScript = kTaskButtonsScript;
    options.wantDomDump = true;
    options.env = {{L"POMODOROLOCKCPP_TEST_IGPU_AVAILABLE", L"1"},
                   {L"POMODOROLOCKCPP_TEST_GPU_AVAILABLE", L"1"}};
    options.prefix = L"PomodoroLockTaskButtons";
    TestApp app(options);
    REQUIRE(app.WaitVisible(app.settingClass, 3000));
    REQUIRE(WaitForNonEmptyFile(app.dumpFile, 5000));
    const std::string domDump = ReadFile(app.dumpFile);
    INFO("Settings DOM dump: " << domDump);
    REQUIRE(domDump.find("Check all") != std::string::npos);
    REQUIRE(domDump.find("Uncheck all") != std::string::npos);
    const std::vector<std::string> requiredMessages{
        "settings:device-options", "settings:restart-hint",
        "settings:restart-warning", "settings:restart-warning-cleared",
        "settings:hardware-notes-hidden", "settings:task-buttons-present",
        "settings:tasks-unchecked", "settings:non-task-preserved",
        "settings:tasks-checked"};
    REQUIRE(WaitForAllMessages(app.messageLog, requiredMessages, 6000));
    INFO("Host messages: " << ReadFile(app.messageLog));
    app.Quit();
}
