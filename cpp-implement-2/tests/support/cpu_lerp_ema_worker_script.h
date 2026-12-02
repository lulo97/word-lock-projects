#pragma once

inline constexpr char kWorkerScript[] = R"JS((function () {
  function send(type) { window.app.send(type); }
  var CFG = window.appConfig.yolo;
  var worker;
  try { worker = new Worker(new URL(CFG.workerScript, document.baseURI).href); }
  catch (error) { send('cpu-lerp-ema:worker-unavailable'); return; }
  send('cpu-lerp-ema:worker-created');
  var finished = false, ready = false;
  function finish(type) {
    if (finished) return;
    finished = true;
    clearTimeout(timer);
    send(type);
    try { worker.terminate(); } catch (error) { /* already gone */ }
  }
  var timer = setTimeout(function () { finish('cpu-lerp-ema:worker-timeout'); }, 20000);
  function sendFrame() {
    var canvas = new OffscreenCanvas(CFG.imgSize, CFG.imgSize);
    var ctx = canvas.getContext('2d');
    ctx.fillStyle = '#000';
    ctx.fillRect(0, 0, CFG.imgSize, CFG.imgSize);
    createImageBitmap(canvas).then(function (bitmap) {
      worker.postMessage({ type: 'frame', bitmap: bitmap, vw: CFG.imgSize, vh: CFG.imgSize, now: performance.now(), seq: 1 }, [bitmap]);
    }).catch(function () { finish('cpu-lerp-ema:worker-bitmap-error'); });
  }
  worker.onerror = function () { finish('cpu-lerp-ema:worker-error'); };
  worker.onmessage = function (event) {
    var message = event.data || {};
    if (message.type === 'ready' && !ready) { ready = true; send('cpu-lerp-ema:worker-ready'); sendFrame(); return; }
    if (message.type === 'result') { finish('cpu-lerp-ema:worker-inference'); return; }
    if (message.type === 'init-error') { finish('cpu-lerp-ema:worker-init-error'); return; }
    if (message.type === 'frame-error') { finish('cpu-lerp-ema:worker-frame-error'); }
  };
  worker.postMessage({ type: 'init', config: {
    modelPath: new URL(CFG.modelPath, document.baseURI).href,
    ortScript: new URL(CFG.ortScript, document.baseURI).href,
    ortWasmDir: new URL(CFG.ortWasmDir, document.baseURI).href,
    imgSize: CFG.imgSize, confPerson: CFG.confPerson, confKp: CFG.confKp,
    keypointCount: CFG.keypointCount, arms: CFG.arms, maxThreads: CFG.maxThreads,
    wasmProvider: CFG.wasmProvider, graphOptimizationLevel: CFG.graphOptimizationLevel,
    pixelScale: CFG.pixelScale, letterboxColor: CFG.letterboxColor
  }});
})();)JS";
