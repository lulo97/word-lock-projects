// Load the selected word, render examples, auto-speak the word, and exit on Enter.
(function () {
  'use strict';

  async function loadDetails() {
    var id = Number(new URLSearchParams(window.location.search).get('id'));
    var row = null;
    try {
      row = await window.app.call('word:get', { value: String(id) });
    } catch (error) {
      row = null;
    }

    if (!row) {
      window.infoUI.setText('word', 'Word not found');
      window.app.reveal();
      return;
    }

    window.infoUI.setText('id', row.id);
    window.infoUI.setText('word', row.word);
    window.infoUI.setText('meaning_vi', row.meaning_vi);
    window.infoUI.setText('part_of_speech', row.part_of_speech || 'unknown');
    window.infoUI.setSvgIcon(row.svg_icon, 'svg_icon_frame', 'svg_icon');

    var examples = row.examples || [];
    var translations = row.examples_vi || [];
    var rows = examples.map(function (text, index) {
      return { text: text, subs: [translations[index]] };
    });
    window.infoUI.renderExamples('examples', rows, 'en');

    var icon = document.getElementById('svg_icon');
    try { if (icon.src) await icon.decode();
    } catch (e) {}
    window.app.reveal();

    // Speak after the first paint, so audio work can't delay it.
    setTimeout(function () {
      window.speakUI.speak(row.word, 'en', document.getElementById('speak-word'),
        { userInitiated: false });
    }, window.appConfig.app.infoAutoSpeakMs);
  }

  window.speakUI.bindSpeakButton('speak-word', function () {
    return document.getElementById('word').textContent;
  }, 'en');

  window.app.onCloseRequest(() => window.app.exitTask());

  window.addEventListener('keydown', function (event) {
    if (event.key === 'Enter') {
      event.preventDefault();
      window.app.exitTask();
    }
  });

  loadDetails();
})();
