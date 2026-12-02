(function () {
  'use strict';
  var D = window.DumbbellApp;

  D.complete = function () {
    D.stop();
    D.renderReps();
    D.doneEl.classList.remove('hidden');
    setTimeout(function () { window.app.exitTask(); }, D.CFG.app.completionExitMs);
  };

  D.stop = function () {
    D.finished = true;
    if (D.gpuInfo) {
      D.gpuInfo.stop();
      D.gpuInfo = null;
    }
    if (D.pose) D.pose.close();
    D.pose = null;
    if (D.stream) D.stream.getTracks().forEach(function (track) { track.stop(); });
    D.stream = null;
    D.videoEl.srcObject = null;
  };

  if (window.app && window.app.on) window.app.on('app:hide', D.stop);
  window.addEventListener('pagehide', D.stop);
  D.start();
})();
