#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {
constexpr char kDumbbellScript[] = R"JS((function () {
  var t = 0;
  function feed(angle) { window.__dumbbellTest.feedPose(angle, angle, null, t); t += 100; }
  function block(angle) { for (var i = 0; i < 6; i++) feed(angle); }
  for (var rep = 0; rep < 10; rep++) { block(170); t += 350; block(30); t += 900; }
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
