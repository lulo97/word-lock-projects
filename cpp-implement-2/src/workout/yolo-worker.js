// CPU-only YOLO11-Pose inference worker for the CPU Lerp EMA mode.
// Preprocessing, ONNX inference and output decoding all run off the WebView
// main thread so the camera and interpolated overlay keep repainting smoothly.
// Only the WASM execution provider is used; WebGPU modes stay on the page.
"use strict";

var CFG = null;
var session = null;
var inputName = "";
var outputName = "";
var canvas = null;
var ctx = null;
var area = 0;
var input = null;

function initError(message) {
  self.postMessage({
    type: "init-error",
    message: String(message || "unknown"),
  });
}

function calculateAngle(a, b, c) {
  var ba = [a.x - b.x, a.y - b.y];
  var bc = [c.x - b.x, c.y - b.y];

  var denom = Math.hypot(ba[0], ba[1]) * Math.hypot(bc[0], bc[1]);

  // Match Python: invalid when the denominator is below 1e-6.
  if (denom < 1e-6) return null;

  var cos = Math.max(-1, Math.min(1, (ba[0] * bc[0] + ba[1] * bc[1]) / denom));

  return (Math.acos(cos) * 180) / Math.PI;
}

async function init(config) {
  CFG = config;

  if (typeof self.OffscreenCanvas !== "function") {
    initError("OffscreenCanvas is not available in the inference worker");
    return;
  }

  if (!self.ort) self.importScripts(CFG.ortScript);

  self.ort.env.wasm.wasmPaths = CFG.ortWasmDir;
  self.ort.env.wasm.numThreads = Math.min(
    CFG.maxThreads,
    (self.navigator && self.navigator.hardwareConcurrency) || 1,
  );

  session = await self.ort.InferenceSession.create(CFG.modelPath, {
    executionProviders: [CFG.wasmProvider],
    graphOptimizationLevel: CFG.graphOptimizationLevel,
  });

  inputName = session.inputNames[0];
  outputName = session.outputNames[0];

  canvas = new self.OffscreenCanvas(CFG.imgSize, CFG.imgSize);
  ctx = canvas.getContext("2d", { willReadFrequently: true });
  area = CFG.imgSize * CFG.imgSize;
  input = new Float32Array(3 * area);

  // Warm up so the first real frame does not pay the compile cost.
  await session.run({
    [inputName]: new self.ort.Tensor("float32", new Float32Array(3 * area), [
      1,
      3,
      CFG.imgSize,
      CFG.imgSize,
    ]),
  });

  self.postMessage({
    type: "ready",
    isolated: !!self.crossOriginIsolated,
    threads: self.ort.env.wasm.numThreads,
  });
}

function emptyResult() {
  return { left: null, right: null, keypoints: null };
}

function boxIoU(a, b) {
  var x1 = Math.max(a.x1, b.x1);
  var y1 = Math.max(a.y1, b.y1);
  var x2 = Math.min(a.x2, b.x2);
  var y2 = Math.min(a.y2, b.y2);

  var intersection = Math.max(0, x2 - x1) * Math.max(0, y2 - y1);

  var union = a.area + b.area - intersection;

  return union > 0 ? intersection / union : 0;
}

