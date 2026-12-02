(function () {
  'use strict';
  var S = window.SquatApp;

  S.buildProgress = function () {
    S.barEl.replaceChildren();
    S.segments = [];
    for (var i = 0; i < S.TARGET_REPS; i++) {
      var segment = document.createElement('span');
      segment.className = S.WORKOUT.segOff;
      S.barEl.appendChild(segment);
      S.segments.push(segment);
    }
  };

  S.updateProgress = function () {
    S.countEl.textContent = S.counter.reps + ' / ' + S.TARGET_REPS;
    S.repsEl.textContent = S.counter.reps + ' / ' + S.TARGET_REPS;
    S.segments.forEach(function (segment, index) {
      segment.className = index < S.counter.reps ? S.WORKOUT.segOn : S.WORKOUT.segOff;
    });
    S.panelEl.classList.toggle('is-done', S.counter.done);
  };

  S.renderUI = function () {
    S.updateProgress();
    if (!S.counter.calibrated) {
      S.stageEl.textContent = 'Stage: CALIBRATING (' + S.counter.calibrationCount + '/' + S.CALIBRATION_FRAMES + ')';
      S.statusEl.textContent = 'Stand upright and remain still.';
    } else if (!S.counter.visible) {
      S.stageEl.textContent = 'Stage: PERSON NOT DETECTED';
      S.statusEl.textContent = 'Keep your shoulders visible to the camera.';
    } else {
      S.stageEl.textContent = 'Stage: ' + S.counter.stage;
      S.statusEl.textContent = 'Upper-body tracking active.';
    }
    S.anchorEl.textContent = 'Tracking: ' + (S.counter.currentAnchor || S.counter.primaryAnchor || 'waiting');
    if (S.counter.method === S.SQUAT.twoPointMethod) {
      // delta is the absolute shoulder y being compared with the drawn lines.
      S.movementEl.textContent = 'Shoulder Y: ' + S.counter.delta.toFixed(2) +
          ' (DOWN ' + S.counter.downLine.toFixed(2) + ' / UP ' + S.counter.upLine.toFixed(2) + ')';
    } else {
      S.movementEl.textContent = 'Movement: ' + (S.counter.delta * 100).toFixed(1) + '%';
    }
    if (S.counter.done) {
      S.doneEl.classList.remove('hidden');
      S.statusEl.textContent = 'All squat repetitions completed!';
    }
  };
})();
