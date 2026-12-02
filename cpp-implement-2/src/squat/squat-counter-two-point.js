(function () {
  'use strict';

  var C = window.SquatPose.Counter;
  var cfg = C._cfg;
  var H = C._helpers;

  // Public entry point. The shared holder/debounce logic below is used by
  // both methods; only the measurement of "down" differs.
  C.prototype.update = function (kpts, now) {
    if (this.method === cfg.TWO_POINT_METHOD) this.updateTwoPoints(kpts, now);
    else this.updateFourPoints(kpts, now);
  };

  // New two-point method: only shoulders 5/6, compared against fixed lines.
  // delta here is the absolute shoulder y drawn on the overlay, so the dot
  // the user sees crossing a line is the exact value being tested.
  C.prototype.updateTwoPoints = function (kpts, now) {
    var shoulders = kpts && kpts.length >= cfg.TWO_POINT_MIN_KEYPOINTS
        ? H.midpoint(kpts, cfg.SHOULDERS[0], cfg.SHOULDERS[1]) : null;

    if (!shoulders) {
      this.visible = false;
      this.resetPending();
      return;
    }
    this.visible = true;
    this.currentAnchor = 'shoulders';

    this.history.push(shoulders.y);
    if (this.history.length > cfg.HISTORY_SIZE) this.history.shift();
    this.delta = H.median(this.history);

    if (this.stage === 'UP') {
      if (this.delta >= this.downLine) this.confirmStage('DOWN', now);
      else this.resetPending();
    } else if (this.stage === 'DOWN') {
      if (this.delta <= this.upLine) this.confirmStage('UP', now);
      else this.resetPending();
    }
  };
})();
