// Squat rep counting. Both methods use the COCO keypoints from YOLO11-Pose,
// normalized to the video dimensions. The active method and every threshold
// come from window.appConfig (declared in src/config/webview_config.cpp);
// squat.js reads counter.method so its drawing and labels follow the switch.
(function () {
  'use strict';

  var CFG = window.appConfig;
  var SQUAT = CFG.squat;
  var COUNT_METHOD = SQUAT.countMethod;
  var TWO_POINT_METHOD = SQUAT.twoPointMethod;
  var FOUR_POINT_METHOD = SQUAT.fourPointMethod;
  var KP_CONF = SQUAT.kpConfidence;
  var CALIBRATION_FRAMES = SQUAT.calibrationFrames;
  var DOWN_THRESHOLD = SQUAT.downThreshold;
  var UP_THRESHOLD = SQUAT.upThreshold;
  var DOWN_LINE = SQUAT.downLine;
  var UP_LINE = SQUAT.upLine;
  var HOLD_MS = SQUAT.holdMs;
  var MIN_REP_MS = SQUAT.minRepMs;
  var HISTORY_SIZE = SQUAT.historySize;
  var MIN_CALIBRATION_SAMPLES = SQUAT.minCalibrationSamples;
  var CALIBRATION_VISIBILITY_RATIO = SQUAT.calibrationVisibilityRatio;
  var FOUR_POINT_MIN_KEYPOINTS = SQUAT.fourPointMinKeypoints;
  var TWO_POINT_MIN_KEYPOINTS = SQUAT.twoPointMinKeypoints;
  var SHOULDERS = CFG.yolo.shoulders;
  var HIPS = CFG.yolo.hips;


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
    this.target = target == null ? CFG.workout.targetReps : target;
    this.method = COUNT_METHOD === FOUR_POINT_METHOD
        ? FOUR_POINT_METHOD : TWO_POINT_METHOD;

    this.reps = 0;
    // The two-point method needs no calibration: its lines are fixed.
    this.stage = this.method === TWO_POINT_METHOD ? 'UP' : 'CALIBRATING';
    this.calibrated = this.method === TWO_POINT_METHOD;
    this.visible = false;
    this.calibrationCount = 0;

    this.samples = { shoulders: [], hips: [] };
    this.baselines = { shoulders: null, hips: null };

    this.primaryAnchor = this.method === TWO_POINT_METHOD ? 'shoulders' : null;
    this.currentAnchor = this.method === TWO_POINT_METHOD ? 'shoulders' : null;

    this.history = [];
    this.delta = 0;

    this.pendingStage = null;
    this.pendingSince = null;
    this.lastRepAt = 0;

    if (this.method === TWO_POINT_METHOD) {
      this.downLine = DOWN_LINE;
      this.upLine = UP_LINE;
    }
  }


  // =========================
  // CALIBRATION
  // =========================

  SquatCounter.prototype.finishCalibration = function () {
    var shoulderCount = this.samples.shoulders.length;
    var hipCount = this.samples.hips.length;

    if (shoulderCount >= MIN_CALIBRATION_SAMPLES) {
      this.baselines.shoulders = median(this.samples.shoulders);
    }
    if (hipCount >= MIN_CALIBRATION_SAMPLES) {
      this.baselines.hips = median(this.samples.hips);
    }

    // Prefer hips when they were consistently visible during calibration.
    if (hipCount >= CALIBRATION_FRAMES * CALIBRATION_VISIBILITY_RATIO) {
      this.primaryAnchor = 'hips';
    } else if (shoulderCount >=
               CALIBRATION_FRAMES * CALIBRATION_VISIBILITY_RATIO) {
      this.primaryAnchor = 'shoulders';
    } else if (hipCount >= shoulderCount &&
               hipCount >= MIN_CALIBRATION_SAMPLES) {
      this.primaryAnchor = 'hips';
    } else if (shoulderCount >= MIN_CALIBRATION_SAMPLES) {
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

  // Public entry point. The shared holder/debounce logic below is used by
  // both methods; only the measurement of "down" differs.
  SquatCounter.prototype.update = function (kpts, now) {
    if (this.method === TWO_POINT_METHOD) this.updateTwoPoints(kpts, now);
    else this.updateFourPoints(kpts, now);
  };

  // Original four-point method: shoulder/hip midpoints, calibrated baseline,
  // relative displacement. Kept unchanged so switching back is lossless.
  SquatCounter.prototype.updateFourPoints = function (kpts, now) {
    if (!kpts || kpts.length < FOUR_POINT_MIN_KEYPOINTS) {
      this.visible = false;
      this.resetPending();
      return;
    }

    // COCO keypoints: shoulder and hip indices come from config.
    var shoulders = midpoint(kpts, SHOULDERS[0], SHOULDERS[1]);
    var hips = midpoint(kpts, HIPS[0], HIPS[1]);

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

  // New two-point method: only shoulders 5/6, compared against fixed lines.
  // delta here is the absolute shoulder y drawn on the overlay, so the dot
  // the user sees crossing a line is the exact value being tested.
  SquatCounter.prototype.updateTwoPoints = function (kpts, now) {
    var shoulders = kpts && kpts.length >= TWO_POINT_MIN_KEYPOINTS
        ? midpoint(kpts, SHOULDERS[0], SHOULDERS[1]) : null;

    if (!shoulders) {
      this.visible = false;
      this.resetPending();
      return;
    }
    this.visible = true;
    this.currentAnchor = 'shoulders';

    this.history.push(shoulders.y);
    if (this.history.length > HISTORY_SIZE) this.history.shift();
    this.delta = median(this.history);

    if (this.stage === 'UP') {
      if (this.delta >= this.downLine) this.confirmStage('DOWN', now);
      else this.resetPending();
    } else if (this.stage === 'DOWN') {
      if (this.delta <= this.upLine) this.confirmStage('UP', now);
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
