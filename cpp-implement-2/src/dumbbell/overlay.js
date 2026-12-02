// Draws shoulder/elbow/wrist lines and joints over the (mirrored) camera video.
(function () {
  'use strict';

  var CFG = window.appConfig.workout.overlay;
  var LINE_COLOR_FALLBACK = CFG.lineColorFallback;
  var DOT_COLOR = CFG.dotColor;

  var cachedColor = null;
  var cachedAt = -Infinity;

  // Reading computed style forces a layout, so do it at most once a second.
  function lineColor() {
    var now = performance.now();
    if (cachedColor === null || now - cachedAt > 1000) {
      var value = getComputedStyle(document.documentElement)
        .getPropertyValue('--c-accent').trim();
      cachedColor = value || LINE_COLOR_FALLBACK;
      cachedAt = now;
    }
    return cachedColor;
  }

  function drawArms(canvas, video, result) {
    var dpr = window.devicePixelRatio || 1;
    var cw = video.clientWidth;
    var ch = video.clientHeight;
    var pw = Math.round(cw * dpr);
    var ph = Math.round(ch * dpr);
    if (canvas.width !== pw || canvas.height !== ph) {
      canvas.width = pw;
      canvas.height = ph;
    }

    var ctx = canvas.getContext('2d');
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.clearRect(0, 0, cw, ch);

    var vw = video.videoWidth;
    var vh = video.videoHeight;
    if (!vw || !vh) return;

    var scale = Math.max(cw / vw, ch / vh);
    var offX = (cw - vw * scale) / 2;
    var offY = (ch - vh * scale) / 2;
    var map = function (p) {
      return { x: p.x * vw * scale + offX, y: p.y * vh * scale + offY };
    };

    var color = lineColor();

    ['left', 'right'].forEach(function (side) {
      var arm = result && result[side];
      if (!arm || !arm.points) return;
      var points = arm.points.map(map);
      if (points.length < 3) return;

      ctx.lineWidth = CFG.lineWidth;
      ctx.lineCap = 'round';
      ctx.lineJoin = 'round';
      ctx.strokeStyle = color;
      ctx.beginPath();
      ctx.moveTo(points[0].x, points[0].y);
      ctx.lineTo(points[1].x, points[1].y);
      ctx.lineTo(points[2].x, points[2].y);
      ctx.stroke();

      points.forEach(function (p) {
        ctx.beginPath();
        ctx.arc(p.x, p.y, CFG.dotRadius, 0, Math.PI * 2);
        ctx.fillStyle = DOT_COLOR;
        ctx.fill();
        ctx.lineWidth = CFG.outlineWidth;
        ctx.strokeStyle = color;
        ctx.stroke();
      });
    });
  }

  window.DumbbellPose.drawArms = drawArms;
})();
