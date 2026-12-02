#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

constexpr char kHelpersScript[] = R"JS((function () {
  function send(type) { window.app.send(type); }

  var WP = window.WorkoutPose;
  if (!WP ||
      typeof WP.createEma !== 'function' ||
      typeof WP.createPointEma !== 'function' ||
      typeof WP.createPointLerp !== 'function') {
    send('cpu-lerp-ema:missing');
    return;
  }
  send('cpu-lerp-ema:loaded');

  var ema = WP.createEma(0.4);
  ema.update(50);
  var smoothAngle = ema.update(100);
  if (Math.abs(smoothAngle - 70) < 1e-9) send('cpu-lerp-ema:ema');
  ema.reset();
  if (ema.update(80) === 80) send('cpu-lerp-ema:ema-reset');

  var pointEma = WP.createPointEma(0.4, 0.4);
  pointEma.update([{ x: 0, y: 0, c: 1 }]);
  var smoothed = pointEma.update([{ x: 10, y: 10, c: 1 }]);
  if (Math.abs(smoothed[0].x - 4) < 1e-9 &&
      Math.abs(smoothed[0].y - 4) < 1e-9) {
    send('cpu-lerp-ema:point-ema');
  }

  var lowConfidence = WP.createPointEma(0.4, 0.4);
  lowConfidence.update([{ x: 0, y: 0, c: 0.1 }]);
  var passed = lowConfidence.update([{ x: 10, y: 10, c: 0.1 }]);
  if (passed[0].x === 10 && passed[0].y === 10) {
    send('cpu-lerp-ema:low-confidence');
  }

  var lerp = WP.createPointLerp(100);
  lerp.update([{ x: 0, y: 0, c: 1 }], 1000);
  lerp.update([{ x: 100, y: 0, c: 1 }], 1100);
  var start = lerp.sample(1100);
  var midpoint = lerp.sample(1150);
  var end = lerp.sample(1200);
  if (start && Math.abs(start[0].x - 0) < 1e-9 &&
      midpoint && Math.abs(midpoint[0].x - 50) < 1e-9 &&
      end && Math.abs(end[0].x - 100) < 1e-9) {
    send('cpu-lerp-ema:lerp');
  }
  lerp.clear();
  if (lerp.sample(1200) === null) send('cpu-lerp-ema:lerp-clear');

  if (window.appConfig.yolo.devices.cpuLerpEma === 'cpu-lerp-ema') {
    send('cpu-lerp-ema:device-config');
  }
  if (window.appConfig.yolo.labels.cpuLerpEma === 'CPU Lerp EMA') {
    send('cpu-lerp-ema:device-label');
  }
})();)JS";

}  // namespace

TEST_CASE("CPU Lerp EMA helpers smooth and interpolate in the workout page",
          "[dumbbell][cpu-lerp-ema][webview][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.args = L"--test-open-dumbbell";
    options.commandScript = kHelpersScript;
    options.env = {{L"POMODOROLOCKCPP_DUMBBELL_MOCK", L"1"}};
    options.prefix = L"PomodoroLockCpuLerpEma";
    TestApp app(options);

    REQUIRE(WaitForWindow(app.mainClass, true, 2000) != nullptr);

    const std::vector<std::string> requiredMessages{
        "cpu-lerp-ema:loaded", "cpu-lerp-ema:ema", "cpu-lerp-ema:ema-reset",
        "cpu-lerp-ema:point-ema", "cpu-lerp-ema:low-confidence",
        "cpu-lerp-ema:lerp", "cpu-lerp-ema:lerp-clear",
        "cpu-lerp-ema:device-config", "cpu-lerp-ema:device-label"};
    const bool messagesSeen = WaitForAllMessages(app.messageLog, requiredMessages, 4000);
    INFO("Host messages: " << ReadFile(app.messageLog));
    REQUIRE(messagesSeen);
    app.Quit();
}
