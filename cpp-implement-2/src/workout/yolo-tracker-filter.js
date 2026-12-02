(function () {
  'use strict';
  var CFG = window.appConfig.yolo;

  function OneEuro() {
    this.x = null;
    this.dx = null;
    this.t = null;
  }
  function alpha(cutoff, dt) {
    return 1 / (1 + (1 / (2 * Math.PI * cutoff)) / dt);
  }
  OneEuro.prototype.filter = function (p, t) {
    if (this.x === null) {
      this.x = [p[0], p[1]];
      this.dx = [0, 0];
      this.t = t;
      return this.x.slice();
    }
    var dt = Math.max(t - this.t, CFG.minDeltaSeconds);
    this.t = t;
    var ad = alpha(CFG.derivativeCutoff, dt);
    this.dx = [ad * ((p[0] - this.x[0]) / dt) + (1 - ad) * this.dx[0],
               ad * ((p[1] - this.x[1]) / dt) + (1 - ad) * this.dx[1]];
    var a = alpha(CFG.minCutoff + CFG.beta * Math.hypot(this.dx[0], this.dx[1]), dt);
    this.x = [a * p[0] + (1 - a) * this.x[0], a * p[1] + (1 - a) * this.x[1]];
    return this.x.slice();
  };

  window.WorkoutPose = window.WorkoutPose || {};
  window.WorkoutPose.OneEuro = OneEuro;
})();
