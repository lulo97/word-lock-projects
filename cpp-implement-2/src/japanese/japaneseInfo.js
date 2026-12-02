// Render readings/translations, auto-speak kanji, bind the three reading Speak
// buttons, and exit on Enter.
(function () {
  'use strict';

  async function loadDetails() {
    var id = Number(new URLSearchParams(window.location.search).get('id'));
    var row = null;
    try {
      row = await window.app.call('japanese:get', { value: String(id) });
    } catch (error) {
      row = null;
    }

    if (!row) {
      window.infoUI.setText('kanji', 'Word not found');
      window.app.reveal();
      return;
    }

    ['id', 'kanji', 'hiragana', 'katakana', 'romaji', 'meaning_en'].forEach(function (key) {
      window.infoUI.setText(key, row[key]);
    });
    window.infoUI.setText('part_of_speech', row.part_of_speech || 'unknown');
    window.infoUI.setSvgIcon(row.svg_icon, 'svg_icon_frame', 'svg_icon');

    var examples = row.examples || [];
    var english = row.examples_en || [];
    var vietnamese = row.examples_vi || [];
    var rows = examples.map(function (text, index) {
      return { text: text, subs: [english[index], vietnamese[index]] };
    });
    window.infoUI.renderExamples('examples', rows, 'ja');

    var icon = document.getElementById('svg_icon');
    try { if (icon.src) await icon.decode();
    } catch (e) {}
    window.app.reveal();

    // Speak after the first paint, so audio work can't delay it.
    setTimeout(function () {
      window.speakUI.speak(row.kanji, 'ja', document.getElementById('speak-kanji'),
        { userInitiated: false });
    }, window.appConfig.app.infoAutoSpeakMs);
  }

  window.speakUI.bindSpeakButton('speak-kanji', function () {
    return document.getElementById('kanji').textContent;
  }, 'ja');
  window.speakUI.bindSpeakButton('speak-hiragana', function () {
    return document.getElementById('hiragana').textContent;
  }, 'ja');
  window.speakUI.bindSpeakButton('speak-katakana', function () {
    return document.getElementById('katakana').textContent;
  }, 'ja');

  window.app.onCloseRequest(() => window.app.exitTask());

  window.addEventListener('keydown', function (event) {
    if (event.key === 'Enter') {
      event.preventDefault();
      window.app.exitTask();
    }
  });

  loadDetails();
})();
