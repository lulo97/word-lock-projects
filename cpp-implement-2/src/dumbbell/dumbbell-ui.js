(function () {
  'use strict';
  var D = window.DumbbellApp;

  D.buildProgress = function () {
    D.SIDES.forEach(function (side) {
      var bar = D.$(side + '-bar');
      bar.replaceChildren();
      for (var i = 0; i < D.TARGET_REPS; i++) {
        var segment = document.createElement('span');
        segment.className = D.SEG_OFF;
        bar.appendChild(segment);
      }
    });
  };

  D.renderReps = function () {
    D.SIDES.forEach(function (side) {
      var arm = D.arms[side];
      D.$(side + '-reps').textContent = arm.reps + ' / ' + D.TARGET_REPS;
      Array.prototype.forEach.call(D.$(side + '-bar').children, function (segment, index) {
        segment.className = index < arm.reps ? D.SEG_ON : D.SEG_OFF;
      });
      var status;
      if (arm.done) status = 'DONE ✔';
      else if (!arm.visible) status = 'ARM HIDDEN';
      else status = String(arm.stage || '...').toUpperCase() + ' · ' + Math.round(arm.angle) + '°';
      D.$(side + '-stage').textContent = status;
      D.$('arm-' + side).className = arm.done ? 'ui-panel is-done' : 'ui-panel';
    });
    D.overallEl.textContent = 'Total ' + (D.arms.left.reps + D.arms.right.reps) + ' / ' + (D.TARGET_REPS * 2);
  };
})();
