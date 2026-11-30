(function () {
  'use strict';
  const CFG = window.appConfig.japaneseDrawUnit;
  const BOX = window.JapaneseDrawUnitScore.BOX;
  const PEN = CFG.penWidth, GHOST = CFG.ghostWidth;        // line widths in box units
  const FILTER = CFG.filter, MIN_STEP = CFG.minStep;  // 1 = raw mouse; lower = smoother but laggier

  class JapaneseDrawUnitPad {
    constructor(canvas, onStroke) {
      this.cv = canvas; this.g = canvas.getContext('2d'); this.onStroke = onStroke;
      this.ref = []; this.strokes = []; this.cur = null; this.rejected = null;
      this.guide = true; this.raf = 0; this.k = 1;
      this.restyle(false);
      new ResizeObserver(() => this.resize()).observe(canvas);
      window.addEventListener('resize', () => this.resize());
      canvas.addEventListener('pointerdown', (e) => this.down(e));
      canvas.addEventListener('pointermove', (e) => this.move(e));
      canvas.addEventListener('pointerup', (e) => this.up(e));
      canvas.addEventListener('pointercancel', () => { this.cur = null; this.schedule(); });
    }

    setReference(paths) {               // array of SVG path strings from the DB
      this.ref = paths.map((d) => ({ path: new Path2D(d), pts: window.JapaneseDrawUnitScore.samplePath(d, CFG.guideSampleCount) }));
      this.resize();
    }
    restyle(redraw = true) {             // re-read theme colors (call on theme:changed)
      const cs = getComputedStyle(document.documentElement);
      const fb = CFG.paletteFallbacks;
      const v = (n, d) => cs.getPropertyValue(n).trim() || d;
      this.pal = { ink: v('--c-ink', fb.ink), muted: v('--c-muted', fb.muted), accent: v('--c-accent', fb.accent),
        ok: v('--c-ok', fb.ok), bad: v('--c-bad', fb.bad), surface: v('--c-surface', fb.surface),
        font: v('--font-display', fb.font) };
      if (redraw) this.schedule();
    }
    resize() {
      const r = this.cv.getBoundingClientRect(), dpr = window.devicePixelRatio || 1;
      this.cv.width = Math.round(r.width * dpr);
      this.cv.height = Math.round(r.height * dpr);
      this.k = this.cv.width / BOX;
      this.schedule();
    }
    point(e) {
      const r = this.cv.getBoundingClientRect();
      return { x: (e.clientX - r.left) * BOX / r.width, y: (e.clientY - r.top) * BOX / r.height };
    }

    down(e) {
      if (e.button !== 0) return;
      this.cv.setPointerCapture(e.pointerId);
      this.cur = [this.point(e)]; this.rejected = null; this.schedule();
    }
    move(e) {
      if (!this.cur) return;
      const events = e.getCoalescedEvents ? e.getCoalescedEvents() : [e];
      for (const ev of (events.length ? events : [e])) {
        const p = this.point(ev), l = this.cur[this.cur.length - 1];
        const f = { x: l.x + FILTER * (p.x - l.x), y: l.y + FILTER * (p.y - l.y) };
        if (Math.hypot(f.x - l.x, f.y - l.y) >= MIN_STEP) this.cur.push(f);
      }
      this.schedule();
    }
    up(e) {
      if (!this.cur) return;
      const raw = this.cur.concat([this.point(e)]);   // snap the end to the release point
      this.cur = null;
      if (raw.length >= 3) {
        const pts = window.JapaneseDrawUnitScore.smooth(raw);
        if (this.onStroke(pts)) this.strokes.push(pts);
        else this.rejected = { pts, t: performance.now() };
      }
      this.schedule();
    }
    undo() { this.strokes.pop(); this.schedule(); }
    clear() { this.strokes = []; this.rejected = null; this.schedule(); }
    setGuide(on) { this.guide = on; this.schedule(); }

    schedule() {
      if (this.raf) return;
      this.raf = requestAnimationFrame(() => {
        this.raf = 0; this.draw();
        if (this.rejected && performance.now() - this.rejected.t < CFG.rejectMs) this.schedule();
      });
    }
    trace(pts) {                          // smooth curve through midpoints
      const g = this.g;
      g.beginPath(); g.moveTo(pts[0].x, pts[0].y);
      for (let i = 1; i < pts.length - 1; i++) {
        g.quadraticCurveTo(pts[i].x, pts[i].y, (pts[i].x + pts[i + 1].x) / 2, (pts[i].y + pts[i + 1].y) / 2);
      }
      g.lineTo(pts[pts.length - 1].x, pts[pts.length - 1].y);
      g.stroke();
    }
    badge(p, n, color) {                 // numbered circle at the start of a stroke
      const g = this.g, x = p.x - CFG.badgeOffset, y = p.y - CFG.badgeOffset;
      g.beginPath(); g.arc(x, y, CFG.badgeRadius, 0, Math.PI * 2); g.fillStyle = color; g.fill();
      g.fillStyle = this.pal.surface; g.font = CFG.badgeFont + this.pal.font;
      g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillText(String(n), x, y + CFG.badgeTextDy);
    }
    draw() {
      const g = this.g, P = this.pal, next = this.strokes.length;
      g.setTransform(1, 0, 0, 1, 0, 0);
      g.clearRect(0, 0, this.cv.width, this.cv.height);   // transparent: the theme shows through
      g.setTransform(this.k, 0, 0, this.k, 0, 0);
      g.lineCap = 'round'; g.lineJoin = 'round';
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
      g.lineWidth = PEN; g.strokeStyle = P.ink;
      this.strokes.forEach((s) => this.trace(s));
      if (this.cur && this.cur.length > 1) this.trace(this.cur);
      if (this.rejected) {
        g.globalAlpha = Math.max(0, 1 - (performance.now() - this.rejected.t) / CFG.rejectMs);
        g.strokeStyle = P.bad; this.trace(this.rejected.pts); g.globalAlpha = 1;
      }
    }
  }
  window.JapaneseDrawUnitPad = JapaneseDrawUnitPad;
})();
