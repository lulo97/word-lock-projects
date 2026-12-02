'use strict';
const fs = require('fs');
const Pipeline = require('../../src/workout/cpu-lerp-ema-pipeline.js');

const [, , rawPath, outPath] = process.argv;
if (!rawPath || !outPath) {
  console.error('usage: node cpu_lerp_ema_replay.js <raw_detections.json> <out.json>');
  process.exit(2);
}

const raw = JSON.parse(fs.readFileSync(rawPath, 'utf8'));
const { fps, width, height } = raw;
const detections = new Map(raw.detections.map((d) => [d.frame, d]));

// Keep these in sync with dumbbell.js / config.
const pipe = Pipeline.createPipeline({
  emaAlpha: 0.4,
  lerpIntervalMs: 100,
  holdResults: 2,
  target: 10,
  upAngle: 60,
  downAngle: 150,
});
const poseCfg = { confKp: 0.4, arms: { left: [5, 7, 9], right: [6, 8, 10] } };

const frames = [];
for (let frame = 0; frame < raw.total_frames; frame++) {
  const simMs = (frame / fps) * 1000;
  const det = detections.get(frame);
  if (det) {
    const result = Pipeline.buildArmResults(det.kpts, det.conf, width, height, poseCfg);
    pipe.process(result, simMs, true);
  }
  frames.push({
    frame,
    time_sec: Number((simMs / 1000).toFixed(4)),
    inferred_this_frame: Boolean(det),
    left: pipe.snapshot('left', simMs, width, height),
    right: pipe.snapshot('right', simMs, width, height),
  });
}

fs.writeFileSync(outPath, JSON.stringify({
  video: 'video.mp4',
  fps: Number(fps.toFixed(4)),
  width,
  height,
  total_frames: raw.total_frames,
  frames,
}));
