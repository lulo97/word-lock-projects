#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

constexpr char kTaskButtonsScript[] = R"JS((async function () {
  function send(type) { window.app.send(type); }
  function taskIds() {
    return ['englishWord', 'multipleChoice', 'japaneseWord', 'dumbbellWorkout',
            'squatWorkout', 'japaneseAlphabet'];
  }
  function everyTaskIs(checked) {
    return taskIds().every(function (id) {
      var el = document.getElementById(id);
      return el && el.checked === checked;
    });
  }
  function waitForSettings() {
    return new Promise(function (resolve) {
      if (document.body.dataset.settingsLoaded === 'true') { resolve(true); return; }
      var attempts = 0;
      var timer = setInterval(function () {
        attempts += 1;
        if (document.body.dataset.settingsLoaded === 'true') {
          clearInterval(timer);
          resolve(true);
        } else if (attempts > 100) {
          clearInterval(timer);
          resolve(false);
        }
      }, 25);
    });
  }

  if (!(await waitForSettings())) {
    send('settings:task-buttons-load-failed');
    return;
  }

  var deviceSelect = document.getElementById('yoloDevice');
  var deviceOptions = Array.prototype.map.call(deviceSelect.options, function (option) {
    return option.value;
  });
  if (deviceOptions.indexOf('cpu') >= 0 &&
      deviceOptions.indexOf('cpu-lerp-ema') >= 0 &&
      deviceOptions.indexOf('igpu') >= 0 &&
      deviceOptions.indexOf('gpu') >= 0 && deviceSelect.value === 'gpu') {
    send('settings:device-options');
  }

  var restartHint = document.getElementById('yoloRestartHint');
  var restartWarn = document.getElementById('yoloRestartWarn');
  if (restartHint && restartHint.textContent.indexOf('restart') >= 0) {
    send('settings:restart-hint');
  }
  deviceSelect.value = 'igpu';
  deviceSelect.dispatchEvent(new Event('change'));
  if (restartWarn && !restartWarn.hidden) send('settings:restart-warning');
  deviceSelect.value = 'gpu';
  deviceSelect.dispatchEvent(new Event('change'));
  if (restartWarn && restartWarn.hidden) send('settings:restart-warning-cleared');

  var noIGpu = document.getElementById('yoloNoIGpuNote');
  var noGpu = document.getElementById('yoloNoGpuNote');
  if (noIGpu && noIGpu.hidden && noGpu && noGpu.hidden) {
    send('settings:hardware-notes-hidden');
  }

  var checkAll = document.getElementById('selectAllTasks');
  var clearAll = document.getElementById('clearAllTasks');
  if (checkAll && clearAll &&
      checkAll.textContent.indexOf('Check all') >= 0 &&
      clearAll.textContent.indexOf('Uncheck all') >= 0) {
    send('settings:task-buttons-present');
  }

  // A non-task checkbox must not be touched by either quick-select button.
  var nonTask = document.getElementById('autoStart');
  if (nonTask) nonTask.checked = true;

  clearAll.click();
  if (everyTaskIs(false)) send('settings:tasks-unchecked');
  if (nonTask && nonTask.checked === true) send('settings:non-task-preserved');

  checkAll.click();
  if (everyTaskIs(true)) send('settings:tasks-checked');
})();)JS";

}  // namespace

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
