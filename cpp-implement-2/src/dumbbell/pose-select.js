// Selects the configured pose backend. Change it in src/config/webview_config.cpp.
(function () {
  'use strict';

  var BACKEND = window.appConfig.dumbbell.backend;

  var mock = window.__POMODOROLOCKCPP_DUMBBELL_MOCK__ === true ||
      window.location.search.indexOf(window.appConfig.app.mockQuery) !== -1;
  var createMediapipe = window.DumbbellPose.createPoseTracker;  // set by pose-tracker.js
  var createYolo = window.WorkoutPose.createYoloTracker;

  window.DumbbellPose.createPoseTracker = function () {
    // Tests use the synthetic MediaPipe mock, so keep that path for them.
    var cfg = window.appConfig.dumbbell;
    if (BACKEND === cfg.yoloBackend && !mock) return createYolo();
    return createMediapipe();
  };
})();
