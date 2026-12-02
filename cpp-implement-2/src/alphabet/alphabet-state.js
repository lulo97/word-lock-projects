(function () {
  'use strict';
  const $ = (id) => document.getElementById(id);
  const S = window.JapaneseDrawUnitScore;
  const A = window.AlphabetTask = {
    $: $, S: S, unit: null, pad: null, scores: [], finalScore: null, leaving: false
  };

  A.say = function (text, state) {
    const el = $('feedback');
    el.textContent = text;
    if (state) {
      el.dataset.state = state;
    } else {
      delete el.dataset.state;
    }
  };

  A.refresh = function (msg, state) {        // updates score chip, green border and message
    const avg = A.scores.length ? Math.round(A.scores.reduce((a, b) => a + b, 0) / A.scores.length) : 0;
    const shown = A.finalScore !== null ? A.finalScore : avg;
    $('score').textContent = shown + '%';
    if (A.scores.length) $('score-chip').dataset.state = shown >= S.PASS ? 'ok' : 'bad';
    else delete $('score-chip').dataset.state;
    $('pad-wrap').classList.toggle('is-done', A.finalScore !== null && A.finalScore >= S.PASS);
    A.say(msg || `Stroke ${A.scores.length + 1} of ${A.pad.ref.length}`, state);
  };

  // Called by the pad on mouse release. Return true to keep the stroke.
  A.onStroke = function (pts) {
    const i = A.scores.length;
    const r = i < A.pad.ref.length ? S.checkStroke(pts, A.pad.ref[i].pts) : null;
    if (!r || !r.ok) {
      const cv = $('pad');
      cv.classList.remove('is-shaking');
      void cv.offsetWidth;
      cv.classList.add('is-shaking');
      A.refresh(!r ? 'All strokes are drawn. Press Enter, or Undo / Clear.'
                   : r.reversed ? `Stroke ${i + 1}: right shape, wrong direction`
                                : `Stroke ${i + 1}: not quite, try again`, 'bad');
      return false;
    }
    A.scores.push(r.score);
    if (A.scores.length < A.pad.ref.length) {
      A.refresh(`Nice! Now stroke ${A.scores.length + 1} of ${A.pad.ref.length}`, 'ok');
      return true;
    }
    const ov = S.overlap(A.pad.strokes.concat([pts]), A.pad.ref.map((s) => s.pts));
    A.finalScore = S.total(A.scores, ov);
    const pass = A.finalScore >= S.PASS;
    A.refresh(pass ? `Great! ${A.finalScore}%. Press Enter to finish`
                   : `${A.finalScore}% below ${S.PASS}%. Press Enter to finish anyway`, pass ? 'ok' : 'bad');
    return true;
  };
})();
