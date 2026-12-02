(function () {
  'use strict';

  var C = window.SquatPose.Counter;
  var cfg = C._cfg;
  var H = C._helpers;

  // Original four-point method: shoulder/hip midpoints, calibrated baseline,
  // relative displacement. Kept unchanged so switching back is lossless.
  C.prototype.updateFourPoints = function (kpts, now) {
    if (!kpts || kpts.length < cfg.FOUR_POINT_MIN_KEYPOINTS) {
      this.visible = false;
      this.resetPending();
      return;
    }

    // COCO keypoints: shoulder and hip indices come from config.
    var shoulders = H.midpoint(kpts, cfg.SHOULDERS[0], cfg.SHOULDERS[1]);
    var hips = H.midpoint(kpts, cfg.HIPS[0], cfg.HIPS[1]);

    if (!shoulders && !hips) {
      this.visible = false;
      this.resetPending();
      return;
    }

    this.visible = true;

    // -------------------------
    // CALIBRATION PHASE
    // -------------------------
    if (!this.calibrated) {
      this.calibrationCount++;
      if (shoulders) this.samples.shoulders.push(shoulders.y);
      if (hips) this.samples.hips.push(hips.y);
      if (this.calibrationCount >= cfg.CALIBRATION_FRAMES) this.finishCalibration();
      return;
    }

    // -------------------------
    // SELECT BODY ANCHOR
    // -------------------------
    var anchor;
    var point;
    if (this.primaryAnchor === 'hips' && hips && this.baselines.hips !== null) {
      anchor = 'hips';
      point = hips;
    } else if (shoulders && this.baselines.shoulders !== null) {
      // Fallback to shoulders when hips leave the camera frame.
      anchor = 'shoulders';
      point = shoulders;
    } else if (hips && this.baselines.hips !== null) {
      anchor = 'hips';
      point = hips;
    } else {
      this.visible = false;
      return;
    }
    this.currentAnchor = anchor;

    // -------------------------
    // MOVEMENT MEASUREMENT
    // -------------------------
    // Positive delta means moving downward in image coordinates.
    var rawDelta = point.y - this.baselines[anchor];
    this.history.push(rawDelta);
    if (this.history.length > cfg.HISTORY_SIZE) this.history.shift();
    // Median filtering removes sudden detection noise.
    this.delta = H.median(this.history);

    // -------------------------
    // STAGE DETECTION
    // -------------------------
    if (this.stage === 'UP') {
      if (this.delta >= cfg.DOWN_THRESHOLD) this.confirmStage('DOWN', now);
      else this.resetPending();
    } else if (this.stage === 'DOWN') {
      if (this.delta <= cfg.UP_THRESHOLD) this.confirmStage('UP', now);
      else this.resetPending();
    }
  };
})();
