(function () {
  'use strict';

  var Y = window.WorkoutPose._yolo;
  var CFG = Y.C.CFG;

  Y.setupWorkerHandlers = function (worker, state, tracker) {
    worker.onmessage = function (event) {
      var message = event.data;
      if (!message) return;
      if (message.type === 'ready') {
        if (state.settled) return;
        state.settled = true;
        clearTimeout(state.timer);
        tracker.device = CFG.labels.cpuLerpEma + ' [isolated=' + message.isolated + ' threads=' + message.threads + ']';
        console.log('YOLO running on CPU (Lerp EMA worker)');
        state.resolve(tracker);
        return;
      }
      if (message.type === 'init-error') {
        if (state.settled) return;
        state.settled = true;
        clearTimeout(state.timer);
        try { worker.terminate(); } catch (error) { /* already gone */ }
        console.warn('YOLO worker init failed:', message.message);
        state.resolve(null);
        return;
      }
      if (message.type === 'result') {
        if (state.pending && message.seq === state.pending.seq) {
          var waiter = state.pending;
          state.pending = null;
          waiter.resolve({ left: message.left, right: message.right, keypoints: message.keypoints });
        }
        return;
      }
      if (message.type === 'frame-error') {
        if (state.pending && message.seq === state.pending.seq) state.failPending();
      }
    };

    worker.onerror = function (event) {
      console.warn('YOLO worker error:', event && event.message);
      if (!state.settled) {
        state.settled = true;
        clearTimeout(state.timer);
        try { worker.terminate(); } catch (error) { /* already gone */ }
        state.resolve(null);
        return;
      }
      state.failPending();
    };
  };
})();
