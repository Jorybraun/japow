"""Trace one skier in a local video to a frame-by-frame CSV.

Windows setup (Python 3.13, in a virtual environment):
  python -m pip install mediapipe==0.10.33 opencv-contrib-python==4.13.0.92 numpy==2.2.6
  curl.exe -fLO https://storage.googleapis.com/mediapipe-models/pose_landmarker/pose_landmarker_lite/float16/1/pose_landmarker_lite.task
  python Tools/Motion/trace_ski.py turn.mp4 turn.csv --model pose_landmarker_lite.task

Use a close single-skier shot. Sides are anatomical. Coordinates are pixels
from top left, +x right, +y down. Scores are min(visibility, presence).
Blank cells mean unknown. Angles are image-plane degrees (straight = 180).
Ankle uses the foot index, head uses the nose. Relative offsets are in torso
lengths along screen right/down rotated with the torso. Shoulder roll is
clockwise relative to the hips. Time is in seconds from the first frame,
using video timestamps when available and nominal frame rate otherwise.

MediaPipe tracks people. Supply optional --labels CSV for observed equipment.
Mark binding centers, pole tips and pole contact (1 touching, 0 clear).
Use one row per zero-based frame and side, leaving unseen fields blank:
frame,side,ski_x,ski_y,pole_x,pole_y,touch
0,left,420,674,349,659,1
0,right,482,670,,,
"""

import argparse
import csv
import math
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

SIDES = ("left", "right")
JOINTS = ("shoulder", "elbow", "wrist", "hip", "knee", "ankle", "foot_index")
BODY = ("nose",) + tuple(f"{side}_{joint}" for side in SIDES for joint in JOINTS)


def read_labels(path):
    labels = {}
    with path.open(encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != "frame side ski_x ski_y pole_x pole_y touch".split():
            raise ValueError("expected the --labels header shown in --help")
        for row in reader:
            if None in row or None in row.values():
                raise ValueError(f"wrong column count on label line {reader.line_num}")
            frame, side = int(row["frame"]), row["side"]
            key = (frame, side)
            if frame < 0 or side not in SIDES or key in labels or row["touch"] not in ("", "0", "1"):
                raise ValueError(f"invalid or duplicate label on line {reader.line_num}")
            points = {"touch": row["touch"]}
            for name in ("ski", "pole"):
                x, y = row[name + "_x"], row[name + "_y"]
                if bool(x) != bool(y):
                    raise ValueError(f"incomplete {name} coordinates on line {reader.line_num}")
                if x:
                    points[name] = (float(x), float(y))
            labels[key] = points
    return labels


def midpoint(a, b):
    if a and b:
        return ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)


def vector(start, end):
    if start and end:
        return end[0] - start[0], end[1] - start[1]


def angle(a, b):
    """Signed clockwise angle between two nonzero image vectors."""
    if a and b and a != (0, 0) and b != (0, 0):
        ax, ay = a
        bx, by = b
        return math.degrees(math.atan2(ax * by - ay * bx, ax * bx + ay * by))


def measure(row, points):
    def offset(name, end, start):
        right = down = None
        if end and start and torso and torso != (0, 0):
            dx, dy = vector(start, end)
            tx, ty = torso
            length_sq = tx * tx + ty * ty
            right = (dx * ty - dy * tx) / length_sq
            down = (dx * tx + dy * ty) / length_sq
        row[name + "_right"], row[name + "_down"] = right, down

    centers = {}
    for name in ("hip", "shoulder", "ankle", "ski"):
        center = midpoint(points["left_" + name], points["right_" + name])
        centers[name] = center
        row[name + "_mid_x"], row[name + "_mid_y"] = center or (None, None)

    hip, shoulder = centers["hip"], centers["shoulder"]
    torso = vector(shoulder, hip)
    offset("head_from_shoulders", points["nose"], shoulder)
    offset("hip_from_skis", hip, centers["ski"])
    offset("hip_from_ankles", hip, centers["ankle"])

    row["shoulder_roll_deg"] = angle(
        vector(points["left_hip"], points["right_hip"]),
        vector(points["left_shoulder"], points["right_shoulder"]),
    )

    for side in SIDES:
        prefix = side + "_"
        shoulder_side, elbow, wrist, pelvis, knee, ankle, foot = (
            points[prefix + name] for name in JOINTS
        )
        offset(prefix + "wrist_from_elbow", wrist, elbow)
        for name, a, vertex, b in (
            ("elbow", shoulder_side, elbow, wrist),
            ("knee", pelvis, knee, ankle),
            ("ankle", knee, ankle, foot),
        ):
            value = angle(vector(vertex, a), vector(vertex, b))
            row[prefix + name + "_deg"] = abs(value) if value is not None else None


