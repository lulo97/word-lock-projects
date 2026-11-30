// Shared YOLO11-Pose engine for workout tasks (dumbbell and squat).
// Runs via onnxruntime-web (WebGPU, with a WASM/CPU fallback).
// Exposes all 17 keypoints plus the arm-angle results on window.WorkoutPose.
(function () {
  'use strict';

  var CFG = window.appConfig.yolo;
  var MODEL_PATH = CFG.modelPath;
  // Keep these absolute: ORT dynamically imports the WASM glue module, and a
  // bare specifier cannot be resolved by the browser without an import map.
  var ORT_SCRIPT = new URL(CFG.ortScript, document.baseURI).href;
  var ORT_WASM_DIR = new URL(CFG.ortWasmDir, document.baseURI).href;
  var IMG_SIZE = CFG.imgSize;        // must match the export imgsz
  var CONF_PERSON = CFG.confPerson;
  var CONF_KP = CFG.confKp;
  var MIN_CUTOFF = CFG.minCutoff;      // lower = smoother drawing
  var BETA = CFG.beta;           // higher = less lag when moving fast
  var ARMS = CFG.arms;

  function OneEuro() { this.x = null; this.dx = null; this.t = null; }
  function alpha(cutoff, dt) { return 1 / (1 + (1 / (2 * Math.PI * cutoff)) / dt); }
  OneEuro.prototype.filter = function (p, t) {
    if (this.x === null) {
      this.x = [p[0], p[1]]; this.dx = [0, 0]; this.t = t;
      return this.x.slice();
    }
    var dt = Math.max(t - this.t, CFG.minDeltaSeconds);
    this.t = t;
    var ad = alpha(CFG.derivativeCutoff, dt);
    this.dx = [
      ad * ((p[0] - this.x[0]) / dt) + (1 - ad) * this.dx[0],
      ad * ((p[1] - this.x[1]) / dt) + (1 - ad) * this.dx[1]
    ];
    var a = alpha(MIN_CUTOFF + BETA * Math.hypot(this.dx[0], this.dx[1]), dt);
    this.x = [a * p[0] + (1 - a) * this.x[0], a * p[1] + (1 - a) * this.x[1]];
    return this.x.slice();
  };

  function loadScript(src) {
    return new Promise(function (resolve, reject) {
      var s = document.createElement('script');
      s.src = src;
      s.onload = resolve;
      s.onerror = function () { reject(new Error('Cannot load ' + src)); };
      document.head.appendChild(s);
    });
  }

  // Read the user's device preference from the shared settings bridge.
  // Everything defaults to GPU when the setting is unavailable.
  async function getPreferredDevice() {
    try {
      var settings = await window.app.call('settings:get');
      if (settings && (settings.yoloDevice === CFG.devices.cpu || settings.yoloDevice === CFG.devices.igpu)) {
        return settings.yoloDevice;
      }
    } catch (e) { /* keep the GPU default */ }
    return CFG.devices.gpu;
  }

  async function getGpuName() {
    try {
      var settings = await window.app.call('settings:get');
      if (settings && settings.gpuName) return settings.gpuName;
    } catch (e) { /* keep the generic GPU label */ }
    return '';
  }

  async function describeAdapter(preferredDevice) {
    var adapter = ort.env.webgpu && ort.env.webgpu.adapter;
    if (!adapter && navigator.gpu) {
      try {
        adapter = await navigator.gpu.requestAdapter({
          powerPreference: preferredDevice === CFG.devices.igpu ? CFG.lowPower : CFG.highPerformance
        });
      } catch (e) { return ''; }
    }
    if (!adapter) return '';
    try {
      var info = adapter.info ||
          (adapter.requestAdapterInfo ? await adapter.requestAdapterInfo() : null);
      return (info && (info.description || info.device || info.vendor ||
                       info.architecture)) || '';
    } catch (e) { return ''; }
  }

  async function createYoloTracker() {
    var head = null;
    try { head = await fetch(MODEL_PATH, { method: 'HEAD' }); } catch (e) { head = null; }
    if (!head || !head.ok) {
      throw new Error('YOLO model is not installed: ' + MODEL_PATH);
    }

    if (!window.ort) await loadScript(ORT_SCRIPT);
    ort.env.wasm.wasmPaths = ORT_WASM_DIR;
    ort.env.wasm.numThreads = Math.min(CFG.maxThreads, navigator.hardwareConcurrency || 1);

    var preferredDevice = await getPreferredDevice();
    var gpuName = await getGpuName();
    if (ort.env.webgpu) {
      ort.env.webgpu.powerPreference =
          preferredDevice === CFG.devices.igpu ? CFG.lowPower : CFG.highPerformance;
    }
    var session;
    var device;
    if (preferredDevice === CFG.devices.cpu) {
      session = await ort.InferenceSession.create(MODEL_PATH, {
        executionProviders: [CFG.wasmProvider],
        graphOptimizationLevel: CFG.graphOptimizationLevel
      });
      device = CFG.labels.cpu;
      console.log('YOLO running on CPU (wasm, selected in settings)');
    } else {
      try {
        session = await ort.InferenceSession.create(MODEL_PATH, {
          executionProviders: [CFG.webGpuProvider],
          graphOptimizationLevel: CFG.graphOptimizationLevel
        });
        var adapterLabel = await describeAdapter(preferredDevice);
        if (preferredDevice === CFG.devices.igpu) {
          device = adapterLabel ? 'iGPU (' + adapterLabel + ')' : CFG.labels.igpu;
        } else {
          var integratedPattern = new RegExp(CFG.integratedAdapterPattern, 'i');
          if (integratedPattern.test(adapterLabel)) {
            console.warn('WebGPU selected an integrated adapter:', adapterLabel);
          }
          device = adapterLabel ? 'GPU (' + adapterLabel + ')'
                                : (gpuName ? 'GPU (' + gpuName + ')' : CFG.labels.gpu);
        }
        console.log('YOLO running on ' + device);
      } catch (gpuError) {
        console.warn('WebGPU failed, using CPU:', gpuError);
        session = await ort.InferenceSession.create(MODEL_PATH, {
          executionProviders: [CFG.wasmProvider],
          graphOptimizationLevel: CFG.graphOptimizationLevel
        });
        device = CFG.labels.wasmFallback;
        console.log('YOLO running on ' + device);
      }
    }
    var inputName = session.inputNames[0];
    var outputName = session.outputNames[0];

    var canvas = document.createElement('canvas');
    canvas.width = canvas.height = IMG_SIZE;
    var ctx = canvas.getContext('2d', { willReadFrequently: true });
    var area = IMG_SIZE * IMG_SIZE;
    var input = new Float32Array(3 * area);
    // One filter per COCO keypoint. Both workout tasks consume the smoothed
    // keypoints: dumbbell uses the arm subset, squat uses the torso points.
    var filters = [];
    function freshFilters() {
      filters.length = 0;
      for (var i = 0; i < CFG.keypointCount; i++) filters.push(new OneEuro());
    }
    freshFilters();
    var closed = false;
    var runQueue = Promise.resolve();

    // Serialize inference so close() never releases a session mid-run.
    function runInference(feeds) {
      var pending = runQueue.then(function () {
        if (closed) return null;
        return session.run(feeds);
      });
      runQueue = pending.catch(function () {});
      return pending;
    }

    // Warm-up so the first real frame is not slow.
    await runInference({
      [inputName]: new ort.Tensor('float32', new Float32Array(3 * area), [1, 3, IMG_SIZE, IMG_SIZE])
    });

    function resetFilters() {
      freshFilters();
    }

    async function detect(videoEl, nowMs) {
      var out = { left: null, right: null, keypoints: null };
      var vw = videoEl.videoWidth, vh = videoEl.videoHeight;
      if (closed || !vw || !vh) return out;

      // Letterbox the video into IMG_SIZE x IMG_SIZE.
      var scale = Math.min(IMG_SIZE / vw, IMG_SIZE / vh);
      var dw = Math.round(vw * scale), dh = Math.round(vh * scale);
      var padX = Math.floor((IMG_SIZE - dw) / 2);
      var padY = Math.floor((IMG_SIZE - dh) / 2);
      ctx.fillStyle = CFG.letterboxColor;
      ctx.fillRect(0, 0, IMG_SIZE, IMG_SIZE);
      ctx.drawImage(videoEl, padX, padY, dw, dh);
      var rgba = ctx.getImageData(0, 0, IMG_SIZE, IMG_SIZE).data;
      for (var i = 0; i < area; i++) {
        input[i] = rgba[i * 4] / CFG.pixelScale;
        input[area + i] = rgba[i * 4 + 1] / CFG.pixelScale;
        input[2 * area + i] = rgba[i * 4 + 2] / CFG.pixelScale;
      }

      var results = await runInference({
        [inputName]: new ort.Tensor('float32', input, [1, 3, IMG_SIZE, IMG_SIZE])
      });
      if (!results || closed) return out;

      // Output layout: [1, 56, N] -> 4 box, 1 conf, 17 * (x, y, conf)
      var tensor = results[outputName];
      var data = tensor.data;
      var N = tensor.dims[2];

      var best = -1, bestArea = 0;
      for (var n = 0; n < N; n++) {
        if (data[4 * N + n] < CONF_PERSON) continue;
        var a = data[2 * N + n] * data[3 * N + n];
        if (a > bestArea) { bestArea = a; best = n; }
      }
      if (best < 0) {
        resetFilters();
        return out;
      }

      var t = nowMs / 1000;
      var raw = [];
      for (var k = 0; k < CFG.keypointCount; k++) {
        raw.push({
          x: (data[(5 + 3 * k) * N + best] - padX) / scale,   // video pixels
          y: (data[(6 + 3 * k) * N + best] - padY) / scale,
          c: data[(7 + 3 * k) * N + best]
        });
      }

      // Shared OneEuro smoothing applies to every keypoint. Low-confidence
      // detections are passed through with their filter reset so stale state
      // does not pull the next valid detection off target.
      var kp = raw.map(function (p, index) {
        if (p.c <= CONF_KP) {
          filters[index] = new OneEuro();
          return p;
        }
        var s = filters[index].filter([p.x, p.y], t);
        return { x: s[0], y: s[1], c: p.c };
      });

      // Expose all 17 smoothed keypoints, normalized to the video dimensions.
      out.keypoints = kp.map(function (p) {
        return { x: p.x / vw, y: p.y / vh, c: p.c };
      });

      // Left/right sanity check (same as the Python version).
      var map = { left: ARMS.left, right: ARMS.right };
      if (kp[5].c > CONF_KP && kp[6].c > CONF_KP && kp[5].x < kp[6].x) {
        map = { left: ARMS.right, right: ARMS.left };
      }

      ['left', 'right'].forEach(function (side) {
        var pts = map[side].map(function (j) { return kp[j]; });
        if (!pts.every(function (p) { return p.c > CONF_KP; })) return;
        var angle = window.WorkoutPose.calculateAngle(pts[0], pts[1], pts[2]);
        out[side] = {
          angle: angle,
          points: pts.map(function (p) {
            return { x: p.x / vw, y: p.y / vh };   // normalized, like MediaPipe
          })
        };
      });
      return out;
    }

    return {
      model: MODEL_PATH,
      device: device,
      detect: detect,
      close: function () {
        closed = true;
        return runQueue.then(function () {
          try { session.release(); } catch (e) { /* already gone */ }
        }).catch(function () {});
      }
    };
  }

  window.WorkoutPose.createYoloTracker = createYoloTracker;
  window.WorkoutPose.getPreferredDevice = getPreferredDevice;
})();
