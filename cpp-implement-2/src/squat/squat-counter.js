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

  function median(values) {
    if (!values.length) return null;
    var sorted = values.slice().sort(function (a, b) { return a - b; });
    return sorted[Math.floor(sorted.length / 2)];
  }

  function midpoint(kpts, indexA, indexB) {
    if (!kpts || !kpts[indexA] || !kpts[indexB]) return null;
    var a = kpts[indexA], b = kpts[indexB];
    if (a.c < KP_CONF || b.c < KP_CONF) return null;
    return { x: (a.x + b.x) / 2, y: (a.y + b.y) / 2 };
  }

  function SquatCounter(target) {
    this.target = target == null ? CFG.workout.targetReps : target;
    this.method = COUNT_METHOD === FOUR_POINT_METHOD ? FOUR_POINT_METHOD : TWO_POINT_METHOD;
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
    if (this.method === TWO_POINT_METHOD) { this.downLine = DOWN_LINE;
    this.upLine = UP_LINE;
    }
  }


  SquatCounter.prototype.resetPending = function () { this.pendingStage = null;
  this.pendingSince = null;
  };
  Object.defineProperty(SquatCounter.prototype, 'done', { get: function () { return this.reps >= this.target; } });

  SquatCounter._cfg = {
    TWO_POINT_METHOD: TWO_POINT_METHOD, FOUR_POINT_METHOD: FOUR_POINT_METHOD,
    KP_CONF: KP_CONF, CALIBRATION_FRAMES: CALIBRATION_FRAMES,
    DOWN_THRESHOLD: DOWN_THRESHOLD, UP_THRESHOLD: UP_THRESHOLD,
    HOLD_MS: HOLD_MS, MIN_REP_MS: MIN_REP_MS, HISTORY_SIZE: HISTORY_SIZE,
    MIN_CALIBRATION_SAMPLES: MIN_CALIBRATION_SAMPLES,
    CALIBRATION_VISIBILITY_RATIO: CALIBRATION_VISIBILITY_RATIO,
    FOUR_POINT_MIN_KEYPOINTS: FOUR_POINT_MIN_KEYPOINTS,
    TWO_POINT_MIN_KEYPOINTS: TWO_POINT_MIN_KEYPOINTS,
    SHOULDERS: SHOULDERS, HIPS: HIPS
  };
  SquatCounter._helpers = { median: median, midpoint: midpoint };
  window.SquatPose = { Counter: SquatCounter };
})();
