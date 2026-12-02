(function () {
  'use strict';
  var D = window.DumbbellApp;

  D.loadFrame = async function (dir, i) {
    var name = 'frame_' + String(i).padStart(6, '0') + '.png';
    var res = await fetch(new URL(dir + '/' + name, document.baseURI).href);
    if (!res.ok) throw new Error('Missing frame ' + name);
    // 'none' avoids color-management differences versus cv2.imread.
    return createImageBitmap(await res.blob(), { colorSpaceConversion: 'none' });
  };

  D.recordReferenceFrame = async function (simMs) {
    var width = D.refSize ? D.refSize.width : D.WORKOUT.mockVideoSize;
    var height = D.refSize ? D.refSize.height : D.WORKOUT.mockVideoSize;
    D.referenceFrames.push({
      frame: D.referenceFrameIndex,
      time_sec: Number((simMs / 1000).toFixed(4)),
      inferred_this_frame: D.referenceInferredThisFrame,
      left: D.pipeline.snapshot('left', simMs, width, height),
      right: D.pipeline.snapshot('right', simMs, width, height)
    });
    D.referenceFrameIndex += 1;
  };

  D.finishReference = async function (fps) {
    var payload = {
      video: D.referenceVideo || 'video.mp4',
      fps: Number(fps.toFixed(4)),
      width: D.refSize ? D.refSize.width : 0,
      height: D.refSize ? D.refSize.height : 0,
      total_frames: D.referenceFrames.length,
      frames: D.referenceFrames
    };
    D.statusEl.textContent = 'Saving reference...';
    try {
      await window.app.call('cpu-lerp-ema:reference', { json: JSON.stringify(payload) });
      D.statusEl.textContent = 'Reference saved';
      D.referenceDebug('REPLAY_SAVED', { frames: D.referenceFrames.length });
      window.app.send('cpu-lerp-ema:reference-saved');
    } catch (error) {
      D.statusEl.textContent = 'Reference save error: ' + error.message;
      window.app.send('cpu-lerp-ema:reference-error', { stage: 'save', message: error.message });
    }
    D.stop();
  };

  D.runReferenceLoop = async function () {
    try {
      var dir = D.referenceVideo.replace(/\/$/, '');
      var meta = await (await fetch(new URL(dir + '/meta.json', document.baseURI).href)).json();
      var fps = meta.fps;
      if (Math.abs(fps - Math.round(fps)) < 0.02) fps = Math.round(fps);
      D.refSize = { width: meta.width, height: meta.height };

      D.referenceFrames = [];
      D.referenceFrameIndex = 0;
      var nextInferT = 0, inferPeriod = 1 / D.INFER_FPS;
      D.lastInferMs = null;

      for (var frame = 0; frame < meta.total_frames && !D.finished; frame++) {
        var simT = frame / fps, simMs = simT * 1000;
        D.referenceInferredThisFrame = false;
        if (simT >= nextInferT) {
          var bmp = await D.loadFrame(dir, frame);
          var result = await D.pose.detect(bmp, simMs);
          bmp.close();
          D.processPose(result, simMs);
          D.lastInferMs = simMs;
          D.referenceInferredThisFrame = true;
          while (nextInferT <= simT + 1e-9) nextInferT += inferPeriod;
        }
        await D.recordReferenceFrame(simMs);
        if (frame % 30 === 0) window.app.send('cpu-lerp-ema:ref-frame-' + frame);
      }
      await D.finishReference(fps);
    } catch (e) {
      D.statusEl.textContent = 'Reference replay error: ' + e.message;
      window.app.send('cpu-lerp-ema:reference-error', { stage: 'replay', message: e.message });
      D.stop();
    }
  };
})();
