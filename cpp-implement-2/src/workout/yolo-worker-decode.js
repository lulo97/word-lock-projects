// Decode helpers for yolo-worker.js (loaded via importScripts).
function boxIoU(a, b) {
  var x1 = Math.max(a.x1, b.x1);
  var y1 = Math.max(a.y1, b.y1);
  var x2 = Math.min(a.x2, b.x2);
  var y2 = Math.min(a.y2, b.y2);
  var intersection = Math.max(0, x2 - x1) * Math.max(0, y2 - y1);
  var union = a.area + b.area - intersection;
  return union > 0 ? intersection / union : 0;
}

function selectBestPerson(data, N) {
  // Match Ultralytics confidence filtering and NMS.
  var candidates = [];
  for (var n = 0; n < N; n++) {
    var score = data[4 * N + n];
    if (!(score > CFG.confPerson)) continue;
    var cx = data[n], cy = data[N + n], bw = data[2 * N + n], bh = data[3 * N + n];
    if (!(bw > 0 && bh > 0)) continue;
    candidates.push({
      index: n, score: score,
      x1: cx - bw / 2, y1: cy - bh / 2, x2: cx + bw / 2, y2: cy + bh / 2,
      area: bw * bh
    });
  }
  // Ultralytics NMS processes candidates by descending confidence.
  candidates.sort(function (a, b) { return b.score - a.score; });
  var kept = [];
  var NMS_IOU = 0.5;
  var MAX_DET = 300;
  for (var i = 0; i < candidates.length; i++) {
    var candidate = candidates[i];
    var suppressed = false;
    for (var j = 0; j < kept.length; j++) {
      if (boxIoU(candidate, kept[j]) > NMS_IOU) { suppressed = true;
      break;
      }
    }
    if (!suppressed) {
      kept.push(candidate);
      if (kept.length >= MAX_DET) break;
    }
  }
  // Python selects the largest-area detection AFTER NMS.
  var best = -1, bestArea = 0;
  for (var k = 0; k < kept.length; k++) {
    if (kept[k].area > bestArea) { bestArea = kept[k].area;
    best = kept[k].index;
    }
  }
  return best;
}

function buildWorkerResult(data, N, best, padX, padY, scale, vw, vh) {
  var out = { left: null, right: null, keypoints: null };
  if (best < 0) return out;
  var raw = [];
  for (var k = 0; k < CFG.keypointCount; k++) {
    var x = (data[(5 + 3 * k) * N + best] - padX) / scale;
    var y = (data[(6 + 3 * k) * N + best] - padY) / scale;
    var conf = data[(7 + 3 * k) * N + best];
    // Match Python/Ultralytics coordinate clipping.
    x = Math.max(0, Math.min(vw, x));
    y = Math.max(0, Math.min(vh, y));
    raw.push({ x: x, y: y, c: conf });
  }
  // CPU Lerp EMA deliberately bypasses OneEuro; the workout layer applies
  // its own EMA/LERP to these raw keypoints.
  out.keypoints = raw.map(function (p) { return { x: p.x / vw, y: p.y / vh, c: p.c }; });
  var map = { left: CFG.arms.left, right: CFG.arms.right };
  if (raw[5].c > CFG.confKp && raw[6].c > CFG.confKp && raw[5].x < raw[6].x) {
    map = { left: CFG.arms.right, right: CFG.arms.left };
  }
  ["left", "right"].forEach(function (side) {
    var pts = map[side].map(function (j) { return raw[j]; });
    if (!pts.every(function (p) { return p.c > CFG.confKp; })) return;
    out[side] = {
      angle: calculateAngle(pts[0], pts[1], pts[2]),
      points: pts.map(function (p) { return { x: p.x / vw, y: p.y / vh }; })
    };
  });
  return out;
}
