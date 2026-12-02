#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {
constexpr char kSquatScript[] = R"JS((function () {
  var timer = setInterval(function () {
    if (!window.__squatTest) return;
    clearInterval(timer);
    function keypoints(offset) {
      var points = [];
      for (var i = 0; i < 17; i++) points.push({ x: 0.5, y: 0.5, c: 0.9 });
      points[5] = { x: 0.45, y: 0.30 + offset, c: 0.9 };
      points[6] = { x: 0.55, y: 0.30 + offset, c: 0.9 };
      points[11] = { x: 0.46, y: 0.50 + offset, c: 0.9 };
      points[12] = { x: 0.54, y: 0.50 + offset, c: 0.9 };
      return points;
    }
    var t = 0;
    function feed(offset) { window.__squatTest.feedPose(keypoints(offset), t); t += 50; }
    for (var i = 0; i < 30; i++) feed(0);
    for (var rep = 0; rep < 10; rep++) {
      for (var down = 0; down < 12; down++) feed(0.30);
      for (var up = 0; up < 12; up++) feed(0);
    }
    window.app.send('squat:rows-fed');
    window.app.call('report:daily', { days: 1 }).then(function (rows) {
      var row = rows.filter(function (r) { return r.task === 'squat'; })[0];
      if (row && row.items === 10) window.app.send('squat:report-10-items');
    }).catch(function () { window.app.send('squat:report-failed'); });
  }, 50);
})();)JS";
}  // namespace

TEST_CASE("Squat rep hook logs ten item rows in the daily report",
          "[squat][task-log][runtime]") {
    const std::filesystem::path app = AppExecutablePath();
    REQUIRE(std::filesystem::exists(app));
    TestApp::Options options;
    options.args = L"--test-open-squat";
    options.commandScript = kSquatScript;
    options.wantDomDump = true;
    options.prefix = L"PomodoroLockSquatTaskLog";
    TestApp testApp(options);
    REQUIRE(WaitForWindow(testApp.mainClass, true, 3000) != nullptr);
    REQUIRE(WaitForNonEmptyFile(testApp.dumpFile, 3000));
    REQUIRE(test_support::WaitForFileCount(testApp.messageLog, "task:log", 10, 10000));
    REQUIRE(testApp.WaitForMessage("squat:report-10-items", 10000));
    INFO("Host messages: " << ReadFile(testApp.messageLog));
    testApp.Quit();
}
