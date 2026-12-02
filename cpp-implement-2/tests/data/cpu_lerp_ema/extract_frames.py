import json
from pathlib import Path

import cv2

VIDEO_PATH = "video.mp4"
OUT_DIR = Path("frames")


def main():
    cap = cv2.VideoCapture(VIDEO_PATH)
    if not cap.isOpened():
        raise RuntimeError(f"Could not open video: {VIDEO_PATH}")

    OUT_DIR.mkdir(exist_ok=True)
    fps = float(cap.get(cv2.CAP_PROP_FPS))
    n = 0
    last = None
    while True:
        ok, f = cap.read()
        if not ok:
            break
        cv2.imwrite(str(OUT_DIR / f"frame_{n:06d}.png"), f)
        last = f
        n += 1

    if last is None:
        raise RuntimeError("No frames extracted")

    h, w = last.shape[:2]
    meta = {"fps": fps, "width": w, "height": h, "total_frames": n}
    (OUT_DIR / "meta.json").write_text(json.dumps(meta, indent=2))
    print(json.dumps(meta))


if __name__ == "__main__":
    main()
