(function () {
  'use strict';
  const $ = (id) => document.getElementById(id);
  const S = window.KanaScore;
  let kana = null, pad = null, scores = [], finalScore = null, leaving = false;

  function say(text, state) {
    const el = $('feedback');
    el.textContent = text;
    if (state) el.dataset.state = state; else delete el.dataset.state;
  }

  function refresh(msg, state) {        // updates score chip, green border and message
    const avg = scores.length ? Math.round(scores.reduce((a, b) => a + b, 0) / scores.length) : 0;
    const shown = finalScore !== null ? finalScore : avg;
    $('score').textContent = shown + '%';
    if (scores.length) $('score-chip').dataset.state = shown >= S.PASS ? 'ok' : 'bad';
    else delete $('score-chip').dataset.state;
    $('pad-wrap').classList.toggle('is-done', finalScore !== null && finalScore >= S.PASS);
    say(msg || `Stroke ${scores.length + 1} of ${pad.ref.length}`, state);
  }

  // Called by the pad on mouse release. Return true to keep the stroke.
  function onStroke(pts) {
    const i = scores.length;
    const r = i < pad.ref.length ? S.checkStroke(pts, pad.ref[i].pts) : null;
    if (!r || !r.ok) {
      const cv = $('pad');
      cv.classList.remove('is-shaking'); void cv.offsetWidth; cv.classList.add('is-shaking');
      refresh(!r ? 'All strokes are drawn. Press Enter, or Undo / Clear.'
                 : r.reversed ? `Stroke ${i + 1}: right shape, wrong direction`
                              : `Stroke ${i + 1}: not quite, try again`, 'bad');
      return false;
    }
    scores.push(r.score);
    if (scores.length < pad.ref.length) {
      refresh(`Nice! Now stroke ${scores.length + 1} of ${pad.ref.length}`, 'ok');
      return true;
    }
    const ov = S.overlap(pad.strokes.concat([pts]), pad.ref.map((s) => s.pts));
    finalScore = S.total(scores, ov);
    const pass = finalScore >= S.PASS;
    refresh(pass ? `Great! ${finalScore}%. Press Enter to finish`
                 : `${finalScore}%: you need ${S.PASS}%. Press Clear and try again`, pass ? 'ok' : 'bad');
    return true;
  }

  function undo() { if (!pad || !scores.length) return; pad.undo(); scores.pop(); finalScore = null; refresh(); }
  function clearAll() { if (!pad) return; pad.clear(); scores = []; finalScore = null; refresh(); }
  function toggleGuide() {
    if (!pad) return;
    pad.setGuide(!pad.guide);
    $('guide').textContent = 'Guide: ' + (pad.guide ? 'on' : 'off');
  }

  async function finish() {
    if (leaving) return;
    if (kana) {
      if (finalScore === null) { refresh('Finish all strokes first', 'bad'); return; }
      if (finalScore < S.PASS) { refresh(`${finalScore}%: you need ${S.PASS}%. Press Clear and try again`, 'bad'); return; }
    }
    leaving = true;
    if (kana) {
      try { await app.call('kana:correct', { idValue: String(kana.id) }); } catch (e) {}
      app.send('task:log', { task: 'alphabet', ref: kana.id });
    }
    app.exitTask();                      // host then shows the countdown
  }

  document.addEventListener('keydown', (e) => {
    if (e.key === 'Enter') { e.preventDefault(); finish(); }
    else if (e.key === 'Backspace' || ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'z')) { e.preventDefault(); undo(); }
    else if (e.key === 'Delete') { e.preventDefault(); clearAll(); }
    else if (e.key.toLowerCase() === 'g') toggleGuide();
  }, true);
  // Buttons must never keep focus, or Enter would click them again.
  document.querySelectorAll('button').forEach((b) => b.addEventListener('mousedown', (e) => e.preventDefault()));

  async function start() {
    try { kana = await app.call('kana:getRandom'); } catch (e) { kana = null; }
    if (!kana) {                         // everything ignored, or DB unavailable
      $('romaji').textContent = '-'; $('example').textContent = '-';
      $('pad-wrap').hidden = true;
      say('Nothing to practise (every character is ignored). Press Enter to exit.');
      app.reveal();
      return;
    }
    $('romaji').textContent = kana.romaji;
    $('example').textContent = `${kana.example_word} (${kana.example_reading}) - ${kana.example_meaning}`;
    pad = new window.KanaPad($('pad'), onStroke);
    pad.setReference(kana.strokes);
    app.on('theme:changed', () => pad.restyle());
    $('undo').onclick = undo; $('clear').onclick = clearAll; $('guide').onclick = toggleGuide;
    refresh();
    app.reveal();                        // lifts the data-loading curtain
  }
  start();
})();
