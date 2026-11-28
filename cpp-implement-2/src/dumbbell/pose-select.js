// Choose the pose backend here. Change ONE line.
(function () {
  'use strict';

  var BACKEND = 'yolo';   // <-- 'yolo' or 'mediapipe'

  var mock = window.__WORDLOCK_DUMBBELL_MOCK__ === true ||
      window.location.search.indexOf('mock=1') !== -1;
  var createMediapipe = window.DumbbellPose.createPoseTracker;  // set by pose-tracker.js
  var createYolo = window.DumbbellPose.createYoloTracker;

  window.DumbbellPose.createPoseTracker = function () {
    // Tests use the synthetic MediaPipe mock, so keep that path for them.
    if (BACKEND === 'yolo' && !mock) return createYolo();
    return createMediapipe();
  };
})();