def trace_frame(frame, time_s, width, height, detected, labels, threshold):
    row = dict(frame=frame, time_s=time_s, width=width, height=height)
    points = {}
    for name in BODY:
        landmark = detected.get(name)
        point = score = None
        if landmark and landmark.visibility is not None and landmark.presence is not None:
            score = min(landmark.visibility, landmark.presence)
            if not (0 <= landmark.visibility <= 1 and 0 <= landmark.presence <= 1):
                score = None
            elif score >= threshold and 0 <= landmark.x < 1 and 0 <= landmark.y < 1:
                point = (landmark.x * width, landmark.y * height)
        points[name] = point
        row[name + "_x"], row[name + "_y"] = point or (None, None)
        row[name + "_score"] = score

    for side in SIDES:
        marks = labels.get((frame, side), {})
        row[side + "_pole_touch"] = marks.get("touch")
        for name in ("ski", "pole"):
            point = marks.get(name)
            if point and not (0 <= point[0] < width and 0 <= point[1] < height):
                raise ValueError(f"{side} {name} outside frame {frame}")
            key = side + "_" + name
            points[key] = point
            row[key + "_x"], row[key + "_y"] = point or (None, None)
    measure(row, points)
    return row


def trace(args, output):
    import cv2
    import mediapipe as mp

    labels = read_labels(args.labels) if args.labels else {}
    vision = mp.tasks.vision
    indices = {name: vision.PoseLandmark[name.upper()].value for name in BODY}
    options = vision.PoseLandmarkerOptions(
        base_options=mp.tasks.BaseOptions(model_asset_path=str(args.model)),
        running_mode=vision.RunningMode.VIDEO,
    )
    video = cv2.VideoCapture(str(args.video))
    frame = poses = 0
    try:
        fps = video.get(cv2.CAP_PROP_FPS)
        if not video.isOpened() or not 0 < fps <= 1000:
            raise ValueError("cannot open video or read its frame rate")
        with vision.PoseLandmarker.create_from_options(options) as detector:
            while True:
                ok, pixels = video.read()
                if not ok:
                    break
                height, width = pixels.shape[:2]
                timestamp_ms = video.get(cv2.CAP_PROP_POS_MSEC)
                if frame == 0:
                    origin_ms = timestamp_ms if math.isfinite(timestamp_ms) else 0
                    previous_ms = -1
                time_ms = timestamp_ms - origin_ms
                if not math.isfinite(time_ms) or round(time_ms) <= round(previous_ms):
                    time_ms = 0 if not frame else previous_ms + 1000 / fps
                previous_ms = time_ms
                rgb = cv2.cvtColor(pixels, cv2.COLOR_BGR2RGB)
                image = mp.Image(image_format=mp.ImageFormat.SRGB, data=rgb)
                result = detector.detect_for_video(image, round(time_ms))
                detected = {}
                if result.pose_landmarks:
                    detected = {name: result.pose_landmarks[0][i] for name, i in indices.items()}
                    poses += 1
                row = trace_frame(frame, time_ms / 1000, width, height, detected, labels, args.threshold)
                if frame == 0:
                    writer = csv.DictWriter(output, fieldnames=list(row))
                    writer.writeheader()
                writer.writerow(row)
                frame += 1
        if not frame:
            raise ValueError("no decodable video frames")
        expected = video.get(cv2.CAP_PROP_FRAME_COUNT)
        if frame < expected:
            print(f"Warning: decoded {frame} of {expected:g} reported frames", file=sys.stderr)
        if any(index >= frame for index, side in labels):
            raise ValueError("equipment labels extend past the video")
    finally:
        video.release()
    print(f"Detected a pose in {poses}/{frame} frames", file=sys.stderr)


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("video", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--model", type=Path, required=True)
    parser.add_argument("--labels", type=Path)
    parser.add_argument("--threshold", type=float, default=0.5, help="minimum joint score (default 0.5)")
    args = parser.parse_args()
    if not 0 <= args.threshold <= 1:
        parser.error("threshold must be between 0 and 1")
    for path in (args.video, args.model, args.labels):
        if path and (not path.is_file() or path.resolve() == args.output.resolve()):
            parser.error(f"missing input or output aliases input: {path}")
    try:
        with TemporaryDirectory(dir=args.output.parent) as folder:
            temp = Path(folder) / "trace.csv"
            with temp.open("w", encoding="utf-8", newline="") as stream:
                trace(args, stream)
            temp.replace(args.output)
    except (OSError, ImportError, RuntimeError, ValueError, csv.Error) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
