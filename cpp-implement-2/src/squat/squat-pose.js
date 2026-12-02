(function () {
  'use strict';
  var S = window.SquatApp;

  S.processPose = function (result, now) {
    var kpts = result ? result.keypoints : null;
    if (S.cpuLerpEmaActive) {
      if (Array.isArray(kpts)) {
        // Smooth actual landmark coordinates for the squat counter.
        kpts = S.squatPointEma.update(kpts);
        // Give the overlay a new target.
        S.squatPointLerp.update(kpts, now);
      } else {
        // Do not keep drawing stale landmarks after losing the person.
        S.squatPointEma.reset();
        S.squatPointLerp.clear();
      }
    }
    // Rep counting happens only once per new inference result.
    var repsBefore = S.counter.reps;
    S.counter.update(kpts, now);
    for (var rep = repsBefore; rep < S.counter.reps; rep++) {
      window.WorkoutPose.showCaloriePopup();
      window.app.send('task:log', { task: 'squat' });
    }
    // Existing drawing remains unchanged for non-EMA modes.
    if (!S.cpuLerpEmaActive) S.drawPose(kpts);
    S.renderUI();
    if (S.counter.done) S.complete();
  };

  S.drawInterpolatedSquat = function () {
    if (S.finished) return;
    if (S.cpuLerpEmaActive) {
      var displayedPoints = S.squatPointLerp.sample(performance.now());
      // drawPose already handles missing keypoints.
      S.drawPose(displayedPoints);
    }
    requestAnimationFrame(S.drawInterpolatedSquat);
  };

  // Synthetic keypoints let tests drive the counter without a camera/model.
  window.__squatTest = {
    feedPose: function (kpts, now) {
      if (S.finished) return;
      S.testPaused = true;
      S.processPose({ keypoints: kpts }, now == null ? performance.now() : now);
    }
  };

  S.poseLoop = function () {
    if (S.finished) return;
    var throttleNow = performance.now();
    var inferenceDue = S.mockMode || throttleNow - S.lastInferenceTime >= S.INFER_INTERVAL_MS;
    if (!S.testPaused && S.pose && !S.busy && inferenceDue &&
        S.videoEl.readyState >= 2 && S.videoEl.currentTime !== S.lastVideoTime) {
      S.lastVideoTime = S.videoEl.currentTime;
      S.lastInferenceTime = throttleNow;
      S.busy = true;
      var now = S.clockNow();
      window.WorkoutPose.detectTimed(S.pose, S.videoEl, now)
        .then(function (r) {
          if (!S.finished && S.pose) {
            var processNow = S.mockMode ? now : r.arrived;
            S.processPose(r.result, processNow);
            S.poseInfoEl.textContent = 'Pose: ' + (S.pose.device || 'ready') + ' · infer ' + r.inferMs + ' ms';
          }
        })
        .catch(function (error) { console.error('YOLO error:', error); S.statusEl.textContent = 'Detection error: ' + error.message; })
        .then(function () { S.busy = false; });
    }
    requestAnimationFrame(S.poseLoop);
  };
})();
