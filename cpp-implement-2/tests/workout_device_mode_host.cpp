#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {
constexpr char kHostScript[] = R"JS((async function () {
  function send(type) { window.app.send(type); }
  async function check(device, tag) {
    await window.app.call('settings:set', { yoloDevice: device });
    var settings = await window.app.call('settings:get');
    var info = await window.app.call('gpu:info');
    if (!settings || settings.yoloDevice !== device || !info || info.mode !== device) return;
    if (device === 'cpu' && info.available === false && info.name === 'CPU (WASM)' &&
        info.gpuUsedMb === 0 && info.gpuTotalMb === 0 && info.igpuUsedMb === 0) send(tag);
    if (device === 'igpu' && info.available === true && info.name === 'Integrated GPU (iGPU)' &&
        info.gpuUsedMb === 0 && info.gpuTotalMb === 0 && info.igpuUsedMb === null) send(tag);
    if (device === 'cpu-lerp-ema' && info.available === false &&
        info.name === 'CPU (Lerp EMA / WASM)' && info.gpuUsedMb === 0 &&
        info.gpuTotalMb === 0 && info.igpuUsedMb === 0) send(tag);
    if (device === 'gpu' && typeof info.gpuUsedMb === 'number' &&
        typeof info.gpuTotalMb === 'number' && info.igpuUsedMb === 0) send(tag);
  }
  await check('cpu', 'host:cpu-mode-json');
  await check('cpu-lerp-ema', 'host:cpu-lerp-ema-mode-json');
  await check('igpu', 'host:igpu-mode-json');
  await check('gpu', 'host:gpu-mode-json');
  await window.app.call('settings:set', { yoloDevice: 'gpu' });
})();)JS";
}  // namespace

TEST_CASE("Host gpu:info reports mode-specific VRAM", "[workout][cpu][gpu][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));
    TestApp::Options options;
    options.args = L"--test-open-squat";
    options.commandScript = kHostScript;
    options.env = {{L"POMODOROLOCKCPP_SQUAT_MOCK", L"1"}};
    options.prefix = L"PomodoroLockDeviceHost";
    TestApp app(options);
    REQUIRE(WaitForWindow(app.mainClass, true, 3000) != nullptr);
    const std::vector<std::string> requiredMessages{
        "host:cpu-mode-json", "host:cpu-lerp-ema-mode-json",
        "host:igpu-mode-json", "host:gpu-mode-json"};
    const bool messagesSeen = WaitForAllMessages(app.messageLog, requiredMessages, 10000);
    INFO("Host messages: " << ReadFile(app.messageLog));
    REQUIRE(messagesSeen);
    app.Quit();
}
