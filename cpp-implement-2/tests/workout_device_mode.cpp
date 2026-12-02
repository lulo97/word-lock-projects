#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

constexpr char kUiScript[] = R"JS((async function () {
  function send(type) { window.app.send(type); }
  var gpuName = '4050';
  var originalCall = window.app.call;
  var activeSettings = { yoloDevice: 'gpu' };
  var activeInfo = null;
  var calls = [];
  window.app.call = function (type, params) {
    calls.push(type);
    if (type === 'settings:get') return Promise.resolve(activeSettings);
    if (type === 'gpu:info') return Promise.resolve(activeInfo);
    return originalCall(type, params);
  };

  function harness(settings, info) {
    activeSettings = settings;
    activeInfo = info;
    calls.length = 0;
    var gpuEl = document.createElement('p');
    var vramEl = document.createElement('p');
    var handle = window.WorkoutPose.startGpuInfo(gpuEl, vramEl, {});
    return { gpu: gpuEl, vram: vramEl, calls: calls, handle: handle };
  }

  var cpu = harness({ yoloDevice: 'cpu' }, {
    mode: 'cpu', available: false, name: 'CPU (WASM)', gpuName: gpuName,
    gpuUsedMb: 0, gpuTotalMb: 0, igpuUsedMb: 0
  });
  await new Promise(function (resolve) { setTimeout(resolve, 60); });
  if (cpu.gpu.textContent === 'Device: CPU (WASM)') send('ui:cpu-device');
  if (cpu.vram.textContent === 'VRAM: ' + gpuName + ' = 0 MB · iGPU = 0 MB') {
    send('ui:cpu-vram');
  }
  if (cpu.calls.indexOf('gpu:info') >= 0) send('ui:cpu-host-info');
  if (await window.WorkoutPose.getPreferredDevice() === 'cpu') send('pref:cpu');
  cpu.handle.stop();

  var igpu = harness({ yoloDevice: 'igpu' }, {
    mode: 'igpu', available: true, name: 'Integrated GPU (iGPU)', gpuName: gpuName,
    gpuUsedMb: 0, gpuTotalMb: 0, igpuUsedMb: null
  });
  await new Promise(function (resolve) { setTimeout(resolve, 60); });
  if (igpu.gpu.textContent === 'Device: Integrated GPU (iGPU)') send('ui:igpu-device');
  if (igpu.vram.textContent === 'VRAM: ' + gpuName + ' = 0 MB · iGPU = active') {
    send('ui:igpu-vram');
  }
  if (await window.WorkoutPose.getPreferredDevice() === 'igpu') send('pref:igpu');
  igpu.handle.stop();

  var cpuLerpEma = harness({ yoloDevice: 'cpu-lerp-ema' }, {
    mode: 'cpu-lerp-ema', available: false, name: 'CPU (Lerp EMA / WASM)',
    gpuName: gpuName, gpuUsedMb: 0, gpuTotalMb: 0, igpuUsedMb: 0
  });
  await new Promise(function (resolve) { setTimeout(resolve, 60); });
  if (cpuLerpEma.gpu.textContent === 'Device: CPU (Lerp EMA / WASM)') {
    send('ui:cpu-lerp-ema-device');
  }
  if (cpuLerpEma.vram.textContent === 'VRAM: ' + gpuName + ' = 0 MB · iGPU = 0 MB') {
    send('ui:cpu-lerp-ema-vram');
  }
  if (await window.WorkoutPose.getPreferredDevice() === 'cpu-lerp-ema') {
    send('pref:cpu-lerp-ema');
  }
  cpuLerpEma.handle.stop();

  var gpu = harness({ yoloDevice: 'gpu' }, {
    mode: 'gpu', available: true, name: gpuName, gpuName: gpuName,
    gpuUsedMb: 123, gpuTotalMb: 456, igpuUsedMb: 0
  });
  await new Promise(function (resolve) { setTimeout(resolve, 60); });
  if (gpu.gpu.textContent === 'Device: ' + gpuName) send('ui:gpu-device');
  if (gpu.vram.textContent === 'VRAM: ' + gpuName + ' = 123 / 456 MB · iGPU = 0 MB') {
    send('ui:gpu-vram');
  }
  if (await window.WorkoutPose.getPreferredDevice() === 'gpu') send('pref:gpu');
  gpu.handle.stop();

  window.app.call = originalCall;
})();)JS";

constexpr char kHostScript[] = R"JS((async function () {
  function send(type) { window.app.send(type); }
  async function check(device, tag) {
    await window.app.call('settings:set', { yoloDevice: device });
    var settings = await window.app.call('settings:get');
    var info = await window.app.call('gpu:info');
    if (!settings || settings.yoloDevice !== device || !info || info.mode !== device) return;
    if (device === 'cpu' && info.available === false && info.name === 'CPU (WASM)' &&
        info.gpuUsedMb === 0 && info.gpuTotalMb === 0 && info.igpuUsedMb === 0) {
      send(tag);
    }
    if (device === 'igpu' && info.available === true &&
        info.name === 'Integrated GPU (iGPU)' && info.gpuUsedMb === 0 &&
        info.gpuTotalMb === 0 && info.igpuUsedMb === null) {
      send(tag);
    }
    if (device === 'cpu-lerp-ema' && info.available === false &&
        info.name === 'CPU (Lerp EMA / WASM)' && info.gpuUsedMb === 0 &&
        info.gpuTotalMb === 0 && info.igpuUsedMb === 0) {
      send(tag);
    }
    if (device === 'gpu' && typeof info.gpuUsedMb === 'number' &&
        typeof info.gpuTotalMb === 'number' && info.igpuUsedMb === 0) {
      send(tag);
    }
  }

  await check('cpu', 'host:cpu-mode-json');
  await check('cpu-lerp-ema', 'host:cpu-lerp-ema-mode-json');
  await check('igpu', 'host:igpu-mode-json');
  await check('gpu', 'host:gpu-mode-json');
  await window.app.call('settings:set', { yoloDevice: 'gpu' });
})();)JS";

}  // namespace

TEST_CASE("Workout status reports all four device modes",
          "[workout][cpu][gpu][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.args = L"--test-open-squat";
    options.commandScript = kUiScript;
    options.env = {{L"POMODOROLOCKCPP_SQUAT_MOCK", L"1"}};
    options.prefix = L"PomodoroLockDeviceUi";
    TestApp app(options);

    REQUIRE(WaitForWindow(app.mainClass, true, 3000) != nullptr);

    const std::vector<std::string> requiredMessages{
        "ui:cpu-device", "ui:cpu-vram", "ui:cpu-host-info", "pref:cpu",
        "ui:igpu-device", "ui:igpu-vram", "pref:igpu",
        "ui:cpu-lerp-ema-device", "ui:cpu-lerp-ema-vram", "pref:cpu-lerp-ema",
        "ui:gpu-device", "ui:gpu-vram", "pref:gpu"};
    const bool messagesSeen = WaitForAllMessages(app.messageLog, requiredMessages, 8000);
    INFO("Host messages: " << ReadFile(app.messageLog));
    REQUIRE(messagesSeen);
    app.Quit();
}

TEST_CASE("Host gpu:info reports mode-specific VRAM",
          "[workout][cpu][gpu][runtime]") {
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
