#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

constexpr char kAvailabilityScript[] = R"JS((async function () {
  function send(type) { window.app.send(type); }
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
    send('availability:load-failed');
    return;
  }
  var select = document.getElementById('yoloDevice');
  var values = Array.prototype.map.call(select.options, function (option) {
    return option.value;
  });
  var noIGpu = document.getElementById('yoloNoIGpuNote');
  var noGpu = document.getElementById('yoloNoGpuNote');
  send('availability:options:[' + values.join(',') + ']');
  send('availability:selected:[' + select.value + ']');
  send('availability:igpu-note:' + (noIGpu && !noIGpu.hidden ? 'shown' : 'hidden'));
  send('availability:gpu-note:' + (noGpu && !noGpu.hidden ? 'shown' : 'hidden'));
})();)JS";

void CheckAvailability(const std::wstring& igpu, const std::wstring& gpu,
                       const std::string& expectedOptions,
                       const std::string& expectedSelected,
                       const std::string& igpuNote,
                       const std::string& gpuNote) {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.args = L"--test-open-settings";
    options.commandScript = kAvailabilityScript;
    options.env = {{L"POMODOROLOCKCPP_TEST_IGPU_AVAILABLE", igpu},
                   {L"POMODOROLOCKCPP_TEST_GPU_AVAILABLE", gpu}};
    options.prefix = L"PomodoroLockDeviceAvailability";
    TestApp app(options);

    REQUIRE(app.WaitVisible(app.settingClass, 3000));
    REQUIRE(WaitForNonEmptyFile(app.dumpFile, 5000));

    const std::vector<std::string> required{
        "availability:options:[" + expectedOptions + "]",
        "availability:selected:[" + expectedSelected + "]",
        "availability:igpu-note:" + igpuNote,
        "availability:gpu-note:" + gpuNote};
    const bool messagesSeen = WaitForAllMessages(app.messageLog, required, 6000);
    INFO("Host messages: " << ReadFile(app.messageLog));
    REQUIRE(messagesSeen);
    app.Quit();
}

}  // namespace

TEST_CASE("Settings hide unavailable inference devices",
          "[settings][runtime][webview][hardware]") {
    CheckAvailability(L"0", L"1", "cpu,cpu-lerp-ema,gpu", "gpu", "shown", "hidden");
    CheckAvailability(L"1", L"0", "cpu,cpu-lerp-ema,igpu", "igpu", "hidden", "shown");
    CheckAvailability(L"0", L"0", "cpu,cpu-lerp-ema", "cpu", "shown", "shown");
}
