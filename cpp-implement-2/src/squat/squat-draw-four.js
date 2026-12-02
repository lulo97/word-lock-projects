(function () {
  'use strict';
  var S = window.SquatApp;
  var OVERLAY = S.OVERLAY, YOLO = S.YOLO, SQUAT = S.SQUAT;

  // Original four-point drawing (shoulder/hip bones), kept intact.
  S.drawFourPointPose = function (kpts) {
    var cw = S.videoEl.clientWidth, ch = S.videoEl.clientHeight;
    if (!cw || !ch) return;
    if (S.overlayEl.width !== cw || S.overlayEl.height !== ch) { S.overlayEl.width = cw;
    S.overlayEl.height = ch;
    }
    var ctx = S.overlayEl.getContext('2d');
    ctx.clearRect(0, 0, cw, ch);
    if (!kpts || !S.videoEl.videoWidth) return;

    var vw = S.videoEl.videoWidth, vh = S.videoEl.videoHeight;
    // Match the video object-fit: cover geometry. The canvas itself is
    // mirrored by CSS, just like the video element.
    var scale = Math.max(cw / vw, ch / vh);
    var offX = (cw - vw * scale) / 2, offY = (ch - vh * scale) / 2;
    function map(index) {
      var p = kpts[index];
      if (!p || p.c < SQUAT.kpConfidence) return null;
      return { x: p.x * vw * scale + offX, y: p.y * vh * scale + offY };
    }

    // COCO connections relevant to upper-body squat tracking.
    var bones = [
      [YOLO.shoulders[0], YOLO.shoulders[1]],
      [YOLO.shoulders[0], YOLO.hips[0]],
      [YOLO.shoulders[1], YOLO.hips[1]],
      [YOLO.hips[0], YOLO.hips[1]]
    ];
    var color = getComputedStyle(document.documentElement).getPropertyValue('--c-accent').trim() || OVERLAY.accentFallback;
    ctx.strokeStyle = color;
    ctx.lineWidth = OVERLAY.boneLineWidth;
    ctx.lineCap = 'round';
    bones.forEach(function (bone) {
      var a = map(bone[0]), b = map(bone[1]);
      if (!a || !b) return;
      ctx.beginPath();
      ctx.moveTo(a.x, a.y);
      ctx.lineTo(b.x, b.y);
      ctx.stroke();
    });
    YOLO.shoulders.concat(YOLO.hips).forEach(function (index) {
      var p = map(index);
      if (!p) return;
      ctx.beginPath();
      ctx.arc(p.x, p.y, OVERLAY.boneDotRadius, 0, Math.PI * 2);
      ctx.fillStyle = OVERLAY.dotColor;
      ctx.fill();
      ctx.lineWidth = OVERLAY.boneOutlineWidth;
      ctx.strokeStyle = color;
      ctx.stroke();
    });
  };
})();
