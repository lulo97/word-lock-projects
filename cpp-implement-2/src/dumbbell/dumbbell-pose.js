(function () {
  'use strict';
  var D = window.DumbbellApp;
  var arms = D.arms, pipeline = D.pipeline;

  D.processPose = function (result, now) {
    var leftBefore = arms.left.reps;
    var rightBefore = arms.right.reps;
    pipeline.process(result, now, D.cpuLerpEmaActive);
    if (D.cpuLerpEmaActive) D.latestLerpResult = result;
    for (var leftRep = leftBefore; leftRep < arms.left.reps; leftRep++) {
      window.WorkoutPose.showCaloriePopup();
      window.app.send('task:log', { task: 'dumbbell', side: 'left' });
    }
    for (var rightRep = rightBefore; rightRep < arms.right.reps; rightRep++) {
      window.WorkoutPose.showCaloriePopup();
      window.app.send('task:log', { task: 'dumbbell', side: 'right' });
    }
    if (!D.cpuLerpEmaActive) D.drawArms(D.overlayEl, D.videoEl, result);
    D.renderReps();
    if (!D.referenceMode && arms.left.done && arms.right.done) D.complete();
  };

  D.drawInterpolatedArms = function () {
    if (D.finished) return;
    var now = performance.now();
    if (D.cpuLerpEmaActive && D.latestLerpResult) {
      var left = D.latestLerpResult.left ? Object.assign({}, D.latestLerpResult.left) : null;
      var right = D.latestLerpResult.right ? Object.assign({}, D.latestLerpResult.right) : null;
      if (left) left.points = pipeline.sample('left', now);
      if (right) right.points = pipeline.sample('right', now);
      D.drawArms(D.overlayEl, D.videoEl, { left: left, right: right });
    }
    requestAnimationFrame(D.drawInterpolatedArms);
  };

  // Tests can drive the rep path even when camera/model assets are unavailable.
  window.__dumbbellTest = {
    feedPose: function (leftAngle, rightAngle, points, now) {
      if (D.finished) return;
      D.testPaused = true;
      var arm = function (angle) {
        return angle == null ? null : { angle: angle, points: points || null };
      };
      D.processPose({ left: arm(leftAngle), right: arm(rightAngle) },
        now == null ? performance.now() : now);
    }
  };

  var lastVideoTime = -1;
  var busy = false;
  // Match the Python reference: at most one inference every 100 ms.
  var INFER_INTERVAL_MS = 100;
  var lastInferenceTime = -Infinity;
  D.poseLoop = function () {
    if (D.finished) return;
    var now = performance.now();
    var inferenceDue = D.mockMode || now - lastInferenceTime >= INFER_INTERVAL_MS;
    if (!D.testPaused && D.pose && !busy && inferenceDue &&
        D.videoEl.readyState >= 2 &&
        D.videoEl.currentTime !== lastVideoTime) {
      lastVideoTime = D.videoEl.currentTime;
      lastInferenceTime = now;
      busy = true;
      window.WorkoutPose.detectTimed(D.pose, D.videoEl, now)
        .then(function (r) {
          if (!D.finished && D.pose) {
            D.processPose(r.result, r.arrived);
            D.lastInferMs = r.arrived;
            D.poseInfoEl.textContent = 'Pose: ' + (D.pose.device || 'ready') +
              ' · infer ' + r.inferMs + ' ms';
          }
        })
        .catch(function (error) { console.error(error); })
        .then(function () { busy = false; });
    }
    requestAnimationFrame(D.poseLoop);
  };
})();
