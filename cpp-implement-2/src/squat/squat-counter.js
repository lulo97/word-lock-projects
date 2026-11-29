// Squat rep counting from upper-body torso displacement. Keypoint indices
// follow the COCO convention used by YOLO11-Pose; coordinates are normalized
// to the video dimensions.
(function () {
  'use strict';

  // =========================
  // CONFIGURATION
  // =========================

  var KP_CONF = 0.4;
  var CALIBRATION_FRAMES = 30;

  // Movement thresholds, measured as a fraction of video height.
  var DOWN_THRESHOLD = 0.045;
  var UP_THRESHOLD = 0.020;

  var HOLD_MS = 180;
  var MIN_REP_MS = 700;
  var HISTORY_SIZE = 5;


  // =========================
  // HELPERS
  // =========================

  function median(values) {
    if (!values.length) return null;
    var sorted = values.slice().sort(function (a, b) { return a - b; });
    return sorted[Math.floor(sorted.length / 2)];
  }

  function midpoint(kpts, indexA, indexB) {
    if (!kpts || !kpts[indexA] || !kpts[indexB]) return null;
    var a = kpts[indexA];
    var b = kpts[indexB];
    if (a.c < KP_CONF || b.c < KP_CONF) return null;
    return {
      x: (a.x + b.x) / 2,
      y: (a.y + b.y) / 2
    };
  }


  // =========================
  // SQUAT COUNTER
  // =========================

  function SquatCounter(target) {
    this.target = target == null ? 10 : target;

    this.reps = 0;
    this.stage = 'CALIBRATING';
    this.calibrated = false;
    this.visible = false;
    this.calibrationCount = 0;

    this.samples = { shoulders: [], hips: [] };
    this.baselines = { shoulders: null, hips: null };

    this.primaryAnchor = null;
    this.currentAnchor = null;

    this.history = [];
    this.delta = 0;

    this.pendingStage = null;
    this.pendingSince = null;
    this.lastRepAt = 0;
  }


  // =========================
  // CALIBRATION
  // =========================

  SquatCounter.prototype.finishCalibration = function () {
    var shoulderCount = this.samples.shoulders.length;
    var hipCount = this.samples.hips.length;

    if (shoulderCount >= 10) {
      this.baselines.shoulders = median(this.samples.shoulders);
    }
    if (hipCount >= 10) {
      this.baselines.hips = median(this.samples.hips);
    }

    // Prefer hips when they were consistently visible during calibration.
    if (hipCount >= CALIBRATION_FRAMES * 0.6) {
      this.primaryAnchor = 'hips';
    } else if (shoulderCount >= CALIBRATION_FRAMES * 0.6) {
      this.primaryAnchor = 'shoulders';
    } else if (hipCount >= shoulderCount && hipCount >= 10) {
      this.primaryAnchor = 'hips';
    } else if (shoulderCount >= 10) {
      this.primaryAnchor = 'shoulders';
    } else {
      return false;
    }

    this.calibrated = true;
    this.stage = 'UP';

    console.log('Squat calibration complete:', this.primaryAnchor);
    return true;
  };


  // =========================
  // UPDATE
  // =========================

  SquatCounter.prototype.update = function (kpts, now) {
    if (!kpts || kpts.length < 13) {
      this.visible = false;
      this.resetPending();
      return;
    }

    // COCO keypoints: shoulders 5/6, hips 11/12.
    var shoulders = midpoint(kpts, 5, 6);
    var hips = midpoint(kpts, 11, 12);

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

      if (this.calibrationCount >= CALIBRATION_FRAMES) {
        this.finishCalibration();
      }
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
    if (this.history.length > HISTORY_SIZE) this.history.shift();

    // Median filtering removes sudden detection noise.
    this.delta = median(this.history);

    // -------------------------
    // STAGE DETECTION
    // -------------------------

    if (this.stage === 'UP') {
      if (this.delta >= DOWN_THRESHOLD) this.confirmStage('DOWN', now);
      else this.resetPending();
    } else if (this.stage === 'DOWN') {
      if (this.delta <= UP_THRESHOLD) this.confirmStage('UP', now);
      else this.resetPending();
    }
  };


  // =========================
  // DEBOUNCE
  // =========================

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

  SquatCounter.prototype.resetPending = function () {
    this.pendingStage = null;
    this.pendingSince = null;
  };

  Object.defineProperty(SquatCounter.prototype, 'done', {
    get: function () { return this.reps >= this.target; }
  });

  window.SquatPose = { Counter: SquatCounter };
})();
