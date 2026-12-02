#pragma once

inline constexpr char kTaskButtonsScript[] = R"JS((async function () {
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
        if (document.body.dataset.settingsLoaded === 'true') { clearInterval(timer); resolve(true); }
        else if (attempts > 100) { clearInterval(timer); resolve(false); }
      }, 25);
    });
  }
  if (!(await waitForSettings())) { send('settings:task-buttons-load-failed'); return; }
  var deviceSelect = document.getElementById('yoloDevice');
  var deviceOptions = Array.prototype.map.call(deviceSelect.options, function (option) { return option.value; });
  if (deviceOptions.indexOf('cpu') >= 0 && deviceOptions.indexOf('cpu-lerp-ema') >= 0 &&
      deviceOptions.indexOf('igpu') >= 0 && deviceOptions.indexOf('gpu') >= 0 && deviceSelect.value === 'gpu') {
    send('settings:device-options');
  }
  var restartHint = document.getElementById('yoloRestartHint');
  var restartWarn = document.getElementById('yoloRestartWarn');
  if (restartHint && restartHint.textContent.indexOf('restart') >= 0) send('settings:restart-hint');
  deviceSelect.value = 'igpu';
  deviceSelect.dispatchEvent(new Event('change'));
  if (restartWarn && !restartWarn.hidden) send('settings:restart-warning');
  deviceSelect.value = 'gpu';
  deviceSelect.dispatchEvent(new Event('change'));
  if (restartWarn && restartWarn.hidden) send('settings:restart-warning-cleared');
  var noIGpu = document.getElementById('yoloNoIGpuNote');
  var noGpu = document.getElementById('yoloNoGpuNote');
  if (noIGpu && noIGpu.hidden && noGpu && noGpu.hidden) send('settings:hardware-notes-hidden');
  var checkAll = document.getElementById('selectAllTasks');
  var clearAll = document.getElementById('clearAllTasks');
  if (checkAll && clearAll && checkAll.textContent.indexOf('Check all') >= 0 &&
      clearAll.textContent.indexOf('Uncheck all') >= 0) send('settings:task-buttons-present');
  var nonTask = document.getElementById('autoStart');
  if (nonTask) nonTask.checked = true;
  clearAll.click();
  if (everyTaskIs(false)) send('settings:tasks-unchecked');
  if (nonTask && nonTask.checked === true) send('settings:non-task-preserved');
  checkAll.click();
  if (everyTaskIs(true)) send('settings:tasks-checked');
})();)JS";
