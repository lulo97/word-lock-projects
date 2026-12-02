(function (root, factory) {
  var isNode = typeof module === 'object' && module.exports;
  var WP = isNode ? require('./cpu-lerp-ema.js') : root.WorkoutPose;
  var api = factory(WP);
  if (isNode) { module.exports = api;
  } else {
    root.WorkoutPose = root.WorkoutPose || {};
    root.WorkoutPose.Pipeline = root.WorkoutPose.Pipeline || {};
    root.WorkoutPose.Pipeline.createPipeline = api.createPipeline;
  }
})(typeof window !== 'undefined' ? window : globalThis, function (WP) {
  'use strict';
  var SIDES = ['left', 'right'];
  function pixelPoint(point, width, height) {
    if (!point || !Number.isFinite(point.x) || !Number.isFinite(point.y)) {
      return { x_float: null, y_float: null, x_px: null, y_px: null };
    }
    var x = (1 - point.x) * width; // matches Python FLIP_HORIZONTAL
    var y = point.y * height;
    return { x_float: Number(x.toFixed(2)), y_float: Number(y.toFixed(2)), x_px: Math.round(x), y_px: Math.round(y) };
  }
  // cfg: { emaAlpha, lerpIntervalMs, holdResults, target, upAngle, downAngle }
  function createPipeline(cfg) {
    var ema = {}, lerp = {}, hold = {}, lastGood = {}, arms = {};
    var lastInferMs = null;
    SIDES.forEach(function (side) {
      ema[side] = WP.createEma(cfg.emaAlpha);
      lerp[side] = WP.createPointLerp(cfg.lerpIntervalMs);
      arms[side] = {
        target: cfg.target, reps: 0, stage: 'down', angle: null, visible: false,
        get done() { return this.reps >= this.target;
        },
        update: function (rawAngle) {
          if (rawAngle == null || !Number.isFinite(rawAngle)) { this.visible = false;
          this.angle = null;
          return;
          }
          this.visible = true;
          this.angle = rawAngle;
          if (rawAngle > cfg.downAngle) { this.stage = 'down';
          }
          else if (rawAngle < cfg.upAngle && this.stage === 'down') { this.stage = 'up';
          if (this.reps < this.target) this.reps += 1;
          }
        }
      };
      hold[side] = 0;
      lastGood[side] = { angle: null, points: null };
    });
    function resetArm(side) { hold[side] = 0;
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
        if (rawAngle != null) lastGood[side] = { angle: ema[side].update(rawAngle), points: arm.points };
        return Number.isFinite(lastGood[side].angle) ? lastGood[side].angle : null;
      }
      hold[side] += 1;
      if (hold[side] > cfg.holdResults) { resetArm(side);
      return null;
      }
      return Number.isFinite(lastGood[side].angle) ? lastGood[side].angle : null;
    }
    return {
      arms: arms,
      process: function (result, now, smooth) {
        SIDES.forEach(function (side) {
          var arm = result && result[side] ? result[side] : null;
          arms[side].update(smooth ? smoothArm(side, arm, now) : (arm ? arm.angle : null));
        });
        lastInferMs = now;
      },
      sample: function (side, now) { return lerp[side].sample(now);
      },
      snapshot: function (side, now, width, height) {
        var arm = arms[side], pts = lerp[side].sample(now), names = ['shoulder', 'elbow', 'wrist'], points = {};
        for (var i = 0; i < names.length; i++) points[names[i]] = pixelPoint(pts && pts[i] ? pts[i] : null, width, height);
        return { visible: arm.visible === true, stage: arm.stage, reps: arm.reps,
          angle_ema: Number.isFinite(arm.angle) ? Number(arm.angle.toFixed(2)) : null, points: points };
      }
    };
  }
  return { createPipeline: createPipeline };
});
