// Shared GPU/VRAM status reporting for workout pages (dumbbell and squat).
// Uses the host 'gpu:info' bridge call and polls while the task is active.
(function () {
  'use strict';

  function show(gpuEl, vramEl, label) {
    if (gpuEl) gpuEl.textContent = 'GPU: ' + label;
    if (vramEl) vramEl.textContent = 'VRAM: ' + label;
  }

  // Starts periodic updates and returns a handle whose stop() cancels them.
  // Mock pages pass { mock: true } to show placeholders without host calls.
  function startGpuInfo(gpuEl, vramEl, options) {
    var mock = Boolean(options && options.mock);
    var stopped = false;
    var timer = null;

    function update() {
      if (stopped) return;
      if (!window.app || !window.app.call) {
        show(gpuEl, vramEl, 'unavailable');
        return;
      }
      window.app.call('gpu:info').then(function (info) {
        if (stopped) return;
        if (!info || !info.available) {
          show(gpuEl, vramEl, 'unavailable');
          return;
        }
        if (gpuEl) gpuEl.textContent = 'GPU: ' + (info.name || 'unknown GPU');
        if (!vramEl) return;
        if (typeof info.usedMb === 'number' && typeof info.totalMb === 'number') {
          vramEl.textContent = 'VRAM: ' + info.usedMb.toFixed(0) + ' / ' +
              info.totalMb.toFixed(0) + ' MB';
        } else if (typeof info.totalMb === 'number') {
          vramEl.textContent = 'VRAM: ' + info.totalMb.toFixed(0) + ' MB';
        } else {
          vramEl.textContent = 'VRAM: unavailable';
        }
      }).catch(function () {
        if (!stopped) show(gpuEl, vramEl, 'unavailable');
      });
    }

    if (mock) {
      show(gpuEl, vramEl, 'unavailable (mock)');
    } else {
      update();
      timer = setInterval(update, 2000);
    }

    return {
      stop: function () {
        stopped = true;
        if (timer !== null) clearInterval(timer);
      }
    };
  }

  window.WorkoutPose = window.WorkoutPose || {};
  window.WorkoutPose.startGpuInfo = startGpuInfo;
})();
