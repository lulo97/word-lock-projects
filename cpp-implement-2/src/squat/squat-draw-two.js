(function () {
  'use strict';
  var S = window.SquatApp;
  var OVERLAY = S.OVERLAY, YOLO = S.YOLO, SQUAT = S.SQUAT;

  // New two-point drawing: the fixed DOWN / UP lines plus shoulders 5/6.
  // The lines use the same normalized-to-canvas mapping as the keypoints, so
  // what the user sees crossing a line is what the counter actually compares.
  S.drawTwoPointPose = function (kpts) {
    var cw = S.videoEl.clientWidth, ch = S.videoEl.clientHeight;
    if (!cw || !ch) return;
    if (S.overlayEl.width !== cw || S.overlayEl.height !== ch) { S.overlayEl.width = cw;
    S.overlayEl.height = ch;
    }
    var ctx = S.overlayEl.getContext('2d');
    ctx.clearRect(0, 0, cw, ch);
    if (!S.videoEl.videoWidth || !S.videoEl.videoHeight) return;

    var vw = S.videoEl.videoWidth, vh = S.videoEl.videoHeight;
    // Match the video's object-fit: cover geometry, like the four-point draw.
    var scale = Math.max(cw / vw, ch / vh);
    var offX = (cw - vw * scale) / 2, offY = (ch - vh * scale) / 2;
    function lineY(normY) { return normY * vh * scale + offY;
    }

    // The canvas is mirrored by CSS, so labels are flipped back to stay legible.
    function label(text, y, color) {
      ctx.save();
      ctx.translate(cw - OVERLAY.labelInsetX, y - OVERLAY.labelOffsetY);
      ctx.scale(-1, 1);
      ctx.font = OVERLAY.labelFont;
      ctx.textAlign = 'left';
      ctx.fillStyle = color;
      ctx.fillText(text, 0, 0);
      ctx.restore();
    }

    // Lines are always drawn, even before a person is detected.
    ctx.save();
    ctx.setLineDash(OVERLAY.lineDash);
    ctx.lineWidth = OVERLAY.boneOutlineWidth;
    ctx.strokeStyle = OVERLAY.downColor;
    ctx.beginPath();
    ctx.moveTo(0, lineY(S.counter.downLine));
    ctx.lineTo(cw, lineY(S.counter.downLine));
    ctx.stroke();
    label('DOWN line (go below)', lineY(S.counter.downLine), OVERLAY.downColor);
    ctx.strokeStyle = OVERLAY.upColor;
    ctx.beginPath();
    ctx.moveTo(0, lineY(S.counter.upLine));
    ctx.lineTo(cw, lineY(S.counter.upLine));
    ctx.stroke();
    label('UP line (come back above)', lineY(S.counter.upLine), OVERLAY.upColor);
    ctx.restore();

    function point(index) {
      var p = kpts && kpts[index];
      if (!p || p.c < SQUAT.kpConfidence) return null;
      return { x: p.x * vw * scale + offX, y: p.y * vh * scale + offY };
    }
    var a = point(YOLO.shoulders[0]), b = point(YOLO.shoulders[1]);
    if (!a || !b) return;

    // Colors and line widths come from config; pending means the hold timer
    // is running before a stage change.
    var color = S.counter.pendingStage ? OVERLAY.pendingColor : S.counter.stage === 'DOWN' ? OVERLAY.downColor : OVERLAY.upColor;
    ctx.strokeStyle = color;
    ctx.lineWidth = OVERLAY.shoulderLineWidth;
    ctx.lineCap = 'round';
    ctx.beginPath();
    ctx.moveTo(a.x, a.y);
    ctx.lineTo(b.x, b.y);
    ctx.stroke();
    [a, b].forEach(function (p) {
      ctx.beginPath();
      ctx.arc(p.x, p.y, OVERLAY.shoulderDotRadius, 0, Math.PI * 2);
      ctx.fillStyle = OVERLAY.dotColor;
      ctx.fill();
      ctx.lineWidth = OVERLAY.boneOutlineWidth;
      ctx.strokeStyle = color;
      ctx.stroke();
    });
    // Midpoint marker: this is the value compared with the two lines.
    var mx = (a.x + b.x) / 2, my = (a.y + b.y) / 2;
    ctx.beginPath();
    ctx.arc(mx, my, OVERLAY.shoulderDotRadius, 0, Math.PI * 2);
    ctx.fillStyle = color;
    ctx.fill();
  };

  // Single dispatch point; the method switch in squat-counter.js decides both
  // counting and drawing.
  S.drawPose = function (kpts) {
    if (S.counter.method === S.SQUAT.twoPointMethod) S.drawTwoPointPose(kpts);
    else S.drawFourPointPose(kpts);
  };
})();
