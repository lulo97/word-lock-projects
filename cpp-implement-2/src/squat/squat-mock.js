(function () {
  'use strict';
  var S = window.SquatApp;
  var WORKOUT = S.WORKOUT, MOCK = S.MOCK, YOLO = S.YOLO, SQUAT = S.SQUAT;

  // Virtual clock advances by the configured step per detection so the
  // counter's hold and spacing guards are satisfied faster in tests.
  S.clockNow = function () {
    if (!S.mockMode) return performance.now();
    S.mockTimeMs += WORKOUT.mockClockStepMs;
    return S.mockTimeMs;
  };

  S.installMockVideo = function () {
    Object.defineProperty(S.videoEl, 'videoWidth', { configurable: true, get: function () { return WORKOUT.mockVideoSize; } });
    Object.defineProperty(S.videoEl, 'videoHeight', { configurable: true, get: function () { return WORKOUT.mockVideoSize; } });
    Object.defineProperty(S.videoEl, 'readyState', { configurable: true, get: function () { return WORKOUT.mockReadyState; } });
    Object.defineProperty(S.videoEl, 'currentTime', { configurable: true, get: function () { return S.mockTimeMs / 1000; } });
    S.videoEl.muted = true;
  };

  // Synthetic COCO keypoints alternate between standing and squatting. The
  // overlay draws them with the same code path used for real YOLO results.
  S.createMockPose = function () {
    function keypoints(offset) {
      var points = [];
      for (var i = 0; i < MOCK.keypointCount; i++) points.push({ x: MOCK.center, y: MOCK.center, c: MOCK.confidence });
      points[YOLO.shoulders[0]] = { x: MOCK.shoulderX[0], y: MOCK.shoulderY + offset, c: MOCK.confidence };
      points[YOLO.shoulders[1]] = { x: MOCK.shoulderX[1], y: MOCK.shoulderY + offset, c: MOCK.confidence };
      points[YOLO.hips[0]] = { x: MOCK.hipX[0], y: MOCK.hipY + offset, c: MOCK.confidence };
      points[YOLO.hips[1]] = { x: MOCK.hipX[1], y: MOCK.hipY + offset, c: MOCK.confidence };
      return points;
    }
    return {
      model: 'mock-yolo11s-pose.onnx', device: 'mock',
      detect: function () {
        window.__squatMock.detectCount += 1;
        // Standing frames, then alternating down/up frames per rep.
        var phase = S.mockFrame < MOCK.standFrames
            ? 0 : Math.floor((S.mockFrame - MOCK.standFrames) / MOCK.phaseFrames) % 2;
        var downOffset = S.counter.method === SQUAT.twoPointMethod
            ? MOCK.twoPointDownOffset : MOCK.fourPointDownOffset;
        var offset = phase === 1 ? downOffset : 0;
        S.mockFrame += 1;
        return { keypoints: keypoints(offset) };
      },
      close: function () {}
    };
  };
})();
