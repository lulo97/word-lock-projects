// Pure CPU Lerp EMA pipeline: no DOM, no window needed. Works in the browser and in Node.
(function (root, factory) {
  var isNode = typeof module === 'object' && module.exports;
  var WP = isNode ? require('./cpu-lerp-ema.js') : root.WorkoutPose;
  var api = factory(WP);
  if (isNode) {
    var run = require('./cpu-lerp-ema-pipeline-run.js');
    api.createPipeline = run.createPipeline;
    module.exports = api;
  } else {
    root.WorkoutPose = root.WorkoutPose || {};
    root.WorkoutPose.Pipeline = api;
  }
})(typeof window !== 'undefined' ? window : globalThis, function (WP) {
  'use strict';

  var SIDES = ['left', 'right'];

  function calculateAngle(a, b, c) {
    var ba = [a.x - b.x, a.y - b.y];
    var bc = [c.x - b.x, c.y - b.y];
    var denom = Math.hypot(ba[0], ba[1]) * Math.hypot(bc[0], bc[1]);
    if (denom < 1e-6) return null;
    var cos = Math.max(-1, Math.min(1, (ba[0] * bc[0] + ba[1] * bc[1]) / denom));
    return Math.acos(cos) * 180 / Math.PI;
  }

  // kpts: [[x,y] * 17] in pixels, conf: [c * 17]. Returns {left, right} like the YOLO tracker.
  function buildArmResults(kpts, conf, width, height, cfg) {
    var out = { left: null, right: null };
    if (!kpts || !conf) return out;
    var map = { left: cfg.arms.left, right: cfg.arms.right };
    if (conf[5] > cfg.confKp && conf[6] > cfg.confKp && kpts[5][0] < kpts[6][0]) {
      map = { left: cfg.arms.right, right: cfg.arms.left };
    }
    SIDES.forEach(function (side) {
      var idx = map[side];
      for (var i = 0; i < idx.length; i++) {
        if (!(conf[idx[i]] > cfg.confKp)) return;
      }
      var pts = idx.map(function (j) { return { x: kpts[j][0], y: kpts[j][1] }; });
      out[side] = {
        angle: calculateAngle(pts[0], pts[1], pts[2]),
        points: pts.map(function (p) { return { x: p.x / width, y: p.y / height }; })
      };
    });
    return out;
  }

  function createRepCounter(target, upAngle, downAngle) {
    return {
      target: target,
      reps: 0,
      stage: 'down',
      angle: null,
      visible: false,
      get done() { return this.reps >= this.target;
      },
      update: function (rawAngle) {
        if (rawAngle == null || !Number.isFinite(rawAngle)) {
          this.visible = false;
          this.angle = null;
          return;
        }
        this.visible = true;
        this.angle = rawAngle;
        if (rawAngle > downAngle) {
          this.stage = 'down';
        } else if (rawAngle < upAngle && this.stage === 'down') {
          this.stage = 'up';
          if (this.reps < this.target) this.reps += 1;
        }
      }
    };
  }

  return {
    SIDES: SIDES,
    calculateAngle: calculateAngle,
    buildArmResults: buildArmResults,
    createRepCounter: createRepCounter
  };
});
