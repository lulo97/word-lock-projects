// Dumbbell workout: independent 10-rep counters, aspect-corrected overlay,
// camera + pose lifecycle, and a synthetic pose hook for tests.
(function () {
  'use strict';

  var RepCounter = window.DumbbellPose.RepCounter;
  var drawArms = window.DumbbellPose.drawArms;
  var createPoseTracker = window.DumbbellPose.createPoseTracker;

  var TARGET_REPS = 10;
  var SIDES = ['left', 'right'];
  var SEG_ON = 'ui-seg is-on';
  var SEG_OFF = 'ui-seg';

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
  var mockMode = window.__WORDLOCK_DUMBBELL_MOCK__ === true ||
      window.location.search.indexOf('mock=1') !== -1;
  var gpuInfoTimer = null;

  function updateGpuInfo() {
    if (!window.app || !window.app.call) return;
    window.app.call('gpu:info').then(function (info) {
      if (finished) return;
      if (!info || !info.available) {
        gpuInfoEl.textContent = 'GPU: unavailable';
        vramInfoEl.textContent = 'VRAM: unavailable';
        return;
      }
      gpuInfoEl.textContent = 'GPU: ' + (info.name || 'unknown GPU');
      if (typeof info.usedMb === 'number' && typeof info.totalMb === 'number') {
        vramInfoEl.textContent = 'VRAM: ' + info.usedMb.toFixed(0) + ' / ' +
            info.totalMb.toFixed(0) + ' MB';
      } else if (typeof info.totalMb === 'number') {
        vramInfoEl.textContent = 'VRAM: ' + info.totalMb.toFixed(0) + ' MB';
      } else {
        vramInfoEl.textContent = 'VRAM: unavailable';
      }
    }).catch(function () {
      gpuInfoEl.textContent = 'GPU: unavailable';
      vramInfoEl.textContent = 'VRAM: unavailable';
    });
  }

  function installMockVideo() {
    Object.defineProperty(videoEl, 'videoWidth', {
      configurable: true, get: function () { return 640; }
    });
    Object.defineProperty(videoEl, 'videoHeight', {
      configurable: true, get: function () { return 640; }
    });
    Object.defineProperty(videoEl, 'readyState', {
      configurable: true, get: function () { return 4; }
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
    arms.left.update(result.left ? result.left.angle : null, now);
    arms.right.update(result.right ? result.right.angle : null, now);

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
    setTimeout(function () { window.app.exitTask(); }, 300);
  }

  function stop() {
    finished = true;
    if (gpuInfoTimer) {
      clearInterval(gpuInfoTimer);
      gpuInfoTimer = null;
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

    if (mockMode) {
      gpuInfoEl.textContent = 'GPU: unavailable (mock)';
      vramInfoEl.textContent = 'VRAM: unavailable (mock)';
      installMockVideo();
    } else {
      updateGpuInfo();
      gpuInfoTimer = setInterval(updateGpuInfo, 2000);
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
