// Elbow-angle rep counting aligned with the Python CPU Lerp EMA reference.
// The Python logic is intentionally simple: stage transitions on threshold
// crossings, and a rep is counted on down->up when angle crosses UP_ANGLE.
(function () {
  'use strict';

  var CFG = window.appConfig;
  var DB = CFG.dumbbell;
  var UP_ANGLE = DB.upAngle;
  var DOWN_ANGLE = DB.downAngle;

  var calculateAngle = window.WorkoutPose.calculateAngle;

  function RepCounter(target) {
    this.target = target == null ? CFG.workout.targetReps : target;
    this.reps = 0;
    this.stage = 'down';
    this.angle = null;
    this.visible = false;
  }

  RepCounter.prototype.update = function (rawAngle) {
    if (rawAngle == null || !Number.isFinite(rawAngle)) {
      this.visible = false;
      this.angle = null;
      return;
    }

    this.visible = true;
    this.angle = rawAngle;

    if (rawAngle > DOWN_ANGLE) {
      this.stage = 'down';
    } else if (rawAngle < UP_ANGLE && this.stage === 'down') {
      this.stage = 'up';
      if (this.reps < this.target) this.reps += 1;
    }
  };

  Object.defineProperty(RepCounter.prototype, 'done', {
    get: function () { return this.reps >= this.target;
    }
  });

  window.DumbbellPose = {
    calculateAngle: calculateAngle,
    RepCounter: RepCounter
  };
})();
