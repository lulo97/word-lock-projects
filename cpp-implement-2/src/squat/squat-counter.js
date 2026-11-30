// Squat rep counting. Both methods use the COCO keypoints from YOLO11-Pose,
// normalized to the video dimensions:
//   'two-points'  - shoulders 5/6 compared with fixed DOWN / UP lines (default)
//   'four-points' - original torso displacement baseline with hip fallback
// Switching methods only requires editing COUNT_METHOD below; squat.js reads
// counter.method so its drawing and labels follow the same switch.
(function () {
  'use strict';

  // =========================
  // METHOD SELECT (one-line switch)
  // =========================
  // Change 'two-points' to 'four-points' to restore the original counter.
  var COUNT_METHOD = 'two-points';

  // =========================
  // CONFIGURATION
  // =========================

  var KP_CONF = 0.4;
  var CALIBRATION_FRAMES = 30;

  // Movement thresholds, measured as a fraction of video height.
  var DOWN_THRESHOLD = 0.045;
  var UP_THRESHOLD = 0.020;

  // Two-point lines, in normalized video coordinates. Exposed on the counter
  // so the lines drawn on the overlay are the exact values being compared.
  var DOWN_LINE = 0.55;   // shoulders below this -> DOWN
  var UP_LINE = 0.45;     // shoulders above this -> UP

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
    this.method = COUNT_METHOD === 'four-points' ? 'four-points' : 'two-points';

    this.reps = 0;
    // The two-point method needs no calibration: its lines are fixed.
    this.stage = this.method === 'two-points' ? 'UP' : 'CALIBRATING';
    this.calibrated = this.method === 'two-points';
    this.visible = false;
    this.calibrationCount = 0;

    this.samples = { shoulders: [], hips: [] };
    this.baselines = { shoulders: null, hips: null };

    this.primaryAnchor = this.method === 'two-points' ? 'shoulders' : null;
    this.currentAnchor = this.method === 'two-points' ? 'shoulders' : null;

    this.history = [];
    this.delta = 0;

    this.pendingStage = null;
    this.pendingSince = null;
    this.lastRepAt = 0;

    if (this.method === 'two-points') {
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

  // Public entry point. The shared holder/debounce logic below is used by
  // both methods; only the measurement of "down" differs.
  SquatCounter.prototype.update = function (kpts, now) {
    if (this.method === 'two-points') this.updateTwoPoints(kpts, now);
    else this.updateFourPoints(kpts, now);
  };

  // Original four-point method: shoulder/hip midpoints, calibrated baseline,
  // relative displacement. Kept unchanged so switching back is lossless.
  SquatCounter.prototype.updateFourPoints = function (kpts, now) {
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

  // New two-point method: only shoulders 5/6, compared against fixed lines.
  // delta here is the absolute shoulder y drawn on the overlay, so the dot
  // the user sees crossing a line is the exact value being tested.
  SquatCounter.prototype.updateTwoPoints = function (kpts, now) {
    var shoulders = kpts && kpts.length >= 7 ? midpoint(kpts, 5, 6) : null;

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
