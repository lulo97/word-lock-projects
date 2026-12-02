// Mock helpers for the dumbbell pose tracker.
(function () {
  'use strict';

  var CFG = window.appConfig;
  var DB = CFG.dumbbell;
  var MP = DB.mediapipe;
  var MOCK = DB.mock;
  var ARMS = MP.arms;

  var mockEnabled = window.__POMODOROLOCKCPP_DUMBBELL_MOCK__ === true ||
      window.location.search.indexOf(CFG.app.mockQuery) !== -1;
  window.__dumbbellMock = {
    enabled: mockEnabled,
    modelAssetPath: null,
    delegate: null,
    detectCount: 0,
    lastAngle: null
  };

  function setMockArm(points, ids, angleDeg, xOffset) {
    var radians = angleDeg * Math.PI / 180;
    points[ids.shoulder] = { x: MOCK.center + xOffset, y: MOCK.shoulderY, z: 0, visibility: 1 };
    points[ids.elbow] = { x: MOCK.center + xOffset, y: MOCK.elbowY, z: 0, visibility: 1 };
    points[ids.wrist] = {
      x: MOCK.center + xOffset + MOCK.reach * Math.sin(radians),
      y: MOCK.elbowY - MOCK.reach * Math.cos(radians),
      z: 0,
      visibility: 1
    };
  }

  function mockLandmarks(timestampMs) {
    var points = [];
    for (var i = 0; i < 33; i++) points.push({ x: 0.5, y: 0.5, z: 0, visibility: 1 });
    var angle = Math.floor(timestampMs / 450) % 2 === 0 ? 170 : 30;
    setMockArm(points, ARMS.left, angle, -0.08);
    setMockArm(points, ARMS.right, angle, 0.08);
    window.__dumbbellMock.lastAngle = angle;
    return points;
  }

  function createMockLandmarker() {
    return {
      detectForVideo: function (videoEl, timestampMs) {
        window.__dumbbellMock.detectCount += 1;
        return { landmarks: [mockLandmarks(timestampMs)] };
      },
      close: function () {}
    };
  }

  function installMockRuntime() {
    if (!window.FilesetResolver) {
      window.FilesetResolver = { forVisionTasks: function () { return Promise.resolve({ mock: true });
      } };
    }
    if (!window.PoseLandmarker) {
      window.PoseLandmarker = {
        createFromOptions: function (fileset, options) {
          window.__dumbbellMock.modelAssetPath = options.baseOptions.modelAssetPath;
          window.__dumbbellMock.delegate = options.baseOptions.delegate;
          return Promise.resolve(createMockLandmarker());
        }
      };
    }
  }

  window.DumbbellPose = window.DumbbellPose || {};
  window.DumbbellPose._mock = {
    enabled: mockEnabled,
    installMockRuntime: installMockRuntime
  };
})();
