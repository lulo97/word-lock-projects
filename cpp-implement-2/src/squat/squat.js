// Squat workout: YOLO11-Pose upper-body tracking, camera/model lifecycle,
// progress UI, and task completion. Counting lives in squat-counter.js.
// All tunables come from window.appConfig; this file reads counter.method so
// drawing and readouts switch with the configured counting method.
(function () {
  'use strict';

  // =========================
  // CONFIGURATION
  // =========================

  var CFG = window.appConfig;
  var SQUAT = CFG.squat;
  var WORKOUT = CFG.workout;
  var YOLO = CFG.yolo;
  var MOCK = SQUAT.mock;
  var OVERLAY = SQUAT.overlay;
  var TARGET_REPS = WORKOUT.targetReps;
  var CALIBRATION_FRAMES = SQUAT.calibrationFrames;
  // Hold counting this long after the model is ready, so moving into position
  // cannot be counted as reps. Set to 0 to disable the ready countdown.
  var COUNTDOWN_MS = SQUAT.countdownMs;

  function $(id) { return document.getElementById(id); }

  var videoEl = $('camera');
  var overlayEl = $('overlay');

  var statusEl = $('status');
  var poseInfoEl = $('pose-info');

  var repsEl = $('squat-reps');
  var countEl = $('squat-count');
  var stageEl = $('squat-stage');

  var anchorEl = $('squat-anchor');
  var movementEl = $('squat-movement');

  var barEl = $('squat-bar');
  var panelEl = $('squat-panel');
  var doneEl = $('done');
  var countdownEl = $('countdown');

  var gpuInfoEl = $('gpu-info');
  var vramInfoEl = $('vram-info');


  // =========================
  // APPLICATION STATE
  // =========================

  var counter = new window.SquatPose.Counter(TARGET_REPS);

  // CPU Lerp EMA settings for squat.
  var EMA_ALPHA = 0.4;
  var LERP_INTERVAL_MS = 100;

  var squatPointEma = window.WorkoutPose.createPointEma(
      EMA_ALPHA,
      SQUAT.kpConfidence
  );

  var squatPointLerp = window.WorkoutPose.createPointLerp(LERP_INTERVAL_MS);

  var cpuLerpEmaActive = false;

  var stream = null;
  var pose = null;

  var finished = false;
  var busy = false;
  var testPaused = false;
  var lastVideoTime = -1;
  // Match the Python reference: at most one inference every 100 ms.
  var INFER_INTERVAL_MS = 100;
  var lastInferenceTime = -Infinity;
  var gpuInfo = null;

  var segments = [];

  // Mock mode runs the real detection loop without a camera or model. No
  // getUserMedia call is made; a virtual clock compresses ten reps into a few
  // seconds for tests.
  var mockMode = window.__POMODOROLOCKCPP_SQUAT_MOCK__ === true ||
      window.location.search.indexOf(CFG.app.mockQuery) !== -1;
  var mockTimeMs = 0;
  var mockFrame = 0;

  window.__squatMock = {
    enabled: mockMode,
    cameraRequested: false,
    detectCount: 0
  };

  // Virtual clock advances by the configured step per detection so the
  // counter's hold and spacing guards are satisfied faster in tests.
  function clockNow() {
    if (!mockMode) return performance.now();
    mockTimeMs += WORKOUT.mockClockStepMs;
    return mockTimeMs;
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
      configurable: true, get: function () { return mockTimeMs / 1000; }
    });
    videoEl.muted = true;
  }

  // Synthetic COCO keypoints alternate between standing and squatting. The
  // overlay draws them with the same code path used for real YOLO results.
  function createMockPose() {
    function keypoints(offset) {
      var points = [];
      for (var i = 0; i < MOCK.keypointCount; i++) {
        points.push({ x: MOCK.center, y: MOCK.center, c: MOCK.confidence });
      }
      points[YOLO.shoulders[0]] = {
        x: MOCK.shoulderX[0], y: MOCK.shoulderY + offset, c: MOCK.confidence
      };
      points[YOLO.shoulders[1]] = {
        x: MOCK.shoulderX[1], y: MOCK.shoulderY + offset, c: MOCK.confidence
      };
      points[YOLO.hips[0]] = {
        x: MOCK.hipX[0], y: MOCK.hipY + offset, c: MOCK.confidence
      };
      points[YOLO.hips[1]] = {
        x: MOCK.hipX[1], y: MOCK.hipY + offset, c: MOCK.confidence
      };
      return points;
    }

    return {
      model: 'mock-yolo11s-pose.onnx',
      device: 'mock',
      detect: function () {
        window.__squatMock.detectCount += 1;
        // Standing frames, then alternating down/up frames per rep.
        var phase = mockFrame < MOCK.standFrames
            ? 0 : Math.floor((mockFrame - MOCK.standFrames) /
                             MOCK.phaseFrames) % 2;
        var downOffset = counter.method === SQUAT.twoPointMethod
            ? MOCK.twoPointDownOffset : MOCK.fourPointDownOffset;
        var offset = phase === 1 ? downOffset : 0;
        mockFrame += 1;
        return { keypoints: keypoints(offset) };
      },
      close: function () {}
    };
  }


  // =========================
  // PROGRESS BAR
  // =========================

  function buildProgress() {
    barEl.replaceChildren();
    segments = [];
    for (var i = 0; i < TARGET_REPS; i++) {
      var segment = document.createElement('span');
      segment.className = WORKOUT.segOff;
      barEl.appendChild(segment);
      segments.push(segment);
    }
  }

  function updateProgress() {
    countEl.textContent = counter.reps + ' / ' + TARGET_REPS;
    repsEl.textContent = counter.reps + ' / ' + TARGET_REPS;

    segments.forEach(function (segment, index) {
      segment.className = index < counter.reps ? WORKOUT.segOn : WORKOUT.segOff;
    });

    panelEl.classList.toggle('is-done', counter.done);
  }


  // =========================
  // UI INFORMATION
  // =========================

  function renderUI() {
    updateProgress();

    if (!counter.calibrated) {
      stageEl.textContent = 'Stage: CALIBRATING (' +
          counter.calibrationCount + '/' + CALIBRATION_FRAMES + ')';
      statusEl.textContent = 'Stand upright and remain still.';
    } else if (!counter.visible) {
      stageEl.textContent = 'Stage: PERSON NOT DETECTED';
      statusEl.textContent = 'Keep your shoulders visible to the camera.';
    } else {
      stageEl.textContent = 'Stage: ' + counter.stage;
      statusEl.textContent = 'Upper-body tracking active.';
    }

    anchorEl.textContent = 'Tracking: ' +
        (counter.currentAnchor || counter.primaryAnchor || 'waiting');
    if (counter.method === SQUAT.twoPointMethod) {
      // delta is the absolute shoulder y being compared with the drawn lines.
      movementEl.textContent = 'Shoulder Y: ' + counter.delta.toFixed(2) +
          ' (DOWN ' + counter.downLine.toFixed(2) +
          ' / UP ' + counter.upLine.toFixed(2) + ')';
    } else {
      movementEl.textContent = 'Movement: ' +
          (counter.delta * 100).toFixed(1) + '%';
    }

    if (counter.done) {
      doneEl.classList.remove('hidden');
      statusEl.textContent = 'All squat repetitions completed!';
    }
  }


  // =========================
  // DRAW YOLO POSE
  // =========================

  // Original four-point drawing (shoulder/hip bones), kept intact.
  function drawFourPointPose(kpts) {
    var cw = videoEl.clientWidth;
    var ch = videoEl.clientHeight;
    if (!cw || !ch) return;

    if (overlayEl.width !== cw || overlayEl.height !== ch) {
      overlayEl.width = cw;
      overlayEl.height = ch;
    }

    var ctx = overlayEl.getContext('2d');
    ctx.clearRect(0, 0, cw, ch);

    if (!kpts || !videoEl.videoWidth) return;

    var vw = videoEl.videoWidth;
    var vh = videoEl.videoHeight;

    // Match the video object-fit: cover geometry. The canvas itself is
    // mirrored by CSS, just like the video element.
    var scale = Math.max(cw / vw, ch / vh);
    var offX = (cw - vw * scale) / 2;
    var offY = (ch - vh * scale) / 2;

    function map(index) {
      var p = kpts[index];
      if (!p || p.c < SQUAT.kpConfidence) return null;
      return {
        x: p.x * vw * scale + offX,
        y: p.y * vh * scale + offY
      };
    }

    // COCO connections relevant to upper-body squat tracking.
    var bones = [
      [YOLO.shoulders[0], YOLO.shoulders[1]],
      [YOLO.shoulders[0], YOLO.hips[0]],
      [YOLO.shoulders[1], YOLO.hips[1]],
      [YOLO.hips[0], YOLO.hips[1]]
    ];

    var color = getComputedStyle(document.documentElement)
        .getPropertyValue('--c-accent').trim() || OVERLAY.accentFallback;

    ctx.strokeStyle = color;
    ctx.lineWidth = OVERLAY.boneLineWidth;
    ctx.lineCap = 'round';

    bones.forEach(function (bone) {
      var a = map(bone[0]);
      var b = map(bone[1]);
      if (!a || !b) return;
      ctx.beginPath();
      ctx.moveTo(a.x, a.y);
      ctx.lineTo(b.x, b.y);
      ctx.stroke();
    });

    YOLO.shoulders.concat(YOLO.hips).forEach(function (index) {
      var p = map(index);
      if (!p) return;
      ctx.beginPath();
      ctx.arc(p.x, p.y, OVERLAY.boneDotRadius, 0, Math.PI * 2);
      ctx.fillStyle = OVERLAY.dotColor;
      ctx.fill();
      ctx.lineWidth = OVERLAY.boneOutlineWidth;
      ctx.strokeStyle = color;
      ctx.stroke();
    });
  }

  // New two-point drawing: the fixed DOWN / UP lines plus shoulders 5/6.
  // The lines use the same normalized-to-canvas mapping as the keypoints, so
  // what the user sees crossing a line is what the counter actually compares.
  function drawTwoPointPose(kpts) {
    var cw = videoEl.clientWidth;
    var ch = videoEl.clientHeight;
    if (!cw || !ch) return;

    if (overlayEl.width !== cw || overlayEl.height !== ch) {
      overlayEl.width = cw;
      overlayEl.height = ch;
    }

    var ctx = overlayEl.getContext('2d');
    ctx.clearRect(0, 0, cw, ch);
    if (!videoEl.videoWidth || !videoEl.videoHeight) return;

    var vw = videoEl.videoWidth;
    var vh = videoEl.videoHeight;

    // Match the video's object-fit: cover geometry, like the four-point draw.
    var scale = Math.max(cw / vw, ch / vh);
    var offX = (cw - vw * scale) / 2;
    var offY = (ch - vh * scale) / 2;

    function lineY(normY) { return normY * vh * scale + offY; }

    // The canvas is mirrored by CSS, so labels are flipped back to stay legible.
    function label(text, y, color) {
      ctx.save();
      ctx.translate(cw - OVERLAY.labelInsetX, y - OVERLAY.labelOffsetY);
      ctx.scale(-1, 1);
      ctx.font = OVERLAY.labelFont;
      ctx.textAlign = 'left';
      ctx.fillStyle = color;
      ctx.fillText(text, 0, 0);
      ctx.restore();
    }

    // Lines are always drawn, even before a person is detected.
    ctx.save();
    ctx.setLineDash(OVERLAY.lineDash);
    ctx.lineWidth = OVERLAY.boneOutlineWidth;

    ctx.strokeStyle = OVERLAY.downColor;
    ctx.beginPath();
    ctx.moveTo(0, lineY(counter.downLine));
    ctx.lineTo(cw, lineY(counter.downLine));
    ctx.stroke();
    label('DOWN line (go below)', lineY(counter.downLine), OVERLAY.downColor);

    ctx.strokeStyle = OVERLAY.upColor;
    ctx.beginPath();
    ctx.moveTo(0, lineY(counter.upLine));
    ctx.lineTo(cw, lineY(counter.upLine));
    ctx.stroke();
    label('UP line (come back above)', lineY(counter.upLine), OVERLAY.upColor);
    ctx.restore();

    function point(index) {
      var p = kpts && kpts[index];
      if (!p || p.c < SQUAT.kpConfidence) return null;
      return {
        x: p.x * vw * scale + offX,
        y: p.y * vh * scale + offY
      };
    }
    var a = point(YOLO.shoulders[0]);
    var b = point(YOLO.shoulders[1]);
    if (!a || !b) return;

    // Colors and line widths come from config; pending means the hold timer
    // is running before a stage change.
    var color = counter.pendingStage ? OVERLAY.pendingColor
        : counter.stage === 'DOWN' ? OVERLAY.downColor : OVERLAY.upColor;

    ctx.strokeStyle = color;
    ctx.lineWidth = OVERLAY.shoulderLineWidth;
    ctx.lineCap = 'round';
    ctx.beginPath();
    ctx.moveTo(a.x, a.y);
    ctx.lineTo(b.x, b.y);
    ctx.stroke();

    [a, b].forEach(function (p) {
      ctx.beginPath();
      ctx.arc(p.x, p.y, OVERLAY.shoulderDotRadius, 0, Math.PI * 2);
      ctx.fillStyle = OVERLAY.dotColor;
      ctx.fill();
      ctx.lineWidth = OVERLAY.boneOutlineWidth;
      ctx.strokeStyle = color;
      ctx.stroke();
    });

    // Midpoint marker: this is the value compared with the two lines.
    var mx = (a.x + b.x) / 2;
    var my = (a.y + b.y) / 2;
    ctx.beginPath();
    ctx.arc(mx, my, OVERLAY.shoulderDotRadius, 0, Math.PI * 2);
    ctx.fillStyle = color;
    ctx.fill();
  }

  // Single dispatch point; the method switch in squat-counter.js decides both
  // counting and drawing.
  function drawPose(kpts) {
    if (counter.method === SQUAT.twoPointMethod) drawTwoPointPose(kpts);
    else drawFourPointPose(kpts);
  }


  // =========================
  // PROCESS YOLO RESULT
  // =========================

  function processPose(result, now) {
    var kpts = result ? result.keypoints : null;

    if (cpuLerpEmaActive) {
      if (Array.isArray(kpts)) {
        // Smooth actual landmark coordinates for the squat counter.
        kpts = squatPointEma.update(kpts);

        // Give the overlay a new target.
        squatPointLerp.update(kpts, now);
      } else {
        // Do not keep drawing stale landmarks after losing the person.
        squatPointEma.reset();
        squatPointLerp.clear();
      }
    }

    // Rep counting happens only once per new inference result.
    var repsBefore = counter.reps;
    counter.update(kpts, now);
    for (var rep = repsBefore; rep < counter.reps; rep++) {
      window.WorkoutPose.showCaloriePopup();
      window.app.send('task:log', { task: 'squat' });
    }

    // Existing drawing remains unchanged for non-EMA modes.
    if (!cpuLerpEmaActive) drawPose(kpts);

    renderUI();

    if (counter.done) complete();
  }

  function drawInterpolatedSquat() {
    if (finished) return;
    var now = performance.now();

    if (cpuLerpEmaActive) {
      var displayedPoints = squatPointLerp.sample(now);

      // drawPose already handles missing keypoints.
      drawPose(displayedPoints);
    }

    requestAnimationFrame(drawInterpolatedSquat);
  }

  // Synthetic keypoints let tests drive the counter without a camera/model.
  window.__squatTest = {
    feedPose: function (kpts, now) {
      if (finished) return;
      testPaused = true;
      processPose({ keypoints: kpts }, now == null ? performance.now() : now);
    }
  };


  // =========================
  // READY COUNTDOWN
  // =========================

  // The detection loop is not started until this finishes, so none of the
  // frames used while getting into position can become reps. Mock mode uses
  // the same virtual clock as rep counting, so 3 s is only 60 test frames.
  function startCountingAfterCountdown() {
    drawPose(null);   // draw the fixed lines while the user gets ready
    countdownEl.textContent = String(Math.ceil(COUNTDOWN_MS / 1000));
    countdownEl.classList.remove('hidden');
    statusEl.textContent = 'Get ready — counting starts after the countdown.';

    var countdownStart = clockNow();
    function tick() {
      if (finished) return;
      var remaining = COUNTDOWN_MS - (clockNow() - countdownStart);
      if (remaining <= 0) {
        countdownEl.classList.add('hidden');
        statusEl.textContent = counter.method === SQUAT.twoPointMethod
            ? 'Tracking shoulders. Cross the red line, then return above green.'
            : 'YOLO ready. Stand upright to calibrate.';
        requestAnimationFrame(poseLoop);
        return;
      }
      var number = String(Math.ceil(remaining / 1000));
      if (countdownEl.textContent !== number) countdownEl.textContent = number;
      requestAnimationFrame(tick);
    }
    requestAnimationFrame(tick);
  }


  // =========================
  // YOLO DETECTION LOOP
  // =========================

  function poseLoop() {
    if (finished) return;

    var throttleNow = performance.now();
    var inferenceDue = mockMode ||
        throttleNow - lastInferenceTime >= INFER_INTERVAL_MS;
    if (!testPaused && pose && !busy && inferenceDue &&
        videoEl.readyState >= 2 &&
        videoEl.currentTime !== lastVideoTime) {

      lastVideoTime = videoEl.currentTime;
      lastInferenceTime = throttleNow;
      busy = true;
      var now = clockNow();

      window.WorkoutPose.detectTimed(pose, videoEl, now)
        .then(function (r) {
          if (!finished && pose) {
            var processNow = mockMode ? now : r.arrived;
            processPose(r.result, processNow);
            poseInfoEl.textContent = 'Pose: ' + (pose.device || 'ready') +
              ' · infer ' + r.inferMs + ' ms';
          }
        })
        .catch(function (error) {
          console.error('YOLO error:', error);
          statusEl.textContent = 'Detection error: ' + error.message;
        })
        .then(function () { busy = false; });
    }

    requestAnimationFrame(poseLoop);
  }


  // =========================
  // CLEANUP / COMPLETION
  // =========================

  function cleanup() {
    if (gpuInfo) {
      gpuInfo.stop();
      gpuInfo = null;
    }

    if (pose) {
      try { pose.close(); } catch (error) { console.warn(error); }
      pose = null;
    }

    if (stream) {
      stream.getTracks().forEach(function (track) { track.stop(); });
      stream = null;
    }

    videoEl.srcObject = null;
    countdownEl.classList.add('hidden');

    var ctx = overlayEl.getContext('2d');
    ctx.clearRect(0, 0, overlayEl.width, overlayEl.height);
  }

  function stop() {
    if (finished) return;
    finished = true;
    cleanup();
  }

  function complete() {
    if (finished) return;
    finished = true;
    cleanup();
    doneEl.classList.remove('hidden');
    renderUI();
    setTimeout(function () {
      if (window.app) window.app.exitTask();
    }, CFG.app.completionExitMs);
  }


  // =========================
  // START APPLICATION
  // =========================

  async function start() {
    buildProgress();
    renderUI();

    // Show the page before the camera and model finish loading.
    if (window.app && window.app.reveal) window.app.reveal();

    gpuInfo = window.WorkoutPose.startGpuInfo(gpuInfoEl, vramInfoEl,
        { mock: mockMode });

    try {
      if (mockMode) {
        installMockVideo();
        pose = createMockPose();
        poseInfoEl.textContent = 'Model: ' + pose.model + ' · Device: ' + pose.device;
        startCountingAfterCountdown();
        return;
      }

      window.__squatMock.cameraRequested = true;
      statusEl.textContent = 'Requesting camera permission...';

      if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) {
        throw new Error('Camera API is unavailable.');
      }

      stream = await navigator.mediaDevices.getUserMedia({
        video: true,
        audio: false
      });

      if (finished) {
        stream.getTracks().forEach(function (track) { track.stop(); });
        stream = null;
        return;
      }

      videoEl.srcObject = stream;
      await videoEl.play();

      statusEl.textContent = 'Loading YOLO11-Pose...';

      if (!window.WorkoutPose || !window.WorkoutPose.createYoloTracker) {
        throw new Error('YOLO tracker is not available.');
      }

      pose = await window.WorkoutPose.createYoloTracker();

      if (finished) {
        pose.close();
        pose = null;
        return;
      }

      cpuLerpEmaActive = pose && pose.useCpuLerpEma === true;
      if (cpuLerpEmaActive) requestAnimationFrame(drawInterpolatedSquat);

      poseInfoEl.textContent = 'Model: ' + pose.model + ' · Device: ' + pose.device;
      startCountingAfterCountdown();

    } catch (error) {
      console.error(error);
      statusEl.textContent = 'Startup error: ' + error.message;
      poseInfoEl.textContent = 'Pose tracker unavailable.';
    }
  }


  // =========================
  // PAGE LIFECYCLE
  // =========================

  if (window.app && window.app.on) window.app.on('app:hide', stop);
  window.addEventListener('pagehide', stop);

  start();
})();
