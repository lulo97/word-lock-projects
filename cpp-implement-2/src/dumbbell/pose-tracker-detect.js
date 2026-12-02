(function () {
  'use strict';

  window.DumbbellPose = window.DumbbellPose || {};
  window.DumbbellPose.buildDetect = function (landmarker, ARMS, MIN_VISIBILITY) {
    return function (videoEl, timestampMs) {
      var out = { left: null, right: null };
      if (!landmarker) return out;
      var result = landmarker.detectForVideo(videoEl, timestampMs);
      var lms = result && result.landmarks && result.landmarks[0];
      if (!lms) return out;
      var width = videoEl.videoWidth || 640;
      var height = videoEl.videoHeight || 640;
      Object.keys(ARMS).forEach(function (side) {
        var ids = ARMS[side];
        var points = [ids.shoulder, ids.elbow, ids.wrist].map(function (index) { return lms[index]; });
        if (!points.every(function (p) { return p && p.visibility != null && p.visibility > MIN_VISIBILITY; })) return;
        var pixels = points.map(function (p) { return { x: p.x * width, y: p.y * height }; });
        out[side] = {
          angle: window.WorkoutPose.calculateAngle(pixels[0], pixels[1], pixels[2]),
          points: points
        };
      });
      return out;
    };
  };
})();
