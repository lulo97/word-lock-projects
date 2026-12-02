// Dumbbell workout: independent 10-rep counters, aspect-corrected overlay,
// camera + pose lifecycle, and a synthetic pose hook for tests.
(function () {
  'use strict';

  window.addEventListener('error', function (event) {
    if (window.__POMODOROLOCKCPP_CPU_LERP_EMA_REFERENCE__ !== true) return;
    var message = event.message || 'Unknown JavaScript error';
    var status = document.getElementById('status');
    if (status) status.textContent = 'JavaScript error: ' + message;
    console.error('[CPU-LERP-EMA] JavaScript error:', event.error || message);
    if (window.app && window.app.send) {
      window.app.send('cpu-lerp-ema:reference-error', { stage: 'javascript', message: message });
    }
  });

  var CFG = window.appConfig;
  var DB = CFG.dumbbell;
  var WORKOUT = CFG.workout;
  function $(id) { return document.getElementById(id);
  }

  var D = window.DumbbellApp = {
    CFG: CFG, DB: DB, WORKOUT: WORKOUT,
    drawArms: window.DumbbellPose.drawArms,
    createPoseTracker: window.DumbbellPose.createPoseTracker,
    TARGET_REPS: WORKOUT.targetReps,
    SIDES: WORKOUT.sides,
    SEG_ON: WORKOUT.segOn,
    SEG_OFF: WORKOUT.segOff,
    $: $,
    videoEl: $('camera'), overlayEl: $('overlay'), statusEl: $('status'),
    poseInfoEl: $('pose-info'), gpuInfoEl: $('gpu-info'), vramInfoEl: $('vram-info'),
    doneEl: $('done'), overallEl: $('overall'),
    EMA_ALPHA: 0.4, LERP_INTERVAL_MS: 100,
    HOLD_RESULTS: Number(DB.holdResults) || 2,
    INFER_FPS: 10
  };
  D.INFER_PERIOD_MS = 1000 / D.INFER_FPS;
  D.pipeline = window.WorkoutPose.Pipeline.createPipeline({
    emaAlpha: D.EMA_ALPHA, lerpIntervalMs: D.LERP_INTERVAL_MS, holdResults: D.HOLD_RESULTS,
    target: D.TARGET_REPS, upAngle: DB.upAngle, downAngle: DB.downAngle
  });
  D.arms = D.pipeline.arms;
  D.cpuLerpEmaActive = false;
  D.latestLerpResult = null;
  D.stream = null;
  D.pose = null;
  D.finished = false;
  D.testPaused = false;
  D.mockMode = window.__POMODOROLOCKCPP_DUMBBELL_MOCK__ === true ||
      window.location.search.indexOf(CFG.app.mockQuery) !== -1;
  D.referenceVideo = String(window.__POMODOROLOCKCPP_DUMBBELL_VIDEO__ || '');
  D.referenceMode = window.__POMODOROLOCKCPP_CPU_LERP_EMA_REFERENCE__ === true || D.referenceVideo.length > 0;
  D.gpuInfo = null;
  D.referenceFrames = [];
  D.referenceFrameIndex = 0;
  D.refSize = null;
  D.lastInferMs = null;
  D.referenceInferredThisFrame = false;

  D.referenceDebug = function (stage, details) {
    if (!D.referenceMode) return;
    var message = '[CPU-LERP-EMA] ' + stage;
    console.log(message, details || '');
    if (D.statusEl) D.statusEl.textContent = message;
    if (window.app && window.app.send) {
      window.app.send('cpu-lerp-ema:reference-debug', {
        stage: stage,
        details: details == null ? '' : String(typeof details === 'string' ? details : JSON.stringify(details))
      });
    }
  };

  D.installMockVideo = function () {
    Object.defineProperty(D.videoEl, 'videoWidth', { configurable: true, get: function () { return WORKOUT.mockVideoSize; } });
    Object.defineProperty(D.videoEl, 'videoHeight', { configurable: true, get: function () { return WORKOUT.mockVideoSize; } });
    Object.defineProperty(D.videoEl, 'readyState', { configurable: true, get: function () { return WORKOUT.mockReadyState; } });
    Object.defineProperty(D.videoEl, 'currentTime', { configurable: true, get: function () { return performance.now() / 1000; } });
    D.videoEl.muted = true;
  };
})();
