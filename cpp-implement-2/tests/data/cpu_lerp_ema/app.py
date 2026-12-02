import math
import threading
import time
import cv2
import numpy as np
from ultralytics import YOLO

MODEL_PATH = "yolo11n-pose.pt"
IMG_SIZE = 320  
INFER_FPS = 10

CONF_KP = 0.4
EMA_ALPHA = 0.4
HOLD_RESULTS = 2            # dropouts tolerated, counted in INFERENCE results now
DOWN_ANGLE, UP_ANGLE = 150, 60
DEVICE = "cpu"

class LatestFrameReader:
    def __init__(self, src=0, w=1280, h=720):
        self.cap = cv2.VideoCapture(src, cv2.CAP_DSHOW)
        self.cap.set(cv2.CAP_PROP_FOURCC, cv2.VideoWriter_fourcc(*"MJPG"))
        self.cap.set(cv2.CAP_PROP_FRAME_WIDTH, w)
        self.cap.set(cv2.CAP_PROP_FRAME_HEIGHT, h)
        self.cap.set(cv2.CAP_PROP_BUFFERSIZE, 1)
        if not self.cap.isOpened():
            raise RuntimeError("Could not open webcam.")
        self.frame, self.ok, self.running = None, False, True
        self.lock = threading.Lock()
        threading.Thread(target=self._loop, daemon=True).start()

    def _loop(self):
        while self.running:
            ok, f = self.cap.read()
            with self.lock:
                self.ok, self.frame = ok, f

    def read(self):
        with self.lock:
            return self.ok, (None if self.frame is None else self.frame.copy())

    def release(self):
        self.running = False
        self.cap.release()


class PoseWorker:
    """Runs YOLO in the background at ~INFER_FPS on the newest camera frame."""
    def __init__(self, model, cam):
        self.model, self.cam = model, cam
        self.lock = threading.Lock()
        self.result = None      # (timestamp, kpts, conf, frame_width)
        self.version = 0
        self.running = True
        threading.Thread(target=self._loop, daemon=True).start()

    def _loop(self):
        period = 1.0 / INFER_FPS
        while self.running:
            t_start = time.perf_counter()
            ok, raw = self.cam.read()
            if not ok or raw is None:
                time.sleep(0.005)
                continue

            res = self.model.predict(raw, device=DEVICE, imgsz=IMG_SIZE,
                                     conf=0.3, verbose=False)[0]
            kpts = conf = None
            if res.keypoints is not None and len(res.boxes) > 0:
                areas = (res.boxes.xywh[:, 2] * res.boxes.xywh[:, 3]).cpu().numpy()
                i = int(np.argmax(areas))
                kpts = res.keypoints.xy[i].cpu().numpy()
                conf = res.keypoints.conf[i].cpu().numpy()

            with self.lock:
                self.result = (time.perf_counter(), kpts, conf, raw.shape[1])
                self.version += 1

            # throttle so the model doesn't hog the CPU the display loop needs
            time.sleep(max(0.0, period - (time.perf_counter() - t_start)))

    def get(self):
        with self.lock:
            return self.version, self.result

    def stop(self):
        self.running = False


def new_arm():
    return {"reps": 0, "stage": "down", "angle": None, "visible": False,
            "missed": 0,
            "start": None, "target": None, "t0": 0.0,   # interpolation state
            "interval": 1.0 / INFER_FPS}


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
    """Fake-smooth position: lerp from where we were -> newest real pose."""
    if arm["target"] is None:
        return None
    if arm["start"] is None:
        return arm["target"]
    alpha = min((now - arm["t0"]) / arm["interval"], 1.0)
    return arm["start"] + (arm["target"] - arm["start"]) * alpha


def on_new_result(result, now_unused, last_t):
    """Called ONLY when the model produced a new pose (~10x/sec)."""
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
                arm["angle"] = (raw_angle if arm["angle"] is None else
                                EMA_ALPHA * raw_angle + (1 - EMA_ALPHA) * arm["angle"])
                update_reps(arm, arm["angle"])

            new_target = np.array([(w - p[0], p[1]) for p in raw_pts], dtype=np.float32)

            # start the glide from whatever is on screen right now (no jumps)
            arm["start"] = current_pts(arm, time.perf_counter())
            arm["target"] = new_target
            arm["t0"] = time.perf_counter()
            if last_t is not None:
                dt = t - last_t
                arm["interval"] = 0.7 * arm["interval"] + 0.3 * max(dt, 0.03)
        else:
            arm["missed"] += 1
            if arm["missed"] > HOLD_RESULTS:
                arm.update(visible=False, angle=None, start=None, target=None)


def draw_panel(frame, x1, y1, x2, y2, title, arm):
    cv2.rectangle(frame, (x1, y1), (x2, y2), (30, 30, 30), -1)
    cv2.putText(frame, f"{title} REPS: {arm['reps']}", (x1 + 10, y1 + 35),
                cv2.FONT_HERSHEY_SIMPLEX, 0.85, (0, 255, 0), 2, cv2.LINE_AA)
    status = arm["stage"].upper() if arm["visible"] else "HIDDEN"
    cv2.putText(frame, f"STAGE: {status}", (x1 + 10, y1 + 70),
                cv2.FONT_HERSHEY_SIMPLEX, 0.7, (200, 200, 200), 2, cv2.LINE_AA)


def draw_arm(frame, side, arm, pts_f):
    pts = [tuple(int(round(v)) for v in p) for p in pts_f]
    cv2.line(frame, pts[0], pts[1], (255, 255, 0), 4, cv2.LINE_AA)
    cv2.line(frame, pts[1], pts[2], (255, 255, 0), 4, cv2.LINE_AA)
    for p in pts:
        cv2.circle(frame, p, 8, (0, 255, 0), -1, cv2.LINE_AA)
    if arm["angle"] is not None:
        cv2.putText(frame, f"{side[0].upper()}: {int(arm['angle'])} deg",
                    (pts[1][0] + 12, pts[1][1]),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.65, (255, 255, 255), 2, cv2.LINE_AA)


def main():
    print("Using device:", DEVICE)
    model = YOLO(MODEL_PATH)
    model.predict(np.zeros((IMG_SIZE, IMG_SIZE, 3), np.uint8), device=DEVICE, verbose=False)
    cam = LatestFrameReader()
    worker = PoseWorker(model, cam)

    seen_version, last_t = 0, None

    while True:
        ok, raw = cam.read()
        if not ok or raw is None:
            continue
        h, w, _ = raw.shape
        frame = cv2.flip(raw, 1)          # full-speed camera, never waits for the model

        # new pose from the worker? update logic + retarget the glide
        version, result = worker.get()
        if version != seen_version and result is not None:
            seen_version = version
            on_new_result(result, None, last_t)
            last_t = result[0]

        now = time.perf_counter()
        for side, arm in ARMS.items():
            pts_f = current_pts(arm, now)
            if pts_f is not None:
                draw_arm(frame, side, arm, pts_f)

        draw_panel(frame, 15, 15, 255, 105, "LEFT", ARMS["left"])
        draw_panel(frame, w - 255, 15, w - 15, 105, "RIGHT", ARMS["right"])

        cv2.imshow("Both Arms Dumbbell Counter", frame)
        if cv2.waitKey(1) & 0xFF == ord("q"):
            break

    worker.stop()
    cam.release()
    cv2.destroyAllWindows()


if __name__ == "__main__":
    main()