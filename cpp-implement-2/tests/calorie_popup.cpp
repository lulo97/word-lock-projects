#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

constexpr char kCalorieScript[] = R"JS((function () {
  var seen = {};
  function signal(type) {
    if (!seen[type]) { seen[type] = true; window.app.send(type); }
  }

  var started = false;
  var timer = setInterval(function () {
    if (!window.WorkoutPose || !window.WorkoutPose.showCaloriePopup) return;
    if (started) {
      var done = seen['calorie:two-popups'] && seen['calorie:text'] &&
                 seen['calorie:class'] && seen['calorie:animation'] &&
                 seen['calorie:random'] && seen['calorie:positioned'] &&
                 seen['calorie:faded'];
      if (done) clearInterval(timer);
      return;
    }
    started = true;

    // Use a detached host so the squat mock's own rep popups cannot affect us.
    var host = document.createElement('div');
    host.id = 'calorie-test-host';
    document.body.appendChild(host);

    var original = Math.random;
    Math.random = function () { return 0.05; };
    window.WorkoutPose.showCaloriePopup({ container: host, duration: 140 });
    Math.random = function () { return 0.95; };
    window.WorkoutPose.showCaloriePopup({ container: host, duration: 140 });
    Math.random = original;

    var pops = host.children;
    if (pops.length === 2) signal('calorie:two-popups');
    if (pops[0] && pops[0].textContent === '- 0.2 kcal') signal('calorie:text');
    if (pops[0] && pops[0].className === 'calorie-popup') signal('calorie:class');
    if (pops[0] && getComputedStyle(pops[0]).animationName === 'calorie-pop') {
      signal('calorie:animation');
    }
    if (pops[0] && pops[0].style.left && pops[0].style.top) signal('calorie:positioned');

    var positions = window.__caloriePopup.positions;
    var first = positions[positions.length - 2];
    var second = positions[positions.length - 1];
    if (first && second && Math.abs(first.x - second.x) > 20 &&
        Math.abs(first.y - second.y) > 20) {
      signal('calorie:random');
    }

    setTimeout(function () {
      if (host.children.length === 0) signal('calorie:faded');
    }, 260);
  }, 50);
})();)JS";

}  // namespace

TEST_CASE("Workout calorie deduction animates, randomises position, and fades",
          "[workout][calorie][mock][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.args = L"--test-open-squat";
    options.commandScript = kCalorieScript;
    options.env = {{L"POMODOROLOCKCPP_SQUAT_MOCK", L"1"}};
    options.prefix = L"PomodoroLockCaloriePopup";
    TestApp testApp(options);

    REQUIRE(WaitForWindow(testApp.mainClass, true, 3000) != nullptr);

    const std::vector<std::string> requiredMessages{
        "calorie:two-popups", "calorie:text", "calorie:class",
        "calorie:animation", "calorie:random", "calorie:positioned",
        "calorie:faded"};
    REQUIRE(WaitForAllMessages(testApp.messageLog, requiredMessages, 6000));

    INFO("Host messages: " << ReadFile(testApp.messageLog));
    testApp.Quit();
}
