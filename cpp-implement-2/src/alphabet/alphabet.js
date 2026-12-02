(function () {
  'use strict';
  const A = window.AlphabetTask;
  const $ = A.$;

  function undo() { if (!A.pad || !A.scores.length) return;
  A.pad.undo();
  A.scores.pop();
  A.finalScore = null;
  A.refresh();
  }
  function clearAll() { if (!A.pad) return;
  A.pad.clear();
  A.scores = [];
  A.finalScore = null;
  A.refresh();
  }
  function toggleGuide() {
    if (!A.pad) return;
    A.pad.setGuide(!A.pad.guide);
    $('guide').textContent = 'Guide: ' + (A.pad.guide ? 'on' : 'off');
  }

  async function finish() {
    if (A.leaving) return;
    if (A.unit) {
      if (A.finalScore === null) { A.refresh('Finish all strokes first', 'bad');
      return;
      }
      // Every finished drawing counts as an attempt, regardless of score.
    }
    A.leaving = true;
    if (A.unit) {
      app.send('task:log', { task: 'alphabet', ref: A.unit.id });
    }
    app.exitTask();                      // host then shows the countdown
  }

  document.addEventListener('keydown', (e) => {
    if (e.key === 'Enter') { e.preventDefault();
    finish();
    }
    else if (e.key === 'Backspace' || ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'z')) { e.preventDefault();
    undo();
    }
    else if (e.key === 'Delete') { e.preventDefault();
    clearAll();
    }
    else if (e.key.toLowerCase() === 'g') toggleGuide();
  }, true);
  // Buttons must never keep focus, or Enter would click them again.
  document.querySelectorAll('button').forEach((b) => b.addEventListener('mousedown', (e) => e.preventDefault()));

  async function start() {
    try { A.unit = await app.call('japaneseDrawUnit:getRandom');
    } catch (e) { A.unit = null;
    }
    if (!A.unit) {                         // everything ignored, or DB unavailable
      $('romaji').textContent = '-';
      $('example').textContent = '-';
      $('pad-wrap').hidden = true;
      A.say('Nothing to practise (every character is ignored). Press Enter to exit.');
      app.reveal();
      return;
    }
    $('romaji').textContent = A.unit.romaji;
    $('example').textContent = `${A.unit.example_word} (${A.unit.example_reading}) - ${A.unit.example_meaning}`;
    A.pad = new window.JapaneseDrawUnitPad($('pad'), A.onStroke);
    A.pad.setReference(A.unit.strokes);
    app.on('theme:changed', () => A.pad.restyle());
    $('undo').onclick = undo;
    $('clear').onclick = clearAll;
    $('guide').onclick = toggleGuide;
    app.onCloseRequest(() => {
      if (A.finalScore !== null) finish();   // same as Enter: task:log + exitTask
      else app.send('app:skipInfo');       // not done: plain skip, as today
    });
    A.refresh();
    if (window.__POMODOROLOCKCPP_ALPHABET_AUTO_DONE__) A.finalScore = 100;  // test only
    app.reveal();                        // lifts the data-loading curtain
  }
  start();
})();
