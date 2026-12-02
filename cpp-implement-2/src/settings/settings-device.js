(function () {
  'use strict';
  var UI = window.SettingsUI;
  var CFG = UI.CFG;

  UI.updateRestartWarning = function () {
    if (UI.yoloWarnEl) UI.yoloWarnEl.hidden = (UI.yoloDeviceEl.value === UI.savedYoloDevice);
  };

  UI.renderDeviceOptions = function (availability, requested, gpuName) {
    UI.deviceAvailability = {
      cpu: true, 'cpu-lerp-ema': true,
      igpu: availability.igpu !== false, gpu: availability.gpu !== false
    };
    UI.deviceLabels.gpu = gpuName ? 'GPU (' + gpuName + ')' : CFG.deviceLabels.gpu;
    if (UI.gpuHintEl) {
      UI.gpuHintEl.textContent = CFG.deviceHintPrefix + (gpuName ? ' ' + gpuName : '') + CFG.deviceHintSuffix;
    }
    UI.yoloDeviceEl.replaceChildren();
    UI.deviceOrder.forEach(function (value) {
      if (!UI.deviceAvailability[value]) return;
      var option = document.createElement('option');
      option.value = value;
      option.textContent = UI.deviceLabels[value];
      UI.yoloDeviceEl.appendChild(option);
    });
    var fallback = UI.deviceAvailability.gpu ? CFG.defaultDevice : (UI.deviceAvailability.igpu ? 'igpu' : 'cpu');
    var selected = UI.deviceAvailability[requested] ? requested : fallback;
    UI.yoloDeviceEl.value = selected;
    if (UI.noIGpuEl) UI.noIGpuEl.hidden = UI.deviceAvailability.igpu;
    if (UI.noGpuEl) UI.noGpuEl.hidden = UI.deviceAvailability.gpu;
    UI.savedYoloDevice = selected;
    UI.updateRestartWarning();
  };
})();
