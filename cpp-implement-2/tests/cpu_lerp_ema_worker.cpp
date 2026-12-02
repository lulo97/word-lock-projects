#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

// Boots the same inference worker the CPU Lerp EMA tracker uses and pushes one
// synthetic frame through it. No camera is needed, so this verifies that the
// off-main-thread ONNX/WASM path actually initializes and returns a result.
constexpr char kWorkerScript[] = R"JS((function () {
  function send(type) { window.app.send(type); }

  var CFG = window.appConfig.yolo;
  var worker;
  try {
    worker = new Worker(new URL(CFG.workerScript, document.baseURI).href);
  } catch (error) {
    send('cpu-lerp-ema:worker-unavailable');
    return;
  }
  send('cpu-lerp-ema:worker-created');

  var finished = false;
  var ready = false;
  function finish(type) {
    if (finished) return;
    finished = true;
    clearTimeout(timer);
    send(type);
    try { worker.terminate(); } catch (error) { /* already gone */ }
  }

  var timer = setTimeout(function () {
    finish('cpu-lerp-ema:worker-timeout');
  }, 20000);

  function sendFrame() {
    var canvas = new OffscreenCanvas(CFG.imgSize, CFG.imgSize);
    var ctx = canvas.getContext('2d');
    ctx.fillStyle = '#000';
    ctx.fillRect(0, 0, CFG.imgSize, CFG.imgSize);
    createImageBitmap(canvas).then(function (bitmap) {
      worker.postMessage({
        type: 'frame', bitmap: bitmap,
        vw: CFG.imgSize, vh: CFG.imgSize,
        now: performance.now(), seq: 1
      }, [bitmap]);
    }).catch(function () {
      finish('cpu-lerp-ema:worker-bitmap-error');
    });
  }

  worker.onerror = function () {
    finish('cpu-lerp-ema:worker-error');
  };

  worker.onmessage = function (event) {
    var message = event.data || {};
    if (message.type === 'ready' && !ready) {
      ready = true;
      send('cpu-lerp-ema:worker-ready');
      sendFrame();
      return;
    }
    if (message.type === 'result') {
      finish('cpu-lerp-ema:worker-inference');
      return;
    }
    if (message.type === 'init-error') {
      finish('cpu-lerp-ema:worker-init-error');
      return;
    }
    if (message.type === 'frame-error') {
      finish('cpu-lerp-ema:worker-frame-error');
    }
  };

  worker.postMessage({
    type: 'init',
    config: {
      modelPath: new URL(CFG.modelPath, document.baseURI).href,
      ortScript: new URL(CFG.ortScript, document.baseURI).href,
      ortWasmDir: new URL(CFG.ortWasmDir, document.baseURI).href,
      imgSize: CFG.imgSize,
      confPerson: CFG.confPerson,
      confKp: CFG.confKp,
      keypointCount: CFG.keypointCount,
      arms: CFG.arms,
      maxThreads: CFG.maxThreads,
      wasmProvider: CFG.wasmProvider,
      graphOptimizationLevel: CFG.graphOptimizationLevel,
      pixelScale: CFG.pixelScale,
      letterboxColor: CFG.letterboxColor
    }
  });
})();)JS";

}  // namespace

TEST_CASE("CPU Lerp EMA worker initializes and returns an inference result",
          "[dumbbell][cpu-lerp-ema][worker][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.args = L"--test-open-dumbbell";
    options.commandScript = kWorkerScript;
    options.env = {{L"POMODOROLOCKCPP_DUMBBELL_MOCK", L"1"}};
    options.prefix = L"PomodoroLockCpuLerpEmaWorker";
    TestApp app(options);

    REQUIRE(WaitForWindow(app.mainClass, true, 2000) != nullptr);

    const std::vector<std::string> requiredMessages{
        "cpu-lerp-ema:worker-created", "cpu-lerp-ema:worker-ready",
        "cpu-lerp-ema:worker-inference"};
    const bool messagesSeen = WaitForAllMessages(app.messageLog, requiredMessages, 25000);
    INFO("Host messages: " << ReadFile(app.messageLog));
    REQUIRE(messagesSeen);
    app.Quit();
}
