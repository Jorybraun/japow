"""Run with python -B -m unittest discover -s Tools/Motion (standard library)."""

import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace

from trace_ski import read_labels, trace_frame


def landmark(x, y, score=1):
    return SimpleNamespace(x=x / 800, y=y / 400, visibility=score, presence=1)


def sample(body, labels=None):
    return trace_frame(0, 0, 800, 400, body, labels or {}, 0.5)


class TraceTests(unittest.TestCase):
    def setUp(self):
        self.body = {
            "nose": landmark(200, 50),
            "left_shoulder": landmark(150, 100),
            "right_shoulder": landmark(250, 100),
            "left_elbow": landmark(150, 150),
            "left_wrist": landmark(100, 150),
            "left_hip": landmark(150, 200),
            "right_hip": landmark(250, 200),
            "left_knee": landmark(150, 250),
            "left_ankle": landmark(150, 300),
            "left_foot_index": landmark(175, 300),
            "right_knee": landmark(300, 250),
            "right_ankle": landmark(250, 300),
        }

    def test_angles_in_pixels(self):
        row = sample(self.body)
        self.assertEqual(row["left_knee_deg"], 180)
        self.assertEqual(row["right_knee_deg"], 90)
        self.assertEqual(row["left_elbow_deg"], 90)
        self.assertEqual(row["left_ankle_deg"], 90)
        self.assertEqual(row["hip_from_ankles_down"], -1)
        self.assertEqual(row["left_wrist_from_elbow_right"], -0.5)

    def test_pan_roll_and_scale(self):
        self.body["right_shoulder"] = landmark(250, 125)
        baseline = sample(self.body)
        moved = {name: landmark(500 - p.y * 200, 50 + p.x * 400) for name, p in self.body.items()}
        row = sample(moved)
        self.assertGreater(row["shoulder_roll_deg"], 0)
        for key in ("shoulder_roll_deg", "head_from_shoulders_down", "left_wrist_from_elbow_right",
                    "hip_from_ankles_right", "right_knee_deg"):
            self.assertAlmostEqual(row[key], baseline[key])

    def test_occlusion_and_coincident_joints(self):
        self.body["right_knee"].presence = 0.3
        self.body["left_ankle"] = self.body["left_knee"]
        self.body["nose"] = landmark(-1, 0)
        row = sample(self.body)
        self.assertEqual(row["right_knee_score"], 0.3)
        for key in ("right_knee_x", "right_knee_deg", "left_knee_deg", "left_ankle_deg",
                    "head_from_shoulders_down", "hip_from_skis_right"):
            self.assertIsNone(row[key])
        self.assertEqual(list(row), list(sample({})))
        self.assertIsNone(sample({})["hip_mid_y"])

    def test_manual_touch_and_ski_center(self):
        with TemporaryDirectory() as folder:
            path = Path(folder) / "labels.csv"
            header = "frame,side,ski_x,ski_y,pole_x,pole_y,touch\n"
            left = "0,left,150,310,130,315,1\n"
            path.write_text(header + left + "0,right,250,310,,,0\n")
            marks = read_labels(path)
            row = sample(self.body, marks)
            self.assertAlmostEqual(row["hip_from_skis_down"], -1.1)
            self.assertEqual(row["left_pole_touch"], "1")
            self.assertEqual(row["right_pole_touch"], "0")
            self.assertIsNone(row["right_pole_x"])
            del marks[0, "right"]
            self.assertIsNone(sample(self.body, marks)["ski_mid_x"])
            path.write_text(header + left + left)
            with self.assertRaises(ValueError):
                read_labels(path)
