import json
from pathlib import Path

import cv2
import numpy as np
from ultralytics import YOLO

VIDEO_PATH = "video.mp4"
MODEL_PATH = "yolo11n-pose.pt"
FRAMES_DIR = Path("frames")
OUT_JSON_PATH = "reference_points.json"

IMG_SIZE = 320
INFER_FPS = 10

CONF_KP = 0.4
EMA_ALPHA = 0.4
HOLD_RESULTS = 2
DOWN_ANGLE, UP_ANGLE = 150, 60
DEVICE = "cpu"
FLIP_HORIZONTAL = True


def new_arm():
    return {
        "reps": 0,
        "stage": "down",
        "angle": None,
        "visible": False,
        "missed": 0,
        "start": None,
        "target": None,
        "t0": 0.0,
        "interval": 1.0 / INFER_FPS,
    }


KP = {"left": (5, 7, 9), "right": (6, 8, 10)}
ARMS = {"left": new_arm(), "right": new_arm()}


def calculate_angle(a, b, c):
    a, b, c = (np.array(p, dtype=np.float32) for p in (a, b, c))
    ba, bc = a - b, c - b
    d = np.linalg.norm(ba) * np.linalg.norm(bc)
    if d < 1e-6:
        return None
    return float(np.degrees(np.arccos(np.clip(np.dot(ba, bc) / d, -1, 1))))


def update_reps(arm, angle):
    if angle > DOWN_ANGLE:
        arm["stage"] = "down"
    elif angle < UP_ANGLE and arm["stage"] == "down":
        arm["stage"] = "up"
        arm["reps"] += 1


def current_pts(arm, now):
    if arm["target"] is None:
        return None
    if arm["start"] is None:
        return arm["target"]
    denom = max(arm["interval"], 1e-6)
    alpha = min(max((now - arm["t0"]) / denom, 0.0), 1.0)
    return arm["start"] + (arm["target"] - arm["start"]) * alpha


def run_inference(model, frame_bgr):
    res = model.predict(
        frame_bgr,
        device=DEVICE,
        imgsz=IMG_SIZE,
        conf=0.3,
        iou=0.5,
        rect=False,
        verbose=False,
    )[0]

    kpts = conf = None
    if res.keypoints is not None and len(res.boxes) > 0:
        areas = (res.boxes.xywh[:, 2] * res.boxes.xywh[:, 3]).cpu().numpy()
        i = int(np.argmax(areas))
        kpts = res.keypoints.xy[i].cpu().numpy()
        conf = res.keypoints.conf[i].cpu().numpy()
    return kpts, conf


def on_new_result(result, now, last_t):
    t, kpts, conf, w = result
    kp_map = dict(KP)
    if kpts is not None and conf[5] > CONF_KP and conf[6] > CONF_KP:
        if kpts[5][0] < kpts[6][0]:
            kp_map = {"left": KP["right"], "right": KP["left"]}

    for side, arm in ARMS.items():
        idx = kp_map[side]
        good = kpts is not None and all(conf[j] > CONF_KP for j in idx)

        if good:
            arm["missed"] = 0
            arm["visible"] = True
            raw_pts = [kpts[j] for j in idx]

            raw_angle = calculate_angle(*raw_pts)
            if raw_angle is not None:
                arm["angle"] = (
                    raw_angle
                    if arm["angle"] is None
                    else EMA_ALPHA * raw_angle + (1 - EMA_ALPHA) * arm["angle"]
                )
                update_reps(arm, arm["angle"])

            if FLIP_HORIZONTAL:
                new_target = np.array([(w - p[0], p[1]) for p in raw_pts], dtype=np.float32)
            else:
                new_target = np.array([(p[0], p[1]) for p in raw_pts], dtype=np.float32)

            arm["start"] = current_pts(arm, now)
            arm["target"] = new_target
            arm["t0"] = now
            if last_t is not None:
                dt = t - last_t
                arm["interval"] = 0.7 * arm["interval"] + 0.3 * max(dt, 0.03)
        else:
            arm["missed"] += 1
            if arm["missed"] > HOLD_RESULTS:
                arm.update(visible=False, angle=None, start=None, target=None)


