// Select the dumbbell pose backend.
// CPU Lerp EMA always requires the shared YOLO tracker.
(function () {
  'use strict';

  var CFG = window.appConfig;
  var BACKEND = CFG.dumbbell.backend;

  var mock = window.__POMODOROLOCKCPP_DUMBBELL_MOCK__ === true ||
      window.location.search.indexOf(CFG.app.mockQuery) !== -1;

  var createMediapipe = window.DumbbellPose.createPoseTracker;
  var createYolo = window.WorkoutPose.createYoloTracker;

  window.DumbbellPose.createPoseTracker = async function () {
    // Preserve the existing synthetic MediaPipe test path.
    if (mock) {
      return createMediapipe();
    }

    var preferredDevice = await window.WorkoutPose.getPreferredDevice();
    var forceYolo = preferredDevice === CFG.yolo.devices.cpuLerpEma;

    if (BACKEND === CFG.dumbbell.yoloBackend || forceYolo) {
      return createYolo();
    }

    return createMediapipe();
  };
})();
