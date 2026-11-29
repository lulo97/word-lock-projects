// Shared pose helpers used by both workout screens (dumbbell and squat).
// Loaded before yolo-tracker.js and the task-specific scripts.
(function () {
  'use strict';

  function calculateAngle(a, b, c) {
    var ba = [a.x - b.x, a.y - b.y];
    var bc = [c.x - b.x, c.y - b.y];
    var denom = Math.hypot(ba[0], ba[1]) * Math.hypot(bc[0], bc[1]);
    if (!denom) return 0;
    var cos = Math.max(-1, Math.min(1, (ba[0] * bc[0] + ba[1] * bc[1]) / denom));
    return (Math.acos(cos) * 180) / Math.PI;
  }

  window.WorkoutPose = window.WorkoutPose || {};
  window.WorkoutPose.calculateAngle = calculateAngle;
})();
