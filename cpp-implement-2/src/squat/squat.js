// Squat workout: YOLO11-Pose upper-body tracking, camera/model lifecycle,
// progress UI, and task completion. Counting lives in squat-counter.js.
// All tunables come from window.appConfig; this file reads counter.method so
// drawing and readouts switch with the configured counting method.
(function () {
  'use strict';

  var CFG = window.appConfig;
  var SQUAT = CFG.squat;
  var WORKOUT = CFG.workout;
  var YOLO = CFG.yolo;
  function $(id) { return document.getElementById(id);
  }

  var S = window.SquatApp = {
    CFG: CFG, SQUAT: SQUAT, WORKOUT: WORKOUT, YOLO: YOLO, MOCK: SQUAT.mock, OVERLAY: SQUAT.overlay,
    TARGET_REPS: WORKOUT.targetReps, CALIBRATION_FRAMES: SQUAT.calibrationFrames, COUNTDOWN_MS: SQUAT.countdownMs,
    $: $,
    videoEl: $('camera'), overlayEl: $('overlay'), statusEl: $('status'), poseInfoEl: $('pose-info'),
    repsEl: $('squat-reps'), countEl: $('squat-count'), stageEl: $('squat-stage'),
    anchorEl: $('squat-anchor'), movementEl: $('squat-movement'),
    barEl: $('squat-bar'), panelEl: $('squat-panel'), doneEl: $('done'), countdownEl: $('countdown'),
    gpuInfoEl: $('gpu-info'), vramInfoEl: $('vram-info'),
    counter: new window.SquatPose.Counter(WORKOUT.targetReps),
    EMA_ALPHA: 0.4, LERP_INTERVAL_MS: 100
  };

  S.squatPointEma = window.WorkoutPose.createPointEma(S.EMA_ALPHA, SQUAT.kpConfidence);
  S.squatPointLerp = window.WorkoutPose.createPointLerp(S.LERP_INTERVAL_MS);
  S.cpuLerpEmaActive = false;
  S.stream = null;
  S.pose = null;
  S.finished = false;
  S.busy = false;
  S.testPaused = false;
  S.lastVideoTime = -1;
  S.INFER_INTERVAL_MS = 100;
  S.lastInferenceTime = -Infinity;
  S.gpuInfo = null;
  S.segments = [];
  S.mockMode = window.__POMODOROLOCKCPP_SQUAT_MOCK__ === true ||
      window.location.search.indexOf(CFG.app.mockQuery) !== -1;
  S.mockTimeMs = 0;
  S.mockFrame = 0;
  window.__squatMock = { enabled: S.mockMode, cameraRequested: false, detectCount: 0 };
})();
