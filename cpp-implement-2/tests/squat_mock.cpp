#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

constexpr char kSquatScript[] = R"JS((function () {
  var seen = {};
  function signal(type) {
    if (!seen[type]) { seen[type] = true; window.app.send(type); }
  }
  var timer = setInterval(function () {
    var mock = window.__squatMock;
    if (mock && mock.enabled && !mock.cameraRequested) signal('squat:no-camera');
    if (mock && mock.detectCount > 30) signal('squat:detecting');

    // The ready countdown must appear, then disappear before reps finish.
    var countdown = document.getElementById('countdown');
    if (countdown && !countdown.classList.contains('hidden') &&
        countdown.textContent === '3') signal('squat:countdown-3');
    if (countdown && countdown.classList.contains('hidden') &&
        seen['squat:countdown-3']) signal('squat:countdown-done');

    var reps = document.getElementById('squat-reps');
    if (reps && reps.textContent === '10 / 10') signal('squat:10-reps');
    var stage = document.getElementById('squat-stage');
    if (stage && stage.textContent.indexOf('DONE') >= 0) signal('squat:done');

    var gpu = document.getElementById('gpu-info');
    if (gpu && gpu.textContent.indexOf('unavailable (mock)') >= 0) {
      signal('squat:gpu-info-mock');
    }
    var vram = document.getElementById('vram-info');
    if (vram && vram.textContent.indexOf('unavailable (mock)') >= 0) {
      signal('squat:vram-info-mock');
    }

    // A completed rep must spawn the floating calorie popup in the camera.
    var pops = document.querySelectorAll('.calorie-popup');
    for (var i = 0; i < pops.length; i++) {
      if (pops[i].textContent.indexOf('- 0.2 kcal') >= 0 &&
          getComputedStyle(pops[i]).animationName === 'calorie-pop') {
        signal('squat:calorie-popup');
        break;
      }
    }

    // Confirm the fake keypoints were actually drawn on the overlay.
    if (!seen['squat:overlay-drawn'] && mock && mock.detectCount > 5) {
      var canvas = document.getElementById('overlay');
      if (canvas && canvas.width > 0 && canvas.height > 0) {
        var data = canvas.getContext('2d')
          .getImageData(0, 0, canvas.width, canvas.height).data;
        for (var i = 3; i < data.length; i += 4) {
          if (data[i] > 0) { signal('squat:overlay-drawn'); break; }
        }
      }
    }

    if (seen['squat:no-camera'] && seen['squat:detecting'] &&
        seen['squat:countdown-3'] && seen['squat:countdown-done'] &&
        seen['squat:overlay-drawn'] && seen['squat:10-reps'] &&
        seen['squat:done'] && seen['squat:gpu-info-mock'] &&
        seen['squat:vram-info-mock'] && seen['squat:calorie-popup']) {
      clearInterval(timer);
    }
  }, 50);
})();)JS";

}  // namespace

TEST_CASE("Squat mock runs the full ten reps without a camera",
          "[squat][workout][mock][runtime]") {
    const std::filesystem::path app = AppExecutablePath();
    REQUIRE(std::filesystem::exists(app));

    TestApp::Options options;
    options.args = L"--test-open-squat";
    options.commandScript = kSquatScript;
    options.wantDomDump = true;
    options.env = {{L"POMODOROLOCKCPP_SQUAT_MOCK", L"1"}};
    options.prefix = L"PomodoroLockSquatMock";
    TestApp testApp(options);

    REQUIRE(WaitForWindow(testApp.mainClass, true, 3000) != nullptr);
    REQUIRE(WaitForNonEmptyFile(testApp.dumpFile, 3000));

    const std::vector<std::string> requiredMessages{
        "squat:no-camera", "squat:detecting", "squat:countdown-3",
        "squat:countdown-done", "squat:overlay-drawn",
        "squat:10-reps", "squat:done", "squat:gpu-info-mock",
        "squat:vram-info-mock", "squat:calorie-popup"};
    REQUIRE(WaitForAllMessages(testApp.messageLog, requiredMessages, 15000));

    INFO("Squat DOM dump: " << ReadFile(testApp.dumpFile));
    INFO("Host messages: " << ReadFile(testApp.messageLog));
    testApp.Quit();
}
