// Pure CPU Lerp EMA pipeline: no DOM, no window needed. Works in the browser and in Node.
(function (root, factory) {
  var isNode = typeof module === 'object' && module.exports;
  var WP = isNode ? require('./cpu-lerp-ema.js') : root.WorkoutPose;
  var api = factory(WP);
  if (isNode) {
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
      get done() { return this.reps >= this.target; },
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

  function pixelPoint(point, width, height) {
    if (!point || !Number.isFinite(point.x) || !Number.isFinite(point.y)) {
      return { x_float: null, y_float: null, x_px: null, y_px: null };
    }
    var x = (1 - point.x) * width;   // matches Python FLIP_HORIZONTAL
    var y = point.y * height;
    return {
      x_float: Number(x.toFixed(2)),
      y_float: Number(y.toFixed(2)),
      x_px: Math.round(x),
      y_px: Math.round(y)
    };
  }

  // cfg: { emaAlpha, lerpIntervalMs, holdResults, target, upAngle, downAngle }
  function createPipeline(cfg) {
    var ema = {}, lerp = {}, hold = {}, lastGood = {}, arms = {};
    var lastInferMs = null;

    SIDES.forEach(function (side) {
      ema[side] = WP.createEma(cfg.emaAlpha);
      lerp[side] = WP.createPointLerp(cfg.lerpIntervalMs);
      arms[side] = createRepCounter(cfg.target, cfg.upAngle, cfg.downAngle);
      hold[side] = 0;
      lastGood[side] = { angle: null, points: null };
    });

    function resetArm(side) {
      hold[side] = 0;
      lastGood[side] = { angle: null, points: null };
      ema[side].reset();
      lerp[side].clear();
    }

    function smoothArm(side, arm, now) {
      var rawAngle = arm && Number.isFinite(arm.angle) ? arm.angle : null;
      var hasPoints = arm && Array.isArray(arm.points) && arm.points.length === 3;

      if (hasPoints) {
        hold[side] = 0;
        lerp[side].update(arm.points, now, lastInferMs);
        if (rawAngle != null) {
          lastGood[side] = { angle: ema[side].update(rawAngle), points: arm.points };
        }
        return Number.isFinite(lastGood[side].angle) ? lastGood[side].angle : null;
      }

      hold[side] += 1;
      if (hold[side] > cfg.holdResults) {
        resetArm(side);
        return null;
      }
      return Number.isFinite(lastGood[side].angle) ? lastGood[side].angle : null;
    }

    return {
      arms: arms,
      // result: { left, right }. smooth=false means "use the raw angle" (non CPU-Lerp-EMA modes).
      process: function (result, now, smooth) {
        SIDES.forEach(function (side) {
          var arm = result && result[side] ? result[side] : null;
          var angle = smooth ? smoothArm(side, arm, now) : (arm ? arm.angle : null);
          arms[side].update(angle);
        });
        lastInferMs = now;
      },
      sample: function (side, now) { return lerp[side].sample(now); },
      snapshot: function (side, now, width, height) {
        var arm = arms[side];
        var pts = lerp[side].sample(now);
        var names = ['shoulder', 'elbow', 'wrist'];
        var points = {};
        for (var i = 0; i < names.length; i++) {
          points[names[i]] = pixelPoint(pts && pts[i] ? pts[i] : null, width, height);
        }
        return {
          visible: arm.visible === true,
          stage: arm.stage,
          reps: arm.reps,
          angle_ema: Number.isFinite(arm.angle) ? Number(arm.angle.toFixed(2)) : null,
          points: points
        };
      }
    };
  }

  return {
    calculateAngle: calculateAngle,
    buildArmResults: buildArmResults,
    createRepCounter: createRepCounter,
    createPipeline: createPipeline
  };
});
