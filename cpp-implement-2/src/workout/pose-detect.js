// Shared detection timing helper: lerp must start at result arrival time.
(function () {
  'use strict';

  var WorkoutPose = window.WorkoutPose = window.WorkoutPose || {};

  WorkoutPose.detectTimed = function (pose, source, startNow) {
    return Promise.resolve(pose.detect(source, startNow)).then(function (result) {
      var arrived = performance.now();
      return {
        result: result,
        arrived: arrived,
        inferMs: Math.round(arrived - startNow)
      };
    });
  };
})();
