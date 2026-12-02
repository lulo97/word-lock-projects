(function () {
  'use strict';
  var S = window.SquatApp;

  S.start = async function () {
    S.buildProgress();
    S.renderUI();
    // Show the page before the camera and model finish loading.
    if (window.app && window.app.reveal) window.app.reveal();

    S.gpuInfo = window.WorkoutPose.startGpuInfo(S.gpuInfoEl, S.vramInfoEl, { mock: S.mockMode });

    try {
      if (S.mockMode) {
        S.installMockVideo();
        S.pose = S.createMockPose();
        S.poseInfoEl.textContent = 'Model: ' + S.pose.model + ' · Device: ' + S.pose.device;
        S.startCountingAfterCountdown();
        return;
      }

      window.__squatMock.cameraRequested = true;
      S.statusEl.textContent = 'Requesting camera permission...';
      if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) {
        throw new Error('Camera API is unavailable.');
      }
      S.stream = await navigator.mediaDevices.getUserMedia({ video: true, audio: false });
      if (S.finished) { S.stream.getTracks().forEach(function (track) { track.stop(); });
      S.stream = null;
      return;
      }
      S.videoEl.srcObject = S.stream;
      await S.videoEl.play();
      S.statusEl.textContent = 'Loading YOLO11-Pose...';
      if (!window.WorkoutPose || !window.WorkoutPose.createYoloTracker) {
        throw new Error('YOLO tracker is not available.');
      }
      S.pose = await window.WorkoutPose.createYoloTracker();
      if (S.finished) { S.pose.close();
      S.pose = null;
      return;
      }
      S.cpuLerpEmaActive = S.pose && S.pose.useCpuLerpEma === true;
      if (S.cpuLerpEmaActive) requestAnimationFrame(S.drawInterpolatedSquat);
      S.poseInfoEl.textContent = 'Model: ' + S.pose.model + ' · Device: ' + S.pose.device;
      S.startCountingAfterCountdown();
    } catch (error) {
      console.error(error);
      S.statusEl.textContent = 'Startup error: ' + error.message;
      S.poseInfoEl.textContent = 'Pose tracker unavailable.';
    }
  };

  if (window.app && window.app.on) window.app.on('app:hide', S.stop);
  window.addEventListener('pagehide', S.stop);
  S.start();
})();
