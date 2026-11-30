// Squat workout: YOLO11-Pose upper-body tracking, camera/model lifecycle,
// progress UI, and task completion. Counting lives in squat-counter.js.
// The active counting method is selected by COUNT_METHOD in squat-counter.js;
// this file reads counter.method so drawing and readouts switch together.
(function () {
  'use strict';

  // =========================
  // CONFIGURATION
  // =========================

  var TARGET_REPS = 10;
  var CALIBRATION_FRAMES = 30;
  // Hold counting this long after the model is ready, so moving into position
  // cannot be counted as reps. Set to 0 to disable the ready countdown.
  var COUNTDOWN_MS = 3000;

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

  var stream = null;
  var pose = null;

  var finished = false;
  var busy = false;
  var testPaused = false;
  var lastVideoTime = -1;
  var gpuInfo = null;

  var segments = [];

  // Mock mode runs the real detection loop without a camera or model. No
  // getUserMedia call is made; a virtual clock compresses ten reps into a few
  // seconds for tests.
  var mockMode = window.__WORDLOCK_SQUAT_MOCK__ === true ||
      window.location.search.indexOf('mock=1') !== -1;
  var mockTimeMs = 0;
  var mockFrame = 0;

  window.__squatMock = {
    enabled: mockMode,
    cameraRequested: false,
    detectCount: 0
  };

  // Virtual clock advances 50 ms per detection so the counter's hold and
  // spacing guards are satisfied in a fraction of real time.
  function clockNow() {
    if (!mockMode) return performance.now();
    mockTimeMs += 50;
    return mockTimeMs;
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
      configurable: true, get: function () { return mockTimeMs / 1000; }
    });
    videoEl.muted = true;
  }

  // Synthetic COCO keypoints alternate between standing and squatting. The
  // overlay draws them with the same code path used for real YOLO results.
  function createMockPose() {
    function keypoints(offset) {
      var points = [];
      for (var i = 0; i < 17; i++) {
        points.push({ x: 0.5, y: 0.5, c: 0.9 });
      }
      points[5] = { x: 0.45, y: 0.30 + offset, c: 0.9 };
      points[6] = { x: 0.55, y: 0.30 + offset, c: 0.9 };
      points[11] = { x: 0.46, y: 0.50 + offset, c: 0.9 };
      points[12] = { x: 0.54, y: 0.50 + offset, c: 0.9 };
      return points;
    }

    return {
      model: 'mock-yolo11s-pose.onnx',
      device: 'mock',
      detect: function () {
        window.__squatMock.detectCount += 1;
        // 30 standing frames, then 12 down / 12 up frames per rep.
        var phase = mockFrame < 30 ? 0 : Math.floor((mockFrame - 30) / 12) % 2;
        // Four-point counts relative displacement (0.10 is enough); two-point
        // must cross the fixed DOWN line at 0.55, so shoulders reach 0.60.
        var downOffset = counter.method === 'two-points' ? 0.30 : 0.10;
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
      segment.className = 'ui-seg';
      barEl.appendChild(segment);
      segments.push(segment);
    }
  }

  function updateProgress() {
    countEl.textContent = counter.reps + ' / ' + TARGET_REPS;
    repsEl.textContent = counter.reps + ' / ' + TARGET_REPS;

    segments.forEach(function (segment, index) {
      segment.className = index < counter.reps ? 'ui-seg is-on' : 'ui-seg';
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
    if (counter.method === 'two-points') {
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
      if (!p || p.c < 0.4) return null;
      return {
        x: p.x * vw * scale + offX,
        y: p.y * vh * scale + offY
      };
    }

    // COCO connections relevant to upper-body squat tracking.
    var bones = [[5, 6], [5, 11], [6, 12], [11, 12]];

    var color = getComputedStyle(document.documentElement)
        .getPropertyValue('--c-accent').trim() || '#22c55e';

    ctx.strokeStyle = color;
    ctx.lineWidth = 5;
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

    [5, 6, 11, 12].forEach(function (index) {
      var p = map(index);
      if (!p) return;
      ctx.beginPath();
      ctx.arc(p.x, p.y, 7, 0, Math.PI * 2);
      ctx.fillStyle = '#ffffff';
      ctx.fill();
      ctx.lineWidth = 3;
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
      ctx.translate(cw - 10, y - 6);
      ctx.scale(-1, 1);
      ctx.font = 'bold 14px sans-serif';
      ctx.textAlign = 'left';
      ctx.fillStyle = color;
      ctx.fillText(text, 0, 0);
      ctx.restore();
    }

    // Lines are always drawn, even before a person is detected.
    ctx.save();
    ctx.setLineDash([12, 8]);
    ctx.lineWidth = 3;

    ctx.strokeStyle = '#ef4444';
    ctx.beginPath();
    ctx.moveTo(0, lineY(counter.downLine));
    ctx.lineTo(cw, lineY(counter.downLine));
    ctx.stroke();
    label('DOWN line (go below)', lineY(counter.downLine), '#ef4444');

    ctx.strokeStyle = '#22c55e';
    ctx.beginPath();
    ctx.moveTo(0, lineY(counter.upLine));
    ctx.lineTo(cw, lineY(counter.upLine));
    ctx.stroke();
    label('UP line (come back above)', lineY(counter.upLine), '#22c55e');
    ctx.restore();

    function point(index) {
      var p = kpts && kpts[index];
      if (!p || p.c < 0.4) return null;
      return {
        x: p.x * vw * scale + offX,
        y: p.y * vh * scale + offY
      };
    }
    var a = point(5);
    var b = point(6);
    if (!a || !b) return;

    // Green = UP, amber = 180 ms hold running, red = DOWN.
    var color = counter.pendingStage ? '#f59e0b'
        : counter.stage === 'DOWN' ? '#ef4444' : '#22c55e';

    ctx.strokeStyle = color;
    ctx.lineWidth = 6;
    ctx.lineCap = 'round';
    ctx.beginPath();
    ctx.moveTo(a.x, a.y);
    ctx.lineTo(b.x, b.y);
    ctx.stroke();

    [a, b].forEach(function (p) {
      ctx.beginPath();
      ctx.arc(p.x, p.y, 8, 0, Math.PI * 2);
      ctx.fillStyle = '#ffffff';
      ctx.fill();
      ctx.lineWidth = 3;
      ctx.strokeStyle = color;
      ctx.stroke();
    });

    // Midpoint marker: this is the value compared with the two lines.
    var mx = (a.x + b.x) / 2;
    var my = (a.y + b.y) / 2;
    ctx.beginPath();
    ctx.arc(mx, my, 6, 0, Math.PI * 2);
    ctx.fillStyle = color;
    ctx.fill();
  }

  // Single dispatch point; the method switch in squat-counter.js decides both
  // counting and drawing.
  function drawPose(kpts) {
    if (counter.method === 'two-points') drawTwoPointPose(kpts);
    else drawFourPointPose(kpts);
  }


  // =========================
  // PROCESS YOLO RESULT
  // =========================

  function processPose(result, now) {
    var kpts = result ? result.keypoints : null;

    // Counting uses the raw pose data; drawing is independent of counting.
    var repsBefore = counter.reps;
    counter.update(kpts, now);
    for (var rep = repsBefore; rep < counter.reps; rep++) {
      window.WorkoutPose.showCaloriePopup();
      window.app.send('task:log', { task: 'squat' });
    }
    drawPose(kpts);
    renderUI();

    if (counter.done) complete();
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
    countdownEl.textContent = '3';
    countdownEl.classList.remove('hidden');
    statusEl.textContent = 'Get ready — counting starts after the countdown.';

    var countdownStart = clockNow();
    function tick() {
      if (finished) return;
      var remaining = COUNTDOWN_MS - (clockNow() - countdownStart);
      if (remaining <= 0) {
        countdownEl.classList.add('hidden');
        statusEl.textContent = counter.method === 'two-points'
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

    if (!testPaused && pose && !busy &&
        videoEl.readyState >= 2 &&
        videoEl.currentTime !== lastVideoTime) {

      lastVideoTime = videoEl.currentTime;
      busy = true;
      var now = clockNow();

      Promise.resolve(pose.detect(videoEl, now))
        .then(function (result) {
          if (!finished && pose) {
            processPose(result, now);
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
    }, 300);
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
