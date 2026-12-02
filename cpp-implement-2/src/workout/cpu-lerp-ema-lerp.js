// LERP animation for CPU Lerp EMA. Loaded after cpu-lerp-ema.js.
(function (root) {
    'use strict';

    var WorkoutPose = root.WorkoutPose = root.WorkoutPose || {};
    var validPoint = WorkoutPose._validPoint || function (point) {
        return point && Number.isFinite(point.x) && Number.isFinite(point.y);
    };
    var copyPoints = WorkoutPose._copyPoints || function (points) {
        if (!Array.isArray(points)) return null;
        return points.map(function (point) { return point ? Object.assign({}, point) : null; });
    };

    // LERP animation.
    // Starts from the position currently displayed and glides to the
    // newest model result, without jumping between inference frames.
    function createPointLerp(defaultIntervalMs) {
        defaultIntervalMs = Number.isFinite(defaultIntervalMs) ? Math.max(1, defaultIntervalMs) : 100;
        var from = null;
        var target = null;
        var startTime = 0;
        var lastUpdateTime = null;
        var interval = defaultIntervalMs;

        function sample(now) {
            if (!target) return null;
            if (!Number.isFinite(now)) now = performance.now();
            var amount = Math.max(0, Math.min(1, (now - startTime) / interval));
            return target.map(function (point, index) {
                if (!validPoint(point)) return point ? Object.assign({}, point) : null;
                var start = from && from[index];
                if (!validPoint(start)) return Object.assign({}, point);
                return Object.assign({}, point, {
                    x: start.x + (point.x - start.x) * amount,
                    y: start.y + (point.y - start.y) * amount
                });
            });
        }

        return {
            update: function (points, now, lastInferTime) {
                if (!Array.isArray(points)) { this.clear();
                return null;
                }
                if (!Number.isFinite(now)) now = performance.now();
                // Continue from the position currently on screen.
                var currentlyDisplayed = sample(now);
                from = currentlyDisplayed || copyPoints(points);
                target = copyPoints(points);
                // Match Python: interval comes from the global previous inference
                // timestamp, not the arm's last good update.
                var dtSource = Number.isFinite(lastInferTime) ? lastInferTime : lastUpdateTime;
                if (dtSource !== null) {
                    var dt = Math.max(30, now - dtSource);
                    interval = 0.7 * interval + 0.3 * dt;
                }
                if (!Number.isFinite(interval) || interval < 1) interval = defaultIntervalMs;
                startTime = now;
                lastUpdateTime = now;
                return copyPoints(target);
            },
            sample: sample,
            clear: function () { from = null;
            target = null;
            startTime = 0;
            lastUpdateTime = null;
            }
        };
    }

    WorkoutPose.createPointLerp = createPointLerp;
    if (typeof module === 'object' && module.exports) module.exports = WorkoutPose;
})(typeof window !== 'undefined' ? window : globalThis);
