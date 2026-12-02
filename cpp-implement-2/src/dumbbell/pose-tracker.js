// Pose landmark extraction for the dumbbell screen. The packaged MediaPipe ES
// module is loaded at runtime; test mode swaps in a synthetic landmarker so the
// rep path can run without a camera or a 30 MB model download.
(function () {
  'use strict';

  var CFG = window.appConfig;
  var DB = CFG.dumbbell;
  var MP = DB.mediapipe;
  var MODEL_PATH = MP.modelPath;
  var ARMS = MP.arms;
  var MIN_VISIBILITY = MP.minVisibility;
  var mock = (window.DumbbellPose && window.DumbbellPose._mock) || {};
  var mockEnabled = !!mock.enabled;

  async function ensureRuntime() {
    if (mockEnabled) { mock.installMockRuntime();
    return true;
    }
    if (window.FilesetResolver && window.PoseLandmarker) return true;
    try {
      var mod = await import('./mediapipe/vision_bundle.mjs');
      window.FilesetResolver = mod.FilesetResolver;
      window.PoseLandmarker = mod.PoseLandmarker;
    } catch (error) {
      console.error(error);
      return false;
    }
    return Boolean(window.FilesetResolver && window.PoseLandmarker);
  }

  async function createLandmarker(delegate) {
    if (!await ensureRuntime()) throw new Error('MediaPipe runtime is not installed');
    var resolver = window.FilesetResolver;
    var landmarkerClass = window.PoseLandmarker;
    if (!resolver || !landmarkerClass) throw new Error('MediaPipe runtime is not installed');

    var modelResponse = await fetch(MODEL_PATH, { method: 'HEAD' });
    if (!modelResponse.ok) throw new Error('MediaPipe model is not installed');

    var fileset = await resolver.forVisionTasks('mediapipe/wasm');
    return landmarkerClass.createFromOptions(fileset, {
      baseOptions: { modelAssetPath: MODEL_PATH, delegate: delegate },
      runningMode: 'VIDEO',
      numPoses: 1,
      minPoseDetectionConfidence: 0.5,
      minTrackingConfidence: 0.5
    });
  }

  async function createPoseTracker() {
    var preferred = window.WorkoutPose && window.WorkoutPose.getPreferredDevice
        ? await window.WorkoutPose.getPreferredDevice() : 'gpu';
    var first = preferred === 'cpu' ? 'CPU' : 'GPU';
    var second = first === 'GPU' ? 'CPU' : 'GPU';
    var usedDelegate = first;
    var landmarker = null;
    try {
      landmarker = await createLandmarker(first);
    } catch (error) {
      try { landmarker = await createLandmarker(second);
      usedDelegate = second;
      }
      catch (fallbackError) { landmarker = null;
      }
    }

    var detect = window.DumbbellPose.buildDetect(landmarker, ARMS, MIN_VISIBILITY);

    return {
      model: MODEL_PATH,
      device: preferred === 'igpu' && usedDelegate === 'GPU' ? 'iGPU' : usedDelegate,
      detect: detect,
      close: function () {
        if (landmarker && landmarker.close) landmarker.close();
        landmarker = null;
      }
    };
  }

  window.DumbbellPose = window.DumbbellPose || {};
  window.DumbbellPose.createPoseTracker = createPoseTracker;
})();
