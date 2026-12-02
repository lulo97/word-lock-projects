(function () {
  'use strict';
  var D = window.DumbbellApp;

  D.start = async function () {
    D.referenceDebug('START_ENTER');
    D.buildProgress();
    D.renderReps();
    window.app.reveal();

    D.gpuInfo = window.WorkoutPose.startGpuInfo(D.gpuInfoEl, D.vramInfoEl,
        { mock: D.mockMode && !D.referenceMode });

    if (D.referenceMode) {
      if (!D.referenceVideo) {
        D.statusEl.textContent = 'Reference video missing';
        window.app.send('cpu-lerp-ema:reference-error', { stage: 'video', message: 'missing' });
        return;
      }
    } else if (D.mockMode) {
      D.installMockVideo();
    } else {
      if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) {
        D.statusEl.textContent = 'Camera error: mediaDevices unavailable';
        D.poseInfoEl.textContent = 'Pose: unavailable';
        return;
      }
      try {
        D.stream = await navigator.mediaDevices.getUserMedia({ video: true, audio: false });
        if (D.finished) {
          D.stream.getTracks().forEach(function (track) { track.stop(); });
          D.stream = null;
          return;
        }
        D.videoEl.srcObject = D.stream;
        await D.videoEl.play();
      } catch (error) {
        D.statusEl.textContent = 'Camera error: ' + error.message;
        D.poseInfoEl.textContent = 'Pose: unavailable';
        return;
      }
    }

    if (D.finished) return;
    try {
      D.referenceDebug('POSE_INITIALIZING');
      D.statusEl.textContent = 'Loading pose model...';
      D.pose = await D.createPoseTracker();
      if (D.finished) {
        D.pose.close();
        D.pose = null;
        return;
      }
    } catch (error) {
      D.statusEl.textContent = 'Pose model error: ' + error.message;
      D.poseInfoEl.textContent = 'Pose: unavailable';
      window.app.send('cpu-lerp-ema:reference-error', { stage: 'pose', message: error.message });
      return;
    }

    D.cpuLerpEmaActive = D.pose && D.pose.useCpuLerpEma === true;
    D.referenceDebug('POSE_INITIALIZED', {
      model: D.pose.model,
      device: D.pose.device,
      useCpuLerpEma: D.cpuLerpEmaActive
    });
    if (D.referenceMode && !D.cpuLerpEmaActive) {
      var errMsg = 'Expected CPU Lerp EMA but selected tracker does not use it';
      D.statusEl.textContent = errMsg;
      window.app.send('cpu-lerp-ema:reference-error', { stage: 'pose', message: errMsg });
      return;
    }
    if (D.cpuLerpEmaActive && !D.referenceMode) requestAnimationFrame(D.drawInterpolatedArms);

    var poseDetails = [];
    if (D.pose.model) poseDetails.push('model: ' + D.pose.model);
    if (D.pose.device) poseDetails.push('device: ' + D.pose.device);
    D.poseInfoEl.textContent = 'Pose: ' + (poseDetails.length ? poseDetails.join(' · ') : 'ready');

    D.statusEl.textContent = D.referenceMode ? 'Running reference...' : 'Pose tracker ready';
    if (D.referenceMode) {
      window.app.send('cpu-lerp-ema:ref-pose-ready');
      D.referenceDebug('REPLAY_STARTED');
      await D.runReferenceLoop();
      return;
    }
    requestAnimationFrame(D.poseLoop);
  };
})();
