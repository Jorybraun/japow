"""Run with python -B -m unittest discover -s Tools/LineCheck."""

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import analyze


def replay(route="Touch"):
    """Synthetic 30 Hz trace with a finish at 463 and a retry at 495."""
    for frame in range(-20, 529):
        retry = frame >= 495
        moving = 2 <= frame < 463 or retry
        t = frame - 495 if retry else max(frame - 2, 0)
        x = min(142, 4 + t * 138 / 461)
        braking = 255 <= t <= 289
        speed = 5 if braking else 10
        if not moving:
            speed = 0
        setback = 0.34 if braking else 0
        tail = 40 if braking else 15
        catch = 0.52 if 370 <= t < 395 else 0
        first = int(t >= 112)
        middle = int(route == "Touch" and t >= 132)
        last = int(t >= 145)
        yield (f"LogTemp: Display: LineCheck {frame} {int(moving)} {x:.4f} 0 {speed} 0 0 "
               f"{setback} {catch} 100 100 {tail} {tail} 0.12 0.13 "
               f"{int(t >= 195)} {int(195 <= t < 198)} {first} {middle} {last}")


class LineCheckTests(unittest.TestCase):
    def test_development_row(self):
        # Captured Win64 UE Development log. The bracketed counter is not T.
        row = analyze.parse_row(
            "[2026.12.20-21.11.09:272][148]LogTemp: Display: LineCheck 102 1 22.8654 "
            "0.0000 10.3877 0.0000 1.0000 0.0000 0.0000 86.2750 86.4200 0.0000 "
            "0.0000 0.1612 0.1612 0 0 0 0 0")
        self.assertEqual((row.frame, row.speed, row.right, row.sink_left, row.crowns),
                         (102, 10.3877, 86.42, 0.1612, "000"))

    def test_cli(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "Japow.log"
            for route, encoding in (("Touch", "utf-8-sig"), ("Clear", "utf-16")):
                log.write_text(f"LogInit: Command Line: -LineCheck={route}\n" +
                               "\nLogTemp: Display: JAPOW pole\n".join(replay(route)), encoding)
                command = [sys.executable, analyze.__file__, str(log), "--route", route]
                result = subprocess.run(command, capture_output=True, text=True, check=True)
                report = json.loads(result.stdout)
                self.assertEqual(report["samples"], 549)
                self.assertEqual(report["retry_frame"], 495)
                self.assertEqual(report["planted_frames"], 3)
                self.assertEqual("110" in report["crown_frames"], route == "Touch")
            result = subprocess.run(command[:-1] + ["Touch"], capture_output=True, text=True)
            self.assertEqual(result.returncode, 1)
            self.assertIn("expected crowns", result.stderr)

    def test_bad_trace(self):
        first, second, third = list(replay())[:3]
        for lines in ([], [first, third], [first, first], [first + " 0"],
                      [first, second[:-2]], [first.replace("0.12", "nan")],
                      [first[:-1] + "2"], [first.replace("15 15", "101 15")]):
            with self.subTest(lines=lines), self.assertRaises(ValueError):
                analyze.read_trace(lines)

    def test_retry(self):
        rows = analyze.read_trace(replay())
        with self.assertRaisesRegex(ValueError, "incomplete"):
            analyze.analyze(rows[:-1], "Touch")
        retry_index = 495 - rows[0].frame
        for changes in (dict(crowns="111"), dict(plants=1), dict(x=142)):
            bad = rows.copy()
            bad[retry_index] = bad[retry_index]._replace(**changes)
            with self.assertRaisesRegex(ValueError, "retry"):
                analyze.analyze(bad, "Touch")
        rows[retry_index] = rows[retry_index - 1]._replace(frame=495)
        with self.assertRaisesRegex(ValueError, "one-press retry"):
            analyze.analyze(rows, "Touch")

    def test_contact_and_motion_regressions(self):
        rows = analyze.read_trace(replay())
        no_catch = analyze.analyze([r._replace(catch=0) for r in rows], "Touch")
        self.assertIsNone(no_catch["recovery_frame"])
        self.assertIn("edge catch", no_catch["failures"][0])
        approach = 113 - rows[0].frame  # Last sample before first contact.
        rows[approach] = rows[approach]._replace(speed=3)
        rows = [r._replace(plants=0, planted=0, setback=0, catch=0.3,
                           speed=10 if 251 <= r.frame <= 291 else r.speed) for r in rows]
        report = analyze.analyze(rows, "Touch")
        self.assertEqual(report["approach_mps"], 3)
        self.assertIsNone(report["recovery_frame"])
        self.assertEqual(len(report["failures"]), 5)


if __name__ == "__main__":
    unittest.main()
