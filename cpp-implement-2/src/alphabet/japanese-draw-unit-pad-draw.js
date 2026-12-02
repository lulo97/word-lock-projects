(function () {
  'use strict';
  var CFG = window.appConfig.japaneseDrawUnit;
  var PEN = CFG.penWidth, GHOST = CFG.ghostWidth;
  var proto = window.JapaneseDrawUnitPad.prototype;

  proto.schedule = function () {
    if (this.raf) return;
    this.raf = requestAnimationFrame(() => {
      this.raf = 0;
      this.draw();
      if (this.rejected && performance.now() - this.rejected.t < CFG.rejectMs) this.schedule();
    });
  };
  proto.trace = function (pts) {                          // smooth curve through midpoints
    const g = this.g;
    g.beginPath();
    g.moveTo(pts[0].x, pts[0].y);
    for (let i = 1; i < pts.length - 1; i++) {
      g.quadraticCurveTo(pts[i].x, pts[i].y, (pts[i].x + pts[i + 1].x) / 2, (pts[i].y + pts[i + 1].y) / 2);
    }
    g.lineTo(pts[pts.length - 1].x, pts[pts.length - 1].y);
    g.stroke();
  };
  proto.badge = function (p, n, color) {                 // numbered circle at the start of a stroke
    const g = this.g, x = p.x - CFG.badgeOffset, y = p.y - CFG.badgeOffset;
    g.beginPath();
    g.arc(x, y, CFG.badgeRadius, 0, Math.PI * 2);
    g.fillStyle = color;
    g.fill();
    g.fillStyle = this.pal.surface;
    g.font = CFG.badgeFont + this.pal.font;
    g.textAlign = 'center';
    g.textBaseline = 'middle';
    g.fillText(String(n), x, y + CFG.badgeTextDy);
  };
  proto.draw = function () {
    const g = this.g, P = this.pal, next = this.strokes.length;
    g.setTransform(1, 0, 0, 1, 0, 0);
    g.clearRect(0, 0, this.cv.width, this.cv.height);   // transparent: the theme shows through
    g.setTransform(this.k, 0, 0, this.k, 0, 0);
    g.lineCap = 'round';
    g.lineJoin = 'round';
    if (this.guide) {
      g.lineWidth = GHOST;
      this.ref.forEach((s, i) => {
        g.globalAlpha = i === next ? CFG.guideAlphaNext : CFG.guideAlphaIdle;
        g.strokeStyle = i === next ? P.accent : P.muted;
        g.stroke(s.path);
      });
      g.globalAlpha = 1;
    }
    this.ref.forEach((s, i) => this.badge(s.pts[0], i + 1, i < next ? P.ok : i === next ? P.accent : P.muted));
    g.lineWidth = PEN;
    g.strokeStyle = P.ink;
    this.strokes.forEach((s) => this.trace(s));
    if (this.cur && this.cur.length > 1) this.trace(this.cur);
    if (this.rejected) {
      g.globalAlpha = Math.max(0, 1 - (performance.now() - this.rejected.t) / CFG.rejectMs);
      g.strokeStyle = P.bad;
      this.trace(this.rejected.pts);
      g.globalAlpha = 1;
    }
  };
})();
