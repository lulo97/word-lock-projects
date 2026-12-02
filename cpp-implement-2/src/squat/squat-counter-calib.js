(function () {
  'use strict';
  var C = window.SquatPose.Counter;
  var cfg = C._cfg;
  var H = C._helpers;

  C.prototype.finishCalibration = function () {
    var shoulderCount = this.samples.shoulders.length;
    var hipCount = this.samples.hips.length;
    if (shoulderCount >= cfg.MIN_CALIBRATION_SAMPLES) this.baselines.shoulders = H.median(this.samples.shoulders);
    if (hipCount >= cfg.MIN_CALIBRATION_SAMPLES) this.baselines.hips = H.median(this.samples.hips);
    // Prefer hips when they were consistently visible during calibration.
    if (hipCount >= cfg.CALIBRATION_FRAMES * cfg.CALIBRATION_VISIBILITY_RATIO) {
      this.primaryAnchor = 'hips';
    } else if (shoulderCount >= cfg.CALIBRATION_FRAMES * cfg.CALIBRATION_VISIBILITY_RATIO) {
      this.primaryAnchor = 'shoulders';
    } else if (hipCount >= shoulderCount && hipCount >= cfg.MIN_CALIBRATION_SAMPLES) {
      this.primaryAnchor = 'hips';
    } else if (shoulderCount >= cfg.MIN_CALIBRATION_SAMPLES) {
      this.primaryAnchor = 'shoulders';
    } else {
      return false;
    }
    this.calibrated = true;
    this.stage = 'UP';
    console.log('Squat calibration complete:', this.primaryAnchor);
    return true;
  };
})();
