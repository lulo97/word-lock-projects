// Dumbbell workout: independent 10-rep counters, aspect-corrected overlay,
// camera + pose lifecycle, and a synthetic pose hook for tests.
(function () {
  'use strict';

  window.addEventListener('error', function (event) {
    if (window.__POMODOROLOCKCPP_CPU_LERP_EMA_REFERENCE__ !== true) return;
    var message = event.message || 'Unknown JavaScript error';
    var status = document.getElementById('status');
    if (status) status.textContent = 'JavaScript error: ' + message;
    console.error('[CPU-LERP-EMA] JavaScript error:', event.error || message);
    if (window.app && window.app.send) {
      window.app.send('cpu-lerp-ema:reference-error', { stage: 'javascript', message: message });
    }
  });

  var CFG = window.appConfig;
  var DB = CFG.dumbbell;
  var WORKOUT = CFG.workout;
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
  // CPU Lerp EMA settings - match Python reference.
  var EMA_ALPHA = 0.4;
  var LERP_INTERVAL_MS = 100;
  var HOLD_RESULTS = Number(DB.holdResults) || 2;
  var INFER_FPS = 10;
  var INFER_PERIOD_MS = 1000 / INFER_FPS;

  var pipeline = window.WorkoutPose.Pipeline.createPipeline({
    emaAlpha: EMA_ALPHA,
    lerpIntervalMs: LERP_INTERVAL_MS,
    holdResults: HOLD_RESULTS,
    target: TARGET_REPS,
    upAngle: DB.upAngle,
    downAngle: DB.downAngle
  });
  var arms = pipeline.arms;

  var cpuLerpEmaActive = false;
  var latestLerpResult = null;

  var stream = null;
  var pose = null;
  var finished = false;
  var testPaused = false;
  var mockMode = window.__POMODOROLOCKCPP_DUMBBELL_MOCK__ === true ||
      window.location.search.indexOf(CFG.app.mockQuery) !== -1;
  var referenceVideo = String(window.__POMODOROLOCKCPP_DUMBBELL_VIDEO__ || '');
  var referenceMode = window.__POMODOROLOCKCPP_CPU_LERP_EMA_REFERENCE__ === true ||
      referenceVideo.length > 0;
  var gpuInfo = null;
  var referenceFrames = [];
  var referenceFrameIndex = 0;
  var refSize = null;
  var referenceNextInferMs = 0;
  var lastInferMs = null;
  var referenceInferredThisFrame = false;

  function referenceDebug(stage, details) {
    if (!referenceMode) return;
    var message = '[CPU-LERP-EMA] ' + stage;
    console.log(message, details || '');
    if (statusEl) statusEl.textContent = message;
    if (window.app && window.app.send) {
      window.app.send('cpu-lerp-ema:reference-debug', {
        stage: stage,
        details: details == null ? '' : String(typeof details === 'string' ? details : JSON.stringify(details))
      });
    }
  }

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

    pipeline.process(result, now, cpuLerpEmaActive);
    if (cpuLerpEmaActive) latestLerpResult = result;

    for (var leftRep = leftBefore; leftRep < arms.left.reps; leftRep++) {
      window.WorkoutPose.showCaloriePopup();
      window.app.send('task:log', { task: 'dumbbell', side: 'left' });
    }
    for (var rightRep = rightBefore; rightRep < arms.right.reps; rightRep++) {
      window.WorkoutPose.showCaloriePopup();
      window.app.send('task:log', { task: 'dumbbell', side: 'right' });
    }

    if (!cpuLerpEmaActive) drawArms(overlayEl, videoEl, result);
    renderReps();
    if (!referenceMode && arms.left.done && arms.right.done) complete();
  }

  function drawInterpolatedArms() {
    if (finished) return;
    var now = performance.now();

    if (cpuLerpEmaActive && latestLerpResult) {
      var left = latestLerpResult.left
          ? Object.assign({}, latestLerpResult.left)
          : null;
      var right = latestLerpResult.right
          ? Object.assign({}, latestLerpResult.right)
          : null;

      if (left) left.points = pipeline.sample('left', now);
      if (right) right.points = pipeline.sample('right', now);

      drawArms(overlayEl, videoEl, { left: left, right: right });
    }

    requestAnimationFrame(drawInterpolatedArms);
  }

  var lastVideoTime = -1;
  var busy = false;
  // Match the Python reference: at most one inference every 100 ms.
  var INFER_INTERVAL_MS = 100;
  var lastInferenceTime = -Infinity;
  function poseLoop() {
    if (finished) return;

    var now = performance.now();
    var inferenceDue = mockMode || now - lastInferenceTime >= INFER_INTERVAL_MS;
    if (!testPaused && pose && !busy && inferenceDue &&
        videoEl.readyState >= 2 &&
        videoEl.currentTime !== lastVideoTime) {
      lastVideoTime = videoEl.currentTime;
      lastInferenceTime = now;
      busy = true;
      Promise.resolve(pose.detect(videoEl, now))
        .then(function (result) {
          if (!finished && pose) {
            // Use the time the result ARRIVED, not the time inference started.
            var arrived = performance.now();
            processPose(result, arrived);
            lastInferMs = arrived;
            poseInfoEl.textContent = 'Pose: ' + (pose.device || 'ready') +
              ' · infer ' + Math.round(arrived - now) + ' ms';
          }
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

  async function loadFrame(dir, i) {
    var name = 'frame_' + String(i).padStart(6, '0') + '.png';
    var res = await fetch(new URL(dir + '/' + name, document.baseURI).href);
    if (!res.ok) throw new Error('Missing frame ' + name);
    // 'none' avoids color-management differences versus cv2.imread.
    return createImageBitmap(await res.blob(), { colorSpaceConversion: 'none' });
  }

  async function recordReferenceFrame(simMs) {
    var width = refSize ? refSize.width : WORKOUT.mockVideoSize;
    var height = refSize ? refSize.height : WORKOUT.mockVideoSize;
    referenceFrames.push({
      frame: referenceFrameIndex,
      time_sec: Number((simMs / 1000).toFixed(4)),
      inferred_this_frame: referenceInferredThisFrame,
      left: pipeline.snapshot('left', simMs, width, height),
      right: pipeline.snapshot('right', simMs, width, height)
    });
    referenceFrameIndex += 1;
  }

  async function finishReference(fps) {
    var payload = {
      video: referenceVideo || 'video.mp4',
      fps: Number(fps.toFixed(4)),
      width: refSize ? refSize.width : 0,
      height: refSize ? refSize.height : 0,
      total_frames: referenceFrames.length,
      frames: referenceFrames
    };
    statusEl.textContent = 'Saving reference...';
    try {
      await window.app.call('cpu-lerp-ema:reference', { json: JSON.stringify(payload) });
      statusEl.textContent = 'Reference saved';
      referenceDebug('REPLAY_SAVED', { frames: referenceFrames.length });
      window.app.send('cpu-lerp-ema:reference-saved');
    } catch (error) {
      statusEl.textContent = 'Reference save error: ' + error.message;
      window.app.send('cpu-lerp-ema:reference-error', { stage: 'save', message: error.message });
    }
    stop();
  }

  async function runReferenceLoop() {
    try {
      var dir = referenceVideo.replace(/\/$/, '');
      var meta = await (await fetch(new URL(dir + '/meta.json', document.baseURI).href)).json();
      var fps = meta.fps;
      if (Math.abs(fps - Math.round(fps)) < 0.02) fps = Math.round(fps);
      refSize = { width: meta.width, height: meta.height };

      referenceFrames = []; referenceFrameIndex = 0;
      var nextInferT = 0, inferPeriod = 1 / INFER_FPS; lastInferMs = null;

      for (var frame = 0; frame < meta.total_frames && !finished; frame++) {
        var simT = frame / fps, simMs = simT * 1000;
        referenceInferredThisFrame = false;
        if (simT >= nextInferT) {
          var bmp = await loadFrame(dir, frame);
          var result = await pose.detect(bmp, simMs);
          bmp.close();
          processPose(result, simMs);
          lastInferMs = simMs;
          referenceInferredThisFrame = true;
          while (nextInferT <= simT + 1e-9) nextInferT += inferPeriod;
        }
        await recordReferenceFrame(simMs);
        if (frame % 30 === 0) window.app.send('cpu-lerp-ema:ref-frame-' + frame);
      }
      await finishReference(fps);
    } catch (e) {
      statusEl.textContent = 'Reference replay error: ' + e.message;
      window.app.send('cpu-lerp-ema:reference-error', { stage: 'replay', message: e.message });
      stop();
    }
  }

  async function start() {
    referenceDebug('START_ENTER');
    buildProgress();
    renderReps();
    window.app.reveal();

    gpuInfo = window.WorkoutPose.startGpuInfo(gpuInfoEl, vramInfoEl,
        { mock: mockMode && !referenceMode });

    if (referenceMode) {
      if (!referenceVideo) {
        statusEl.textContent = 'Reference video missing';
        window.app.send('cpu-lerp-ema:reference-error', { stage: 'video', message: 'missing' });
        return;
      }
    } else if (mockMode) {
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
      referenceDebug('POSE_INITIALIZING');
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
      window.app.send('cpu-lerp-ema:reference-error', { stage: 'pose', message: error.message });
      return;
    }

    cpuLerpEmaActive = pose && pose.useCpuLerpEma === true;
    referenceDebug('POSE_INITIALIZED', { model: pose.model, device: pose.device, useCpuLerpEma: cpuLerpEmaActive });
    if (referenceMode && !cpuLerpEmaActive) {
      var errMsg = 'Expected CPU Lerp EMA but selected tracker does not use it';
      statusEl.textContent = errMsg;
      window.app.send('cpu-lerp-ema:reference-error', { stage: 'pose', message: errMsg });
      return;
    }
    if (cpuLerpEmaActive && !referenceMode) requestAnimationFrame(drawInterpolatedArms);

    var poseDetails = [];
    if (pose.model) poseDetails.push('model: ' + pose.model);
    if (pose.device) poseDetails.push('device: ' + pose.device);
    poseInfoEl.textContent = 'Pose: ' +
        (poseDetails.length ? poseDetails.join(' · ') : 'ready');

    statusEl.textContent = referenceMode ? 'Running reference...' : 'Pose tracker ready';
    if (referenceMode) {
      window.app.send('cpu-lerp-ema:ref-pose-ready');
      referenceDebug('REPLAY_STARTED');
      await runReferenceLoop();
      return;
    }
    requestAnimationFrame(poseLoop);
  }

  if (window.app && window.app.on) window.app.on('app:hide', stop);
  window.addEventListener('pagehide', stop);

  start();
})();
