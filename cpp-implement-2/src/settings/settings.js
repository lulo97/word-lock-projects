// Settings screen: load persisted values from the host, preview themes live,
// and confirm or cancel through host messages.
(function () {
  'use strict';

  var checkboxIds = [
    'englishWord', 'multipleChoice', 'japaneseWord', 'dumbbellWorkout',
    'squatWorkout', 'japaneseAlphabet', 'chromeFreeze', 'autoStart', 'autoTheme'
  ];
  var taskCheckboxIds = [
    'englishWord', 'multipleChoice', 'japaneseWord', 'dumbbellWorkout',
    'squatWorkout', 'japaneseAlphabet'
  ];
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
  var savedYoloDevice = 'gpu';
  var themeGridEl = document.getElementById('themeGrid');
  var selectedTheme = 'paper';

  function updateRestartWarning() {
    if (yoloWarnEl) yoloWarnEl.hidden = (yoloDeviceEl.value === savedYoloDevice);
  }
  yoloDeviceEl.addEventListener('change', updateRestartWarning);

  window.app.on('settings:changed', function (data) {
    var settings = data && data.settings;
    if (!settings) return;
    var device = ['cpu', 'igpu', 'gpu'].indexOf(settings.yoloDevice) >= 0
        ? settings.yoloDevice
        : 'gpu';
    savedYoloDevice = device;
    yoloDeviceEl.value = device;
    updateRestartWarning();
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
    yoloDeviceEl.value = ['cpu', 'igpu', 'gpu'].indexOf(settings.yoloDevice) >= 0
        ? settings.yoloDevice
        : 'gpu';
    savedYoloDevice = yoloDeviceEl.value;
    updateRestartWarning();
    selectedTheme = settings.theme || 'paper';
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
