(function () {
  'use strict';
  var S = window.SquatApp;

  // The detection loop is not started until this finishes, so none of the
  // frames used while getting into position can become reps. Mock mode uses
  // the same virtual clock as rep counting, so 3 s is only 60 test frames.
  S.startCountingAfterCountdown = function () {
    S.drawPose(null);   // draw the fixed lines while the user gets ready
    S.countdownEl.textContent = String(Math.ceil(S.COUNTDOWN_MS / 1000));
    S.countdownEl.classList.remove('hidden');
    S.statusEl.textContent = 'Get ready — counting starts after the countdown.';

    var countdownStart = S.clockNow();
    function tick() {
      if (S.finished) return;
      var remaining = S.COUNTDOWN_MS - (S.clockNow() - countdownStart);
      if (remaining <= 0) {
        S.countdownEl.classList.add('hidden');
        S.statusEl.textContent = S.counter.method === S.SQUAT.twoPointMethod
            ? 'Tracking shoulders. Cross the red line, then return above green.'
            : 'YOLO ready. Stand upright to calibrate.';
        requestAnimationFrame(S.poseLoop);
        return;
      }
      var number = String(Math.ceil(remaining / 1000));
      if (S.countdownEl.textContent !== number) S.countdownEl.textContent = number;
      requestAnimationFrame(tick);
    }
    requestAnimationFrame(tick);
  };

  S.cleanup = function () {
    if (S.gpuInfo) { S.gpuInfo.stop();
    S.gpuInfo = null;
    }
    if (S.pose) { try { S.pose.close();
    } catch (error) { console.warn(error);
    } S.pose = null;
    }
    if (S.stream) { S.stream.getTracks().forEach(function (track) { track.stop(); });
    S.stream = null;
    }
    S.videoEl.srcObject = null;
    S.countdownEl.classList.add('hidden');
    var ctx = S.overlayEl.getContext('2d');
    ctx.clearRect(0, 0, S.overlayEl.width, S.overlayEl.height);
  };

  S.stop = function () {
    if (S.finished) return;
    S.finished = true;
    S.cleanup();
  };

  S.complete = function () {
    if (S.finished) return;
    S.finished = true;
    S.cleanup();
    S.doneEl.classList.remove('hidden');
    S.renderUI();
    setTimeout(function () { if (window.app) window.app.exitTask(); }, S.CFG.app.completionExitMs);
  };
})();
