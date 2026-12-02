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
    taskCheckboxIds.forEach(function (id) {
      if (checkboxes[id]) checkboxes[id].checked = checked;
    });
  }

  var masterVolumeEl = document.getElementById('masterVolume');
  var volumeValueEl = document.getElementById('volumeValue');
  var countdownSecondsEl = document.getElementById('countdownSeconds');
  var yoloDeviceEl = document.getElementById('yoloDevice');
  var yoloWarnEl = document.getElementById('yoloRestartWarn');
  var noIGpuEl = document.getElementById('yoloNoIGpuNote');
  var noGpuEl = document.getElementById('yoloNoGpuNote');
  var gpuHintEl = document.getElementById('yoloGpuHint');
  var savedYoloDevice = CFG.defaultDevice;
  var deviceOrder = CFG.deviceOrder;
  var deviceLabels = Object.assign({}, CFG.deviceLabels);
  var deviceAvailability = {
    cpu: true,
    'cpu-lerp-ema': true,
    igpu: true,
    gpu: true
  };
  var themeGridEl = document.getElementById('themeGrid');
  var selectedTheme = CFG.defaultTheme;

  function updateRestartWarning() {
    if (yoloWarnEl) yoloWarnEl.hidden = (yoloDeviceEl.value === savedYoloDevice);
  }
  yoloDeviceEl.addEventListener('change', updateRestartWarning);

  function renderDeviceOptions(availability, requested, gpuName) {
    deviceAvailability = {
      cpu: true,
      'cpu-lerp-ema': true,
      igpu: availability.igpu !== false,
      gpu: availability.gpu !== false
    };
    deviceLabels.gpu = gpuName ? 'GPU (' + gpuName + ')' : CFG.deviceLabels.gpu;
    if (gpuHintEl) {
      gpuHintEl.textContent = CFG.deviceHintPrefix + (gpuName ? ' ' + gpuName : '') + CFG.deviceHintSuffix;
    }
    yoloDeviceEl.replaceChildren();
    deviceOrder.forEach(function (value) {
      if (!deviceAvailability[value]) return;
      var option = document.createElement('option');
      option.value = value;
      option.textContent = deviceLabels[value];
      yoloDeviceEl.appendChild(option);
    });
    var fallback = deviceAvailability.gpu ? CFG.defaultDevice
        : (deviceAvailability.igpu ? 'igpu' : 'cpu');
    var selected = deviceAvailability[requested] ? requested : fallback;
    yoloDeviceEl.value = selected;
    if (noIGpuEl) noIGpuEl.hidden = deviceAvailability.igpu;
    if (noGpuEl) noGpuEl.hidden = deviceAvailability.gpu;
    savedYoloDevice = selected;
    updateRestartWarning();
  }

  window.app.on('settings:changed', function (data) {
    var settings = data && data.settings;
    if (!settings) return;
    renderDeviceOptions(
        { igpu: settings.igpuAvailable, gpu: settings.gpuAvailable },
        settings.yoloDevice, settings.gpuName);
  });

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

  function renderVolume() {
    volumeValueEl.textContent = Number(masterVolumeEl.value) + '×';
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

    checkboxIds.forEach(function (id) { checkboxes[id].checked = !!settings[id]; });
    masterVolumeEl.value = settings.masterVolume;
    countdownSecondsEl.value = settings.countdownSeconds;
    renderDeviceOptions(
        { igpu: settings.igpuAvailable, gpu: settings.gpuAvailable },
        settings.yoloDevice, settings.gpuName);
    selectedTheme = settings.theme || CFG.defaultTheme;
    renderVolume();
    renderThemeCards(themes);
    document.body.dataset.settingsLoaded = 'true';
  }

  masterVolumeEl.addEventListener('input', renderVolume);

  document.getElementById('selectAllTasks').addEventListener('click', function () {
    setAllTasks(true);
  });
  document.getElementById('clearAllTasks').addEventListener('click', function () {
    setAllTasks(false);
  });

  document.getElementById('openIgnoreWords').addEventListener('click', function () {
    window.app.call('ignoreWords:open');
  });

  document.getElementById('cancel').addEventListener('click', function () {
    window.app.send('settings:close');
  });

  document.getElementById('confirm').addEventListener('click', function () {
    window.app.call('settings:confirm', readSettings());
  });

  loadSettings();
})();
