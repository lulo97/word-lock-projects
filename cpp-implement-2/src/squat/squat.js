// Squat workout: YOLO11-Pose upper-body tracking, camera/model lifecycle,
// progress UI, and task completion. Counting lives in squat-counter.js.
(function () {
  'use strict';

  // =========================
  // CONFIGURATION
  // =========================

  var TARGET_REPS = 10;
  var CALIBRATION_FRAMES = 30;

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
        // 30 standing frames calibrate, then 12 down / 12 up frames per rep.
        var phase = mockFrame < 30 ? 0 : Math.floor((mockFrame - 30) / 12) % 2;
        var offset = phase === 1 ? 0.10 : 0;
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
    movementEl.textContent = 'Movement: ' +
        (counter.delta * 100).toFixed(1) + '%';

    if (counter.done) {
      doneEl.classList.remove('hidden');
      statusEl.textContent = 'All squat repetitions completed!';
    }
  }


  // =========================
  // DRAW YOLO POSE
  // =========================

  function drawPose(kpts) {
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
        statusEl.textContent = 'Mock pose ready. Standing still to calibrate.';
        requestAnimationFrame(poseLoop);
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
      statusEl.textContent = 'YOLO ready. Stand upright to calibrate.';

      requestAnimationFrame(poseLoop);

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
