(function () {
  'use strict';

  var Y = window.WorkoutPose._yolo;
  var C = Y.C, CFG = C.CFG;

  Y.createWorkerTracker = function () {
    return new Promise(function (resolve) {
      if (!C.WORKER_SCRIPT || typeof Worker !== 'function' ||
          typeof createImageBitmap !== 'function') { resolve(null); return; }

      var worker;
      try { worker = new Worker(C.WORKER_SCRIPT); }
      catch (error) {
        console.warn('Cannot start the YOLO worker:', error);
        resolve(null);
        return;
      }

      var state = { settled: false, closed: false, pending: null, capturing: false, seqCounter: 0, resolve: resolve };
      var workerTimeoutMs = window.__POMODOROLOCKCPP_CPU_LERP_EMA_REFERENCE__
          ? Math.min(CFG.workerStartTimeoutMs, 6000) : CFG.workerStartTimeoutMs;
      state.timer = setTimeout(function () {
        if (state.settled) return;
        state.settled = true;
        worker.terminate();
        console.warn('YOLO worker did not start in time');
        resolve(null);
      }, workerTimeoutMs);

      state.failPending = function () {
        if (!state.pending) return;
        var waiter = state.pending;
        state.pending = null;
        waiter.resolve(Y.emptyResult());
      };

      var tracker = {
        model: C.MODEL_PATH, device: CFG.labels.cpuLerpEma, useCpuLerpEma: true,
        detect: async function (source, nowMs) {
          if (state.closed || state.capturing || state.pending) return Y.emptyResult();
          var vw = source.videoWidth || source.width;
          var vh = source.videoHeight || source.height;
          if (!vw || !vh) return Y.emptyResult();
          state.capturing = true;
          var bitmap;
          try { bitmap = await createImageBitmap(source); }
          catch (error) {
            state.capturing = false;
            return Y.emptyResult();
          }
          state.capturing = false;
          if (state.closed) {
            if (bitmap && bitmap.close) bitmap.close();
            return Y.emptyResult();
          }
          var seq = ++state.seqCounter;
          return new Promise(function (done) {
            state.pending = { seq: seq, resolve: done };
            try {
              worker.postMessage({ type: 'frame', bitmap: bitmap, vw: vw, vh: vh, now: nowMs, seq: seq }, [bitmap]);
            } catch (error) {
              state.pending = null;
              if (bitmap && bitmap.close) bitmap.close();
              done(Y.emptyResult());
            }
          });
        },
        close: function () {
          state.closed = true;
          state.failPending();
          try { worker.terminate(); } catch (error) { /* already gone */ }
        }
      };

      Y.setupWorkerHandlers(worker, state, tracker);

      worker.postMessage({
        type: 'init',
        config: {
          modelPath: C.WORKER_MODEL_PATH, ortScript: C.ORT_SCRIPT, ortWasmDir: C.ORT_WASM_DIR,
          imgSize: C.IMG_SIZE, confPerson: C.CONF_PERSON, confKp: C.CONF_KP,
          keypointCount: CFG.keypointCount, arms: C.ARMS, maxThreads: CFG.maxThreads,
          wasmProvider: CFG.wasmProvider, graphOptimizationLevel: CFG.graphOptimizationLevel,
          pixelScale: CFG.pixelScale, letterboxColor: CFG.letterboxColor
        }
      });
    });
  };
})();
