// Settings screen: load persisted values from the host, preview themes live,
// and confirm or cancel through host messages.
(function () {
  'use strict';

  var CFG = window.appConfig.settings;
  var checkboxIds = CFG.checkboxIds;
  var taskCheckboxIds = CFG.taskCheckboxIds;
  var checkboxes = {};
  checkboxIds.forEach(function (id) { checkboxes[id] = document.getElementById(id); });

  function setAllTasks(checked) {
    taskCheckboxIds.forEach(function (id) { if (checkboxes[id]) checkboxes[id].checked = checked; });
  }

  var masterVolumeEl = document.getElementById('masterVolume');
  var volumeValueEl = document.getElementById('volumeValue');
  var countdownSecondsEl = document.getElementById('countdownSeconds');
  var yoloDeviceEl = document.getElementById('yoloDevice');
  var yoloWarnEl = document.getElementById('yoloRestartWarn');
  var noIGpuEl = document.getElementById('yoloNoIGpuNote');
  var noGpuEl = document.getElementById('yoloNoGpuNote');
  var gpuHintEl = document.getElementById('yoloGpuHint');
  var themeGridEl = document.getElementById('themeGrid');
  var selectedTheme = CFG.defaultTheme;

  function renderThemeCards(themes) {
    themeGridEl.replaceChildren();
    (themes || []).forEach(function (theme) {
      var card = document.createElement('button');
      card.type = 'button';
      card.className = 'theme-card';
      card.dataset.theme = theme.id;
      card.dataset.id = theme.id;
      card.title = theme.description || '';
      card.setAttribute('aria-pressed', String(theme.id === selectedTheme));
      card.textContent = theme.name;
      card.addEventListener('click', function () { selectTheme(theme.id); });
      themeGridEl.appendChild(card);
    });
  }

  function selectTheme(id) {
    selectedTheme = id;
    Array.prototype.forEach.call(themeGridEl.children, function (card) {
      card.setAttribute('aria-pressed', String(card.dataset.id === id));
    });
    window.app.send('theme:preview', { value: id });
  }

  function renderVolume() { volumeValueEl.textContent = Number(masterVolumeEl.value) + '×';
  }

  function readSettings() {
    var values = {};
    checkboxIds.forEach(function (id) { values[id] = !!checkboxes[id].checked; });
    values.masterVolume = Number(masterVolumeEl.value);
    values.countdownSeconds = Number(countdownSecondsEl.value);
    values.yoloDevice = yoloDeviceEl.value;
    values.theme = selectedTheme;
    return values;
  }

  window.SettingsUI = {
    CFG: CFG, checkboxIds: checkboxIds, checkboxes: checkboxes, setAllTasks: setAllTasks,
    masterVolumeEl: masterVolumeEl, volumeValueEl: volumeValueEl, countdownSecondsEl: countdownSecondsEl,
    yoloDeviceEl: yoloDeviceEl, yoloWarnEl: yoloWarnEl, noIGpuEl: noIGpuEl, noGpuEl: noGpuEl, gpuHintEl: gpuHintEl,
    savedYoloDevice: CFG.defaultDevice, deviceOrder: CFG.deviceOrder, deviceLabels: Object.assign({}, CFG.deviceLabels),
    deviceAvailability: { cpu: true, 'cpu-lerp-ema': true, igpu: true, gpu: true },
    renderThemeCards: renderThemeCards, renderVolume: renderVolume, readSettings: readSettings,
    getSelectedTheme: function () { return selectedTheme;
    },
    setSelectedTheme: function (id) { selectedTheme = id;
    }
  };
})();