async function runFrame(message) {
  var bitmap = message.bitmap;
  var vw = message.vw;
  var vh = message.vh;
  var out = emptyResult();

  try {
    var imgSize = CFG.imgSize;

    // Letterbox exactly like the main-thread tracker.
    var scale = Math.min(imgSize / vw, imgSize / vh);
    var dw = Math.round(vw * scale);
    var dh = Math.round(vh * scale);
    var padX = Math.floor((imgSize - dw) / 2);
    var padY = Math.floor((imgSize - dh) / 2);

    ctx.fillStyle = CFG.letterboxColor;
    ctx.fillRect(0, 0, imgSize, imgSize);
    ctx.drawImage(bitmap, padX, padY, dw, dh);



    var rgba = ctx.getImageData(0, 0, imgSize, imgSize).data;
    for (var i = 0; i < area; i++) {
      input[i] = rgba[i * 4] / CFG.pixelScale;
      input[area + i] = rgba[i * 4 + 1] / CFG.pixelScale;
      input[2 * area + i] = rgba[i * 4 + 2] / CFG.pixelScale;
    }

    var results = await session.run({
      [inputName]: new self.ort.Tensor("float32", input, [
        1,
        3,
        imgSize,
        imgSize,
      ]),
    });

    // Output layout: [1, 56, N] -> 4 box, 1 conf, 17 * (x, y, conf)
    var tensor = results[outputName];
    var data = tensor.data;
    var N = tensor.dims[2];

    // Match Ultralytics confidence filtering and NMS.
    var candidates = [];

    for (var n = 0; n < N; n++) {
      var score = data[4 * N + n];

      if (!(score > CFG.confPerson)) continue;

      var cx = data[n];
      var cy = data[N + n];
      var bw = data[2 * N + n];
      var bh = data[3 * N + n];

      if (!(bw > 0 && bh > 0)) continue;

      candidates.push({
        index: n,
        score: score,
        x1: cx - bw / 2,
        y1: cy - bh / 2,
        x2: cx + bw / 2,
        y2: cy + bh / 2,
        area: bw * bh,
      });
    }

    // Ultralytics NMS processes candidates by descending confidence.
    candidates.sort(function (a, b) {
      return b.score - a.score;
    });

    var kept = [];
    var NMS_IOU = 0.5;
    var MAX_DET = 300;

    for (var i = 0; i < candidates.length; i++) {
      var candidate = candidates[i];
      var suppressed = false;

      for (var j = 0; j < kept.length; j++) {
        if (boxIoU(candidate, kept[j]) > NMS_IOU) {
          suppressed = true;
          break;
        }
      }

      if (!suppressed) {
        kept.push(candidate);
        if (kept.length >= MAX_DET) break;
      }
    }

    // Python selects the largest-area detection AFTER NMS.
    var best = -1;
    var bestArea = 0;

    for (var i = 0; i < kept.length; i++) {
      if (kept[i].area > bestArea) {
        bestArea = kept[i].area;
        best = kept[i].index;
      }
    }

    if (best < 0) {
      self.postMessage({
        type: "result",
        seq: message.seq,
        now: message.now,
        left: null,
        right: null,
        keypoints: null,
      });
      return;
    }

    var raw = [];
    for (var k = 0; k < CFG.keypointCount; k++) {
      var x = (data[(5 + 3 * k) * N + best] - padX) / scale;
      var y = (data[(6 + 3 * k) * N + best] - padY) / scale;
      var conf = data[(7 + 3 * k) * N + best];

      // Match Python/Ultralytics coordinate clipping.
      x = Math.max(0, Math.min(vw, x));
      y = Math.max(0, Math.min(vh, y));

      raw.push({ x: x, y: y, c: conf });
    }

    // CPU Lerp EMA deliberately bypasses OneEuro; the workout layer applies
    // its own EMA/LERP to these raw keypoints.
    out.keypoints = raw.map(function (p) {
      return { x: p.x / vw, y: p.y / vh, c: p.c };
    });

    var map = { left: CFG.arms.left, right: CFG.arms.right };
    if (raw[5].c > CFG.confKp && raw[6].c > CFG.confKp && raw[5].x < raw[6].x) {
      map = { left: CFG.arms.right, right: CFG.arms.left };
    }

    ["left", "right"].forEach(function (side) {
      var pts = map[side].map(function (j) {
        return raw[j];
      });
      if (
        !pts.every(function (p) {
          return p.c > CFG.confKp;
        })
      )
        return;
      out[side] = {
        angle: calculateAngle(pts[0], pts[1], pts[2]),
        points: pts.map(function (p) {
          return { x: p.x / vw, y: p.y / vh };
        }),
      };
    });

    self.postMessage({
      type: "result",
      seq: message.seq,
      now: message.now,
      left: out.left,
      right: out.right,
      keypoints: out.keypoints,
    });
  } catch (error) {
    self.postMessage({
      type: "frame-error",
      seq: message.seq,
      message: String(error),
    });
  } finally {
    if (bitmap && typeof bitmap.close === "function") bitmap.close();
  }
}

self.onmessage = function (event) {
  var message = event.data;
  if (!message) return;
  if (message.type === "init") {
    init(message.config).catch(function (error) {
      initError(error.message);
    });
    return;
  }
  if (message.type === "frame") {
    runFrame(message);
  }
};
