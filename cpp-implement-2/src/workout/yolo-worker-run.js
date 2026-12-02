// Frame processing for yolo-worker.js (loaded via importScripts).
async function runFrame(message) {
  var bitmap = message.bitmap;
  var vw = message.vw;
  var vh = message.vh;

  try {
    var imgSize = CFG.imgSize;

    // Letterbox exactly like the main-thread tracker.
    var scale = Math.min(imgSize / vw, imgSize / vh);
    var dw = Math.round(vw * scale);
    var dh = Math.round(vh * scale);
    var padX = Math.floor((imgSize - dw) / 2);
    var padY = Math.floor((imgSize - dh) / 2);

    ctx.fillStyle = CFG.letterboxColor;
    ctx.fillRect(0, 0, imgSize, imgSize);
    ctx.drawImage(bitmap, padX, padY, dw, dh);

    var rgba = ctx.getImageData(0, 0, imgSize, imgSize).data;
    for (var i = 0; i < area; i++) {
      input[i] = rgba[i * 4] / CFG.pixelScale;
      input[area + i] = rgba[i * 4 + 1] / CFG.pixelScale;
      input[2 * area + i] = rgba[i * 4 + 2] / CFG.pixelScale;
    }

    var results = await session.run({
      [inputName]: new self.ort.Tensor("float32", input, [1, 3, imgSize, imgSize])
    });

    // Output layout: [1, 56, N] -> 4 box, 1 conf, 17 * (x, y, conf)
    var tensor = results[outputName];
    var data = tensor.data;
    var N = tensor.dims[2];
    var best = selectBestPerson(data, N);
    var out = buildWorkerResult(data, N, best, padX, padY, scale, vw, vh);

    self.postMessage({
      type: "result",
      seq: message.seq,
      now: message.now,
      left: out.left,
      right: out.right,
      keypoints: out.keypoints
    });
  } catch (error) {
    self.postMessage({ type: "frame-error", seq: message.seq, message: String(error) });
  } finally {
    if (bitmap && typeof bitmap.close === "function") bitmap.close();
  }
}
