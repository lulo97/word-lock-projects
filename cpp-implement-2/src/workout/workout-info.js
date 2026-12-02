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
        var gpuLabel = info.gpuName || info.name || 'GPU';

        if (info.mode === 'cpu' || info.mode === 'cpu-lerp-ema') {
          if (gpuEl) {
            gpuEl.textContent = info.mode === 'cpu-lerp-ema'
                ? 'Device: CPU (Lerp EMA / WASM)'
                : 'Device: CPU (WASM)';
          }
          if (vramEl) {
            vramEl.textContent = 'VRAM: ' + gpuLabel + ' = 0 MB · iGPU = 0 MB';
          }
          return;
        }

        if (info.mode === 'igpu') {
          if (gpuEl) gpuEl.textContent = 'Device: ' + (info.name || 'Integrated GPU');
          if (vramEl) vramEl.textContent = 'VRAM: ' + gpuLabel + ' = 0 MB · iGPU = active';
          return;
        }

        if (!info.available) {
          show(gpuEl, vramEl, gpuLabel + ' unavailable');
          return;
        }
        if (gpuEl) gpuEl.textContent = 'Device: ' + (info.name || gpuLabel);
        if (vramEl) {
          vramEl.textContent = 'VRAM: ' + gpuLabel + ' = ' + whole(info.gpuUsedMb) +
              ' / ' + whole(info.gpuTotalMb) + ' MB · iGPU = 0 MB';
        }
      } catch (error) {
        if (!stopped) show(gpuEl, vramEl, 'unavailable');
      }
    }

    if (mock) {
      show(gpuEl, vramEl, 'unavailable (mock)');
    } else {
      update();
      timer = setInterval(update, window.appConfig.app.gpuRefreshMs);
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
