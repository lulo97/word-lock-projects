// Shared device/VRAM status reporting for workout pages (dumbbell and squat).
// The host decides which adapter is active and reports mode-specific numbers.
(function () {
  'use strict';

  function show(gpuEl, vramEl, label) {
    if (gpuEl) gpuEl.textContent = 'GPU: ' + label;
    if (vramEl) vramEl.textContent = 'VRAM: ' + label;
  }

  function whole(value) {
    return typeof value === 'number' ? value.toFixed(0) : '0';
  }

  // Starts periodic updates and returns a handle whose stop() cancels them.
  // Mock pages pass { mock: true } to show placeholders without host calls.
  function startGpuInfo(gpuEl, vramEl, options) {
    var mock = Boolean(options && options.mock);
    var stopped = false;
    var timer = null;

    async function update() {
      if (stopped) return;
      if (!window.app || !window.app.call) {
        show(gpuEl, vramEl, 'unavailable');
        return;
      }

      try {
        var info = await window.app.call('gpu:info');
        if (stopped) return;
        if (!info) {
          show(gpuEl, vramEl, 'unavailable');
          return;
        }

        if (info.mode === 'cpu') {
          if (gpuEl) gpuEl.textContent = 'Device: CPU (WASM)';
          if (vramEl) vramEl.textContent = 'VRAM: RTX 4050 = 0 MB · iGPU = 0 MB';
          return;
        }

        if (info.mode === 'igpu') {
          if (gpuEl) gpuEl.textContent = 'Device: ' + (info.name || 'Integrated GPU');
          if (vramEl) vramEl.textContent = 'VRAM: RTX 4050 = 0 MB · iGPU = active';
          return;
        }

        if (!info.available) {
          show(gpuEl, vramEl, 'RTX 4050 unavailable');
          return;
        }
        if (gpuEl) gpuEl.textContent = 'Device: ' + (info.name || 'RTX 4050');
        if (vramEl) {
          vramEl.textContent = 'VRAM: RTX 4050 = ' + whole(info.rtx4050UsedMb) +
              ' / ' + whole(info.rtx4050TotalMb) + ' MB · iGPU = 0 MB';
        }
      } catch (error) {
        if (!stopped) show(gpuEl, vramEl, 'unavailable');
      }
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
