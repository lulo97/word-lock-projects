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

self.importScripts("yolo-worker-decode.js", "yolo-worker-run.js");

function initError(message) {
  self.postMessage({ type: "init-error", message: String(message || "unknown") });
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
    (self.navigator && self.navigator.hardwareConcurrency) || 1
  );
  session = await self.ort.InferenceSession.create(CFG.modelPath, {
    executionProviders: [CFG.wasmProvider],
    graphOptimizationLevel: CFG.graphOptimizationLevel
  });
  inputName = session.inputNames[0];
  outputName = session.outputNames[0];
  canvas = new self.OffscreenCanvas(CFG.imgSize, CFG.imgSize);
  ctx = canvas.getContext("2d", { willReadFrequently: true });
  area = CFG.imgSize * CFG.imgSize;
  input = new Float32Array(3 * area);
  // Warm up so the first real frame does not pay the compile cost.
  await session.run({
    [inputName]: new self.ort.Tensor("float32", new Float32Array(3 * area), [1, 3, CFG.imgSize, CFG.imgSize])
  });
  self.postMessage({
    type: "ready",
    isolated: !!self.crossOriginIsolated,
    threads: self.ort.env.wasm.numThreads
  });
}

self.onmessage = function (event) {
  var message = event.data;
  if (!message) return;
  if (message.type === "init") {
    init(message.config).catch(function (error) { initError(error.message); });
    return;
  }
  if (message.type === "frame") {
    runFrame(message);
  }
};
