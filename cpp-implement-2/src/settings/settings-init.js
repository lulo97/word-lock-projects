(function () {
  'use strict';

  var UI = window.SettingsUI;

  UI.yoloDeviceEl.addEventListener('change', UI.updateRestartWarning);

  window.app.on('settings:changed', function (data) {
    var settings = data && data.settings;
    if (!settings) return;
    UI.renderDeviceOptions(
        { igpu: settings.igpuAvailable, gpu: settings.gpuAvailable },
        settings.yoloDevice, settings.gpuName);
  });

  async function loadSettings() {
    var settings = null;
    var themes = [];
    try {
      settings = await window.app.call('settings:get');
      themes = await window.app.call('theme:list');
    } catch (error) {
      settings = null;
    }

    if (!settings) return;

    UI.checkboxIds.forEach(function (id) { UI.checkboxes[id].checked = !!settings[id]; });
    UI.masterVolumeEl.value = settings.masterVolume;
    UI.countdownSecondsEl.value = settings.countdownSeconds;
    UI.renderDeviceOptions(
        { igpu: settings.igpuAvailable, gpu: settings.gpuAvailable },
        settings.yoloDevice, settings.gpuName);
    UI.setSelectedTheme(settings.theme || UI.CFG.defaultTheme);
    UI.renderVolume();
    UI.renderThemeCards(themes);
    document.body.dataset.settingsLoaded = 'true';
  }

  UI.masterVolumeEl.addEventListener('input', UI.renderVolume);

  document.getElementById('selectAllTasks').addEventListener('click', function () {
    UI.setAllTasks(true);
  });
  document.getElementById('clearAllTasks').addEventListener('click', function () {
    UI.setAllTasks(false);
  });

  document.getElementById('openIgnoreWords').addEventListener('click', function () {
    window.app.call('ignoreWords:open');
  });

  document.getElementById('cancel').addEventListener('click', function () {
    window.app.send('settings:close');
  });

  document.getElementById('confirm').addEventListener('click', function () {
    window.app.call('settings:confirm', UI.readSettings());
  });

  loadSettings();
})();
