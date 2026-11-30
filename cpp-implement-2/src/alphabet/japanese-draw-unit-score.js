(function () {
  'use strict';
  const CFG = window.appConfig.japaneseDrawUnit;
  const BOX = CFG.box, N = CFG.sampleCount;
  const GATE = CFG.gate;   // stroke accepted if mean distance <= gate * box
  const D_MAX = CFG.dMax;  // distance worth 0 points
  const PASS = CFG.passScore;

  // Hidden <svg> so getPointAtLength works on any path string.
  const NS = CFG.svgNamespace;
  const svg = document.createElementNS(NS, 'svg');
  const probe = document.createElementNS(NS, 'path');
  svg.setAttribute('width', '0'); svg.setAttribute('height', '0');
  svg.style.position = 'absolute';
  svg.appendChild(probe);
  document.body.appendChild(svg);

  function samplePath(d, n) {
    probe.setAttribute('d', d);
    const len = probe.getTotalLength(), out = [];
    for (let i = 0; i < n; i++) {
      const p = probe.getPointAtLength(len * i / (n - 1));
      out.push({ x: p.x, y: p.y });
    }
    return out;
  }

  function resample(pts, n) {          // n evenly spaced points along a polyline
    const dist = [0];
    for (let i = 1; i < pts.length; i++) {
      dist.push(dist[i - 1] + Math.hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y));
    }
    const total = dist[dist.length - 1], out = [];
    if (total === 0) { for (let k = 0; k < n; k++) out.push({ x: pts[0].x, y: pts[0].y }); return out; }
    let j = 0;
    for (let k = 0; k < n; k++) {
      const t = total * k / (n - 1);
      while (j < dist.length - 2 && dist[j + 1] < t) j++;
      const u = (t - dist[j]) / ((dist[j + 1] - dist[j]) || 1);
      out.push({ x: pts[j].x + (pts[j + 1].x - pts[j].x) * u, y: pts[j].y + (pts[j + 1].y - pts[j].y) * u });
    }
    return out;
  }

  function chaikin(pts, iters) {       // corner cutting; first and last point stay fixed
    for (let it = 0; it < iters && pts.length > 2; it++) {
      const out = [pts[0]];
      for (let i = 0; i < pts.length - 1; i++) {
        const a = pts[i], b = pts[i + 1];
        out.push({ x: 0.75 * a.x + 0.25 * b.x, y: 0.75 * a.y + 0.25 * b.y },
                 { x: 0.25 * a.x + 0.75 * b.x, y: 0.25 * a.y + 0.75 * b.y });
      }
      out.push(pts[pts.length - 1]);
      pts = out;
    }
    return pts;
  }

  function smooth(raw) {               // called by the pad when the mouse is released
    let len = 0;
    for (let i = 1; i < raw.length; i++) len += Math.hypot(raw[i].x - raw[i - 1].x, raw[i].y - raw[i - 1].y);
    return chaikin(resample(raw, Math.max(CFG.smoothMinSamples, Math.min(CFG.smoothMaxSamples, Math.round(len)))), CFG.chaikinIterations);
  }

  const meanDist = (a, b) => a.reduce((s, p, i) => s + Math.hypot(p.x - b[i].x, p.y - b[i].y), 0) / a.length / BOX;
  const toScore = (d) => Math.round(100 * Math.max(0, 1 - d / D_MAX));

  function checkStroke(user, refPts) {
    const u = resample(user, N), r = resample(refPts, N);
    const d = meanDist(u, r), dRev = meanDist(u.slice().reverse(), r);
    return { ok: d <= GATE, reversed: d > GATE && dRev <= GATE, score: toScore(d) };
  }

  function mask(strokes, width, res) { // alpha channel of the strokes drawn at res x res
    const c = document.createElement('canvas');
    c.width = c.height = res;
    const g = c.getContext('2d', { willReadFrequently: true }), k = res / BOX;
    g.lineCap = g.lineJoin = 'round'; g.lineWidth = width * k;
    strokes.forEach((s) => {
      g.beginPath();
      s.forEach((p, i) => (i ? g.lineTo(p.x * k, p.y * k) : g.moveTo(p.x * k, p.y * k)));
      g.stroke();
    });
    return g.getImageData(0, 0, res, res).data;
  }

  function overlap(user, ref) {        // thin vs thick masks replace the dilation code
    const R = CFG.maskResolution, rt = mask(ref, CFG.thinWidth, R), ut = mask(user, CFG.thinWidth, R), rk = mask(ref, CFG.thickWidth, R), uk = mask(user, CFG.thickWidth, R);
    let refN = 0, refHit = 0, usrN = 0, usrHit = 0;
    for (let i = 3; i < rt.length; i += 4) {
      if (rt[i]) { refN++; if (uk[i]) refHit++; }
      if (ut[i]) { usrN++; if (rk[i]) usrHit++; }
    }
    const cov = refN ? refHit / refN : 0, pre = usrN ? usrHit / usrN : 0;
    return { f1: cov + pre ? 2 * cov * pre / (cov + pre) : 0 };
  }

  function total(scores, ov) {         // weighted stroke accuracy + overall shape
    const avg = scores.reduce((a, b) => a + b, 0) / scores.length;
    return Math.round(CFG.strokeWeight * avg + CFG.shapeWeight * ov.f1);
  }

  window.JapaneseDrawUnitScore = { BOX, PASS, samplePath, smooth, checkStroke, overlap, total };
})();
