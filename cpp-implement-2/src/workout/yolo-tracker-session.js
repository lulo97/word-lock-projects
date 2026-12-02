(function () {
  'use strict';

  var Y = window.WorkoutPose._yolo;
  var C = Y.C, CFG = C.CFG;

  async function createYoloTracker() {
    var head = null;
    try { head = await fetch(C.MODEL_PATH, { method: 'HEAD' });
    } catch (e) { head = null;
    }
    if (!head || !head.ok) throw new Error('YOLO model is not installed: ' + C.MODEL_PATH);

    var preferredDevice = await Y.getPreferredDevice();
    var gpuName = await Y.getGpuName();
    var useCpuLerpEma = preferredDevice === CFG.devices.cpuLerpEma;

    if (useCpuLerpEma) {
      var workerTracker = await Y.createWorkerTracker();
      if (workerTracker) return workerTracker;
      if (window.__POMODOROLOCKCPP_CPU_LERP_EMA_REFERENCE__) {
        throw new Error('Reference test failed: CPU Lerp EMA worker could not initialize');
      }
      console.warn('CPU Lerp EMA worker unavailable; using the main thread');
    }

    var created = await Y.createSession(preferredDevice, useCpuLerpEma, gpuName);
    var session = created.session;
    var device = created.device;
    var inputName = session.inputNames[0];
    var outputName = session.outputNames[0];
    var canvas = document.createElement('canvas');
    canvas.width = canvas.height = C.IMG_SIZE;
    var ctx = canvas.getContext('2d', { willReadFrequently: true });
    var area = C.IMG_SIZE * C.IMG_SIZE;
    var input = new Float32Array(3 * area);
    var filters = [];
    function freshFilters() { filters.length = 0;
    for (var i = 0; i < CFG.keypointCount; i++) filters.push(new Y.OneEuro());
    }
    freshFilters();
    var closed = false;
    var runQueue = Promise.resolve();
    function runInference(feeds) {
      var pending = runQueue.then(function () { if (closed) return null; return session.run(feeds); });
      runQueue = pending.catch(function () {});
      return pending;
    }
    await runInference({ [inputName]: new ort.Tensor('float32', new Float32Array(3 * area), [1, 3, C.IMG_SIZE, C.IMG_SIZE]) });

    var S = {
      closed: false, useCpuLerpEma: useCpuLerpEma, ctx: ctx, area: area, input: input,
      filters: filters, runInference: runInference, inputName: inputName, outputName: outputName,
      resetFilters: freshFilters
    };
    Y.attachDetect(S);

    return {
      model: C.MODEL_PATH, device: device, useCpuLerpEma: useCpuLerpEma, detect: S.detect,
      close: function () {
        S.closed = true;
        return runQueue.then(function () { try { session.release(); } catch (e) { /* already gone */ } })
          .catch(function () {});
      }
    };
  }

  window.WorkoutPose.createYoloTracker = createYoloTracker;
})();
