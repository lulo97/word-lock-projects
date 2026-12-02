#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"
#include "support/cpu_lerp_ema_worker_script.h"

TEST_CASE("CPU Lerp EMA worker initializes and returns an inference result",
          "[dumbbell][cpu-lerp-ema][worker][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));
    TestApp::Options options;
    options.args = L"--test-open-dumbbell";
    options.commandScript = kWorkerScript;
    options.env = {{L"POMODOROLOCKCPP_DUMBBELL_MOCK", L"1"}};
    options.prefix = L"PomodoroLockCpuLerpEmaWorker";
    TestApp app(options);
    REQUIRE(WaitForWindow(app.mainClass, true, 2000) != nullptr);
    const std::vector<std::string> requiredMessages{
        "cpu-lerp-ema:worker-created", "cpu-lerp-ema:worker-ready",
        "cpu-lerp-ema:worker-inference"};
    const bool messagesSeen = WaitForAllMessages(app.messageLog, requiredMessages, 25000);
    INFO("Host messages: " << ReadFile(app.messageLog));
    REQUIRE(messagesSeen);
    app.Quit();
}
