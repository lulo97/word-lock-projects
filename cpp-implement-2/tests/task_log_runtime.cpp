#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

// Feed ten squat reps through the same test hook used by the mock-mode tests,
// then ask the host for the daily report so the DB rows are observable.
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
      // 0.30 puts shoulders at y=0.60, crossing the two-point DOWN line (0.55).
      // It also satisfies the original relative-displacement counter.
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

// Ten down/up cycles for each arm; the virtual clock satisfies the counter's
// hold and spacing guards without waiting ten seconds of wall time.
constexpr char kDumbbellScript[] = R"JS((function () {
  var t = 0;
  function feed(angle) {
    window.__dumbbellTest.feedPose(angle, angle, null, t);
    t += 100;
  }
  // Six frames clear the five-frame median plus three-frame confirmation;
  // the extra down block after the loop confirms the tenth rep.
  function block(angle) { for (var i = 0; i < 6; i++) feed(angle); }
  for (var rep = 0; rep < 10; rep++) {
    block(170);
    t += 350;
    block(30);
    t += 900;
  }
  block(170);
  window.app.send('dumbbell:rows-fed');
  window.app.call('report:daily', { days: 1 }).then(function (rows) {
    var row = rows.filter(function (r) { return r.task === 'dumbbell'; })[0];
    if (row && row.items === 20 && row.left === 10 && row.right === 10) {
      window.app.send('dumbbell:report-20-items');
    }
  }).catch(function () { window.app.send('dumbbell:report-failed'); });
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

TEST_CASE("Dumbbell rep hook logs ten rows per side in the daily report",
          "[dumbbell][task-log][runtime]") {
    const std::filesystem::path app = AppExecutablePath();
    REQUIRE(std::filesystem::exists(app));

    TestApp::Options options;
    options.args = L"--test-open-dumbbell";
    options.commandScript = kDumbbellScript;
    options.wantDomDump = true;
    options.env = {{L"POMODOROLOCKCPP_DUMBBELL_MOCK", L"1"}};
    options.prefix = L"PomodoroLockDumbbellTaskLog";
    TestApp testApp(options);

    REQUIRE(WaitForWindow(testApp.mainClass, true, 3000) != nullptr);
    REQUIRE(WaitForNonEmptyFile(testApp.dumpFile, 3000));
    INFO("DOM dump: " << ReadFile(testApp.dumpFile));
    INFO("Host messages: " << ReadFile(testApp.messageLog));
    REQUIRE(test_support::WaitForFileCount(testApp.messageLog, "task:log", 20, 10000));
    REQUIRE(testApp.WaitForMessage("dumbbell:report-20-items", 10000));

    testApp.Quit();
}
