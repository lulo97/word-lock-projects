(function () {
  'use strict';
  var CFG = window.appConfig;
  var SQUAT = CFG.squat;
  var HOLD_MS = SQUAT.holdMs;
  var MIN_REP_MS = SQUAT.minRepMs;

  var SquatCounter = window.SquatPose.Counter;
  SquatCounter.prototype.confirmStage = function (candidate, now) {
    if (candidate !== this.pendingStage) {
      this.pendingStage = candidate;
      this.pendingSince = now;
      return;
    }
    if (now - this.pendingSince < HOLD_MS) return;
    this.resetPending();
    if (candidate === 'DOWN') {
      this.stage = 'DOWN';
    } else if (candidate === 'UP') {
      this.stage = 'UP';
      if (now - this.lastRepAt >= MIN_REP_MS && this.reps < this.target) {
        this.reps++;
        this.lastRepAt = now;
        console.log('Squat completed:', this.reps);
        if (this.reps >= this.target) this.stage = 'DONE';
      }
    }
  };
})();
