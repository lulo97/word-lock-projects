(function () {
  'use strict';

  var Y = window.WorkoutPose._yolo;
  var C = Y.C, CFG = C.CFG;

  Y.attachDetect = function (S) {
    S.detect = async function (videoEl, nowMs) {
      var out = { left: null, right: null, keypoints: null };
      var vw = videoEl.videoWidth, vh = videoEl.videoHeight;
      if (S.closed || !vw || !vh) return out;

      // Letterbox the video into IMG_SIZE x IMG_SIZE.
      var scale = Math.min(C.IMG_SIZE / vw, C.IMG_SIZE / vh);
      var dw = Math.round(vw * scale), dh = Math.round(vh * scale);
      var padX = Math.floor((C.IMG_SIZE - dw) / 2);
      var padY = Math.floor((C.IMG_SIZE - dh) / 2);
      S.ctx.fillStyle = CFG.letterboxColor;
      S.ctx.fillRect(0, 0, C.IMG_SIZE, C.IMG_SIZE);
      S.ctx.drawImage(videoEl, padX, padY, dw, dh);
      var rgba = S.ctx.getImageData(0, 0, C.IMG_SIZE, C.IMG_SIZE).data;
      for (var i = 0; i < S.area; i++) {
        S.input[i] = rgba[i * 4] / CFG.pixelScale;
        S.input[S.area + i] = rgba[i * 4 + 1] / CFG.pixelScale;
        S.input[2 * S.area + i] = rgba[i * 4 + 2] / CFG.pixelScale;
      }

      var results = await S.runInference({
        [S.inputName]: new ort.Tensor('float32', S.input, [1, 3, C.IMG_SIZE, C.IMG_SIZE])
      });
      if (!results || S.closed) return out;

      // Output layout: [1, 56, N] -> 4 box, 1 conf, 17 * (x, y, conf)
      var tensor = results[S.outputName];
      var data = tensor.data;
      var N = tensor.dims[2];
      var best = -1, bestArea = 0;
      for (var n = 0; n < N; n++) {
        if (data[4 * N + n] < C.CONF_PERSON) continue;
        var a = data[2 * N + n] * data[3 * N + n];
        if (a > bestArea) { bestArea = a;
        best = n;
        }
      }
      if (best < 0) { S.resetFilters();
      return out;
      }

      var t = nowMs / 1000;
      var raw = [];
      for (var k = 0; k < CFG.keypointCount; k++) {
        raw.push({
          x: (data[(5 + 3 * k) * N + best] - padX) / scale,
          y: (data[(6 + 3 * k) * N + best] - padY) / scale,
          c: data[(7 + 3 * k) * N + best]
        });
      }

      // Shared OneEuro smoothing applies to every keypoint. Low-confidence
      // detections are passed through with their filter reset so stale state
      // does not pull the next valid detection off target.
      // CPU Lerp EMA bypasses OneEuro and lets the workout-specific EMA/LERP
      // pipeline smooth the raw model output instead.
      var kp = raw;
      if (!S.useCpuLerpEma) {
        kp = raw.map(function (p, index) {
          if (p.c <= C.CONF_KP) { S.filters[index] = new Y.OneEuro();
          return p;
          }
          var s = S.filters[index].filter([p.x, p.y], t);
          return { x: s[0], y: s[1], c: p.c };
        });
      }

      // Expose all 17 smoothed keypoints, normalized to the video dimensions.
      out.keypoints = kp.map(function (p) { return { x: p.x / vw, y: p.y / vh, c: p.c }; });

      // Left/right sanity check (same as the Python version).
      var map = { left: C.ARMS.left, right: C.ARMS.right };
      if (kp[5].c > C.CONF_KP && kp[6].c > C.CONF_KP && kp[5].x < kp[6].x) {
        map = { left: C.ARMS.right, right: C.ARMS.left };
      }

      ['left', 'right'].forEach(function (side) {
        var pts = map[side].map(function (j) { return kp[j]; });
        if (!pts.every(function (p) { return p.c > C.CONF_KP; })) return;
        var angle = window.WorkoutPose.calculateAngle(pts[0], pts[1], pts[2]);
        out[side] = {
          angle: angle,
          points: pts.map(function (p) { return { x: p.x / vw, y: p.y / vh }; })
        };
      });
      return out;
    };
  };
})();