def arm_snapshot(arm, pts_f):
    names = ("shoulder", "elbow", "wrist")
    if pts_f is None:
        points = {
            name: {"x_float": None, "y_float": None, "x_px": None, "y_px": None}
            for name in names
        }
    else:
        points = {}
        for name, pf in zip(names, pts_f):
            fx, fy = float(pf[0]), float(pf[1])
            points[name] = {
                "x_float": round(fx, 2),
                "y_float": round(fy, 2),
                "x_px": int(round(fx)),
                "y_px": int(round(fy)),
            }

    return {
        "visible": arm["visible"],
        "stage": arm["stage"],
        "reps": arm["reps"],
        "angle_ema": None if arm["angle"] is None else round(float(arm["angle"]), 2),
        "points": points,
    }


def main():
    meta_path = FRAMES_DIR / "meta.json"
    if not meta_path.exists():
        raise RuntimeError(f"Missing frame metadata: {meta_path}")
    meta = json.loads(meta_path.read_text(encoding="utf-8"))

    src_fps = float(meta.get("fps", 30.0))
    if not src_fps or src_fps <= 1e-3:
        src_fps = 30.0
    w = int(meta["width"])
    h = int(meta["height"])
    total_frames = int(meta["total_frames"])

    model = YOLO(MODEL_PATH)
    model.predict(np.zeros((IMG_SIZE, IMG_SIZE, 3), np.uint8), device=DEVICE, verbose=False)

    infer_period = 1.0 / INFER_FPS
    next_infer_t = 0.0
    last_infer_t = None
    frames_data = []
    raw_log = []

    for frame_idx in range(total_frames):
        frame_path = FRAMES_DIR / f"frame_{frame_idx:06d}.png"
        raw = cv2.imread(str(frame_path))
        if raw is None:
            raise RuntimeError(f"Could not read frame: {frame_path}")

        sim_t = frame_idx / src_fps
        inferred_now = False
        if sim_t >= next_infer_t:
            kpts, conf = run_inference(model, raw)
            raw_log.append({
                "frame": frame_idx,
                "kpts": None if kpts is None else kpts.tolist(),
                "conf": None if conf is None else conf.tolist(),
            })
            on_new_result((sim_t, kpts, conf, w), sim_t, last_infer_t)
            last_infer_t = sim_t
            inferred_now = True
            while next_infer_t <= sim_t + 1e-9:
                next_infer_t += infer_period

        left_pts = current_pts(ARMS["left"], sim_t)
        right_pts = current_pts(ARMS["right"], sim_t)

        frames_data.append({
            "frame": frame_idx,
            "time_sec": round(sim_t, 4),
            "inferred_this_frame": inferred_now,
            "left": arm_snapshot(ARMS["left"], left_pts),
            "right": arm_snapshot(ARMS["right"], right_pts),
        })

        if frame_idx % 30 == 0:
            print(f"Processed frame {frame_idx}/{total_frames} (t={sim_t:.2f}s, inferred={int(inferred_now)})")

    output = {
        "video": VIDEO_PATH,
        "fps": round(float(src_fps), 4),
        "width": w,
        "height": h,
        "total_frames": total_frames,
        "frames": frames_data,
    }

    with open(OUT_JSON_PATH, "w", encoding="utf-8") as f:
        json.dump(output, f, indent=2)

    with open("raw_detections.json", "w", encoding="utf-8") as f:
        json.dump({
            "fps": src_fps,
            "width": w,
            "height": h,
            "total_frames": total_frames,
            "detections": raw_log,
        }, f)

    print(f"Done. Wrote {OUT_JSON_PATH} ({total_frames} frames).")


if __name__ == "__main__":
    main()
