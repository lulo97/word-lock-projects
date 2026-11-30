// Dumbbell workout: independent 10-rep counters, aspect-corrected overlay,
// camera + pose lifecycle, and a synthetic pose hook for tests.
(function () {
  'use strict';

  var CFG = window.appConfig;
  var WORKOUT = CFG.workout;
  var RepCounter = window.DumbbellPose.RepCounter;
  var drawArms = window.DumbbellPose.drawArms;
  var createPoseTracker = window.DumbbellPose.createPoseTracker;

  var TARGET_REPS = WORKOUT.targetReps;
  var SIDES = WORKOUT.sides;
  var SEG_ON = WORKOUT.segOn;
  var SEG_OFF = WORKOUT.segOff;

  function $(id) { return document.getElementById(id); }

  var videoEl = $('camera');
  var overlayEl = $('overlay');
  var statusEl = $('status');
  var poseInfoEl = $('pose-info');
  var gpuInfoEl = $('gpu-info');
  var vramInfoEl = $('vram-info');
  var doneEl = $('done');
  var overallEl = $('overall');
  var arms = { left: new RepCounter(TARGET_REPS), right: new RepCounter(TARGET_REPS) };

  var stream = null;
  var pose = null;
  var finished = false;
  var testPaused = false;
  var mockMode = window.__POMODOROLOCKCPP_DUMBBELL_MOCK__ === true ||
      window.location.search.indexOf(CFG.app.mockQuery) !== -1;
  var gpuInfo = null;

  function installMockVideo() {
    Object.defineProperty(videoEl, 'videoWidth', {
      configurable: true, get: function () { return WORKOUT.mockVideoSize; }
    });
    Object.defineProperty(videoEl, 'videoHeight', {
      configurable: true, get: function () { return WORKOUT.mockVideoSize; }
    });
    Object.defineProperty(videoEl, 'readyState', {
      configurable: true, get: function () { return WORKOUT.mockReadyState; }
    });
    Object.defineProperty(videoEl, 'currentTime', {
      configurable: true, get: function () { return performance.now() / 1000; }
    });
    videoEl.muted = true;
  }

  // Tests can drive the rep path even when camera/model assets are unavailable.
  window.__dumbbellTest = {
    feedPose: function (leftAngle, rightAngle, points, now) {
      if (finished) return;
      testPaused = true;
      var arm = function (angle) {
        return angle == null ? null : { angle: angle, points: points || null };
      };
      processPose({ left: arm(leftAngle), right: arm(rightAngle) },
        now == null ? performance.now() : now);
    }
  };

  function processPose(result, now) {
    var leftBefore = arms.left.reps;
    var rightBefore = arms.right.reps;
    arms.left.update(result.left ? result.left.angle : null, now);
    arms.right.update(result.right ? result.right.angle : null, now);

    for (var leftRep = leftBefore; leftRep < arms.left.reps; leftRep++) {
      window.WorkoutPose.showCaloriePopup();
      window.app.send('task:log', { task: 'dumbbell', side: 'left' });
    }
    for (var rightRep = rightBefore; rightRep < arms.right.reps; rightRep++) {
      window.WorkoutPose.showCaloriePopup();
      window.app.send('task:log', { task: 'dumbbell', side: 'right' });
    }

    drawArms(overlayEl, videoEl, result);
    renderReps();

    if (arms.left.done && arms.right.done) complete();
  }

  var lastVideoTime = -1;
  var busy = false;
  function poseLoop() {
    if (finished) return;

    if (!testPaused && pose && !busy && videoEl.readyState >= 2 &&
        videoEl.currentTime !== lastVideoTime) {
      lastVideoTime = videoEl.currentTime;
      busy = true;
      var now = performance.now();
      Promise.resolve(pose.detect(videoEl, now))
        .then(function (result) {
          if (!finished && pose) processPose(result, now);
        })
        .catch(function (error) { console.error(error); })
        .then(function () { busy = false; });
    }
    requestAnimationFrame(poseLoop);
  }

  function buildProgress() {
    SIDES.forEach(function (side) {
      var bar = $(side + '-bar');
      bar.replaceChildren();
      for (var i = 0; i < TARGET_REPS; i++) {
        var segment = document.createElement('span');
        segment.className = SEG_OFF;
        bar.appendChild(segment);
      }
    });
  }

  function renderReps() {
    SIDES.forEach(function (side) {
      var arm = arms[side];
      $(side + '-reps').textContent = arm.reps + ' / ' + TARGET_REPS;
      Array.prototype.forEach.call($(side + '-bar').children, function (segment, index) {
        segment.className = index < arm.reps ? SEG_ON : SEG_OFF;
      });

      var status;
      if (arm.done) status = 'DONE ✔';
      else if (!arm.visible) status = 'ARM HIDDEN';
      else status = String(arm.stage || '...').toUpperCase() + ' · ' + Math.round(arm.angle) + '°';
      $(side + '-stage').textContent = status;
      $('arm-' + side).className = arm.done ? 'ui-panel is-done' : 'ui-panel';
    });

    overallEl.textContent = 'Total ' + (arms.left.reps + arms.right.reps) + ' / ' + (TARGET_REPS * 2);
  }

  function complete() {
    stop();
    renderReps();
    doneEl.classList.remove('hidden');
    setTimeout(function () { window.app.exitTask(); }, CFG.app.completionExitMs);
  }

  function stop() {
    finished = true;
    if (gpuInfo) {
      gpuInfo.stop();
      gpuInfo = null;
    }
    if (pose) pose.close();
    pose = null;
    if (stream) stream.getTracks().forEach(function (track) { track.stop(); });
    stream = null;
    videoEl.srcObject = null;
  }

  async function start() {
    buildProgress();
    renderReps();
    window.app.reveal();   // the layout is static, no need to wait for camera or model

    gpuInfo = window.WorkoutPose.startGpuInfo(gpuInfoEl, vramInfoEl,
        { mock: mockMode });

    if (mockMode) {
      installMockVideo();
    } else {
      if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) {
        statusEl.textContent = 'Camera error: mediaDevices unavailable';
        poseInfoEl.textContent = 'Pose: unavailable';
        return;
      }

      try {
        stream = await navigator.mediaDevices.getUserMedia({ video: true, audio: false });
        if (finished) {
          stream.getTracks().forEach(function (track) { track.stop(); });
          stream = null;
          return;
        }
        videoEl.srcObject = stream;
        await videoEl.play();
      } catch (error) {
        statusEl.textContent = 'Camera error: ' + error.message;
        poseInfoEl.textContent = 'Pose: unavailable';
        return;
      }
    }

    if (finished) return;

    try {
      statusEl.textContent = 'Loading pose model...';
      pose = await createPoseTracker();
      if (finished) {
        pose.close();
        pose = null;
        return;
      }
    } catch (error) {
      statusEl.textContent = 'Pose model error: ' + error.message;
      poseInfoEl.textContent = 'Pose: unavailable';
      return;
    }

    var poseDetails = [];
    if (pose.model) poseDetails.push('model: ' + pose.model);
    if (pose.device) poseDetails.push('device: ' + pose.device);
    poseInfoEl.textContent = 'Pose: ' +
        (poseDetails.length ? poseDetails.join(' · ') : 'ready');

    statusEl.textContent = 'Pose tracker ready';
    requestAnimationFrame(poseLoop);
  }

  if (window.app && window.app.on) window.app.on('app:hide', stop);
  window.addEventListener('pagehide', stop);

  start();
})();
