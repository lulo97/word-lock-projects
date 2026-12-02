// Shared CPU EMA + LERP helpers for dumbbell and squat.
// EMA smooths measurements. LERP animates points between model results.
(function (root) {
    'use strict';

    var WorkoutPose = root.WorkoutPose = root.WorkoutPose || {};

    function safeAlpha(alpha) {
        var value = Number(alpha);

        if (!Number.isFinite(value)) {
            return 0.4;
        }

        return Math.max(0.01, Math.min(1, value));
    }

    function validPoint(point) {
        return point &&
            Number.isFinite(point.x) &&
            Number.isFinite(point.y);
    }

    function copyPoints(points) {
        if (!Array.isArray(points)) {
            return null;
        }

        return points.map(function (point) {
            return point ? Object.assign({}, point) : null;
        });
    }

    // Scalar EMA.
    // Example: smooth an elbow angle or another movement measurement.
    function createEma(alpha) {
        alpha = safeAlpha(alpha);

        var value = null;

        return {
            update: function (nextValue) {
                if (!Number.isFinite(nextValue)) {
                    return null;
                }

                value = value === null
                    ? nextValue
                    : alpha * nextValue + (1 - alpha) * value;

                return value;
            },

            reset: function () {
                value = null;
            }
        };
    }

    // Coordinate EMA.
    // Suitable for squat keypoints that are used directly by the counter.
    function createPointEma(alpha, minConfidence) {
        alpha = safeAlpha(alpha);
        minConfidence = Number.isFinite(minConfidence)
            ? minConfidence
            : 0.4;

        var previous = [];

        return {
            update: function (points) {
                if (!Array.isArray(points)) {
                    previous = [];
                    return null;
                }

                return points.map(function (point, index) {
                    if (!validPoint(point)) {
                        previous[index] = null;
                        return point ? Object.assign({}, point) : null;
                    }

                    // Preserve low-confidence points, but do not use them
                    // to update the EMA state.
                    if (typeof point.c === 'number' &&
                        point.c < minConfidence) {
                        previous[index] = null;
                        return Object.assign({}, point);
                    }

                    var old = previous[index];

                    var x = old
                        ? alpha * point.x + (1 - alpha) * old.x
                        : point.x;

                    var y = old
                        ? alpha * point.y + (1 - alpha) * old.y
                        : point.y;

                    previous[index] = { x: x, y: y };

                    return Object.assign({}, point, {
                        x: x,
                        y: y
                    });
                });
            },

            reset: function () {
                previous = [];
            }
        };
    }

    // LERP animation.
    // Starts from the position currently displayed and glides to the
    // newest model result, without jumping between inference frames.
    function createPointLerp(defaultIntervalMs) {
        defaultIntervalMs = Number.isFinite(defaultIntervalMs)
            ? Math.max(1, defaultIntervalMs)
            : 100;

        var from = null;
        var target = null;
        var startTime = 0;
        var lastUpdateTime = null;
        var interval = defaultIntervalMs;

        function sample(now) {
            if (!target) {
                return null;
            }

            if (!Number.isFinite(now)) {
                now = performance.now();
            }

            var amount = Math.max(
                0,
                Math.min(1, (now - startTime) / interval)
            );

            return target.map(function (point, index) {
                if (!validPoint(point)) {
                    return point ? Object.assign({}, point) : null;
                }

                var start = from && from[index];

                if (!validPoint(start)) {
                    return Object.assign({}, point);
                }

                return Object.assign({}, point, {
                    x: start.x + (point.x - start.x) * amount,
                    y: start.y + (point.y - start.y) * amount
                });
            });
        }

        return {
            update: function (points, now, lastInferTime) {
                if (!Array.isArray(points)) {
                    this.clear();
                    return null;
                }

                if (!Number.isFinite(now)) {
                    now = performance.now();
                }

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

                if (!Number.isFinite(interval) || interval < 1) {
                    interval = defaultIntervalMs;
                }

                startTime = now;
                lastUpdateTime = now;

                return copyPoints(target);
            },

            sample: sample,

            clear: function () {
                from = null;
                target = null;
                startTime = 0;
                lastUpdateTime = null;
            }
        };
    }

    WorkoutPose.createEma = createEma;
    WorkoutPose.createPointEma = createPointEma;
    WorkoutPose.createPointLerp = createPointLerp;

    if (typeof module === 'object' && module.exports) module.exports = WorkoutPose;
})(typeof window !== 'undefined' ? window : globalThis);
