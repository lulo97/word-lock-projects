// Shared CPU EMA + LERP helpers for dumbbell and squat.
// EMA smooths measurements. LERP animates points between model results.
(function (root) {
    'use strict';

    var WorkoutPose = root.WorkoutPose = root.WorkoutPose || {};

    function safeAlpha(alpha) {
        var value = Number(alpha);
        if (!Number.isFinite(value)) return 0.4;
        return Math.max(0.01, Math.min(1, value));
    }

    function validPoint(point) {
        return point && Number.isFinite(point.x) && Number.isFinite(point.y);
    }

    function copyPoints(points) {
        if (!Array.isArray(points)) return null;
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
                if (!Number.isFinite(nextValue)) return null;
                value = value === null ? nextValue : alpha * nextValue + (1 - alpha) * value;
                return value;
            },
            reset: function () { value = null;
            }
        };
    }

    // Coordinate EMA.
    // Suitable for squat keypoints that are used directly by the counter.
    function createPointEma(alpha, minConfidence) {
        alpha = safeAlpha(alpha);
        minConfidence = Number.isFinite(minConfidence) ? minConfidence : 0.4;
        var previous = [];
        return {
            update: function (points) {
                if (!Array.isArray(points)) { previous = [];
                return null;
                }
                return points.map(function (point, index) {
                    if (!validPoint(point)) {
                        previous[index] = null;
                        return point ? Object.assign({}, point) : null;
                    }
                    // Preserve low-confidence points, but do not use them
                    // to update the EMA state.
                    if (typeof point.c === 'number' && point.c < minConfidence) {
                        previous[index] = null;
                        return Object.assign({}, point);
                    }
                    var old = previous[index];
                    var x = old ? alpha * point.x + (1 - alpha) * old.x : point.x;
                    var y = old ? alpha * point.y + (1 - alpha) * old.y : point.y;
                    previous[index] = { x: x, y: y };
                    return Object.assign({}, point, { x: x, y: y });
                });
            },
            reset: function () { previous = [];
            }
        };
    }

    WorkoutPose.createEma = createEma;
    WorkoutPose.createPointEma = createPointEma;
    WorkoutPose._validPoint = validPoint;
    WorkoutPose._copyPoints = copyPoints;

    if (typeof module === 'object' && module.exports) {
        module.exports = WorkoutPose;
        try { require('./cpu-lerp-ema-lerp.js');
        } catch (e) { /* browser */ }
    }
})(typeof window !== 'undefined' ? window : globalThis);
