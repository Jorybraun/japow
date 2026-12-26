"""Validate one full 30 Hz Three Crowns Development replay and print JSON.

Run after -RenderOffscreen -NoXInput -benchmark -fps=30 -LineCheck=Touch:
    python Tools/LineCheck/analyze.py Saved/Logs/Japow.log --route Touch
Use Clear in both places for the release line. Exit 1 indicates a bad trace.
"""

import argparse
import json
import math
import re
import sys
from itertools import groupby
from pathlib import Path
from typing import NamedTuple


class Sample(NamedTuple):
    frame: int
    moving: int
    x: float
    y: float
    speed: float
    heading: float
    flexion: float
    setback: float
    catch: float
    left: float
    right: float
    tail_left: float
    tail_right: float
    sink_left: float
    sink_right: float
    plants: int
    planted: int
    crowns: str


# Match the payload, never the Unreal frame prefix or the echoed command line.
ROW = re.compile(r"(?:LogTemp:\s*Display:\s*|^\s*)LineCheck(?:\s+|$)")


def parse_row(line):
    match = ROW.search(line)
    if not match:
        return None
    fields = line[match.end():].split()
    if len(fields) != 20:
        raise ValueError(f"expected 20 LineCheck fields, got {len(fields)}")
    if any(fields[i] not in ("0", "1") for i in (1, 16, 17, 18, 19)):
        raise ValueError("invalid moving, planted or crown flag")
    values = list(map(float, fields[2:15]))
    if not all(map(math.isfinite, values)):
        raise ValueError("non-finite motion value")
    row = Sample(int(fields[0]), int(fields[1]), *values, int(fields[15]),
                 int(fields[16]), "".join(fields[17:]))
    if row.plants < row.planted or row.speed < 0 or min(row.sink_left, row.sink_right) < 0:
        raise ValueError("invalid pole count, speed or sink")
    if not (0 <= row.tail_left <= row.left and 0 <= row.tail_right <= row.right):
        raise ValueError("tail load outside ski support")
    return row


def read_trace(lines):
    rows = []
    for number, line in enumerate(lines, 1):
        try:
            row = parse_row(line)
        except ValueError as error:
            raise ValueError(f"line {number}: {error}") from error
        if row is None:
            continue
        expected = len(rows) - 20  # FLineCheck skips the first 25 warm-up frames.
        if row.frame != expected or row.frame > 720:
            raise ValueError(f"line {number}: expected frame {expected} (max 720), got {row.frame}")
        rows.append(row)
    if not rows:
        raise ValueError("no LineCheck samples")
    return rows


def split_run(rows):
    phases = [list(group) for _, group in groupby(rows, key=lambda r: r.moving)]
    if len(phases) != 4 or rows[0].moving:
        raise ValueError("expected idle, descent, stop and moving retry")
    idle, descent, stopped, retry = phases
    finish = stopped[0].frame
    if descent[0].frame not in (1, 2) or any(
        r.x != 4 or r.speed or r.crowns != "000" or r.plants for r in idle
    ):
        raise ValueError("invalid start at 4 m")
    if any(r.x != 142 or r.speed for r in stopped):
        raise ValueError(f"frame {finish}: expected stop at 142 m")
    if rows[-1].frame != min(finish + 65, 720):
        raise ValueError(f"incomplete or extra frames after finish at {finish}")

    # Check.Tick logs before HandleKeys and physics. The next sample can
    # already include four 120 Hz substeps after the press at finish + 30.
    first = retry[0]
    if first.frame - finish not in (31, 32) or not 4 <= first.x < 5:
        raise ValueError(f"frame {first.frame}: expected one-press retry near 4 m")
    if any(r.crowns != "000" or r.plants for r in retry):
        raise ValueError("stale crown or pole state on retry")
    if retry[-1].x <= 5 or retry[-1].speed <= 0:
        raise ValueError("retry stalled")
    for before, after in zip(rows, rows[1:]):
        if after is not first and (after.x < before.x or after.plants < before.plants):
            raise ValueError(f"frame {after.frame}: position or pole counter regressed")
    return descent, stopped, retry


def analyze(rows, route):
    descent, stopped, retry = split_run(rows)
    contacts = [next(group) for _, group in groupby(descent + stopped, key=lambda r: r.crowns)]
    masks = [r.crowns for r in contacts]
    expected = ["000", "100", "110", "111"] if route == "Touch" else ["000", "100", "101"]
    if masks != expected or contacts[-1].frame >= stopped[0].frame:
        raise ValueError(f"{route}: expected crowns {expected} during descent, got {masks}")
    approach = descent[contacts[1].frame - descent[0].frame - 1]

    # Inputs in LineCheck.h take effect after the logged sample. Measure
    # glide during the aft pull and recovery only after the sweep ends.
    pull = [r for r in descent if 251 <= r.frame <= 291]
    sweep = [r for r in descent if 320 < r.frame <= 346]
    if not pull or not sweep or descent[-1].frame <= 346:
        raise ValueError("descent did not cover the scripted pull and sweep")
    slowest = min(pull, key=lambda r: r.speed)
    peak = max(sweep, key=lambda r: r.catch)
    recovered = None
    if peak.catch > 0.2:
        recovered = next((r.frame for r in descent
                          if r.frame > 346 and abs(r.catch) < 0.05 and r.speed > 0), None)
    failures = []
    if approach.speed <= 5:
        failures.append("lost momentum approaching the first crown")
    planted_frames = sum(r.planted for r in descent)
    if not stopped[0].plants or not planted_frames:
        failures.append("no pole contact observed during descent")
    if slowest.speed < 0.85 * pull[0].speed:
        failures.append("excessive speed loss during aft pull")
    if not any(r.setback > 0.2 and r.tail_left > 0.30 * r.left
               and r.tail_right > 0.30 * r.right for r in pull):
        failures.append("aft pull failed to load both tails")
    if recovered is None:
        failures.append("expected edge catch above 0.2 then release below 0.05 while gliding")

    return {
        "route": route,
        "samples": len(rows),
        "crown_frames": {r.crowns: r.frame for r in contacts[1:]},
        "approach_mps": approach.speed,
        "plants": stopped[0].plants,
        "planted_frames": planted_frames,
        "pull_entry_mps": pull[0].speed,
        "pull_min_mps": slowest.speed,
        "max_setback_m": max(r.setback for r in pull),
        "peak_edge_catch": peak.catch,
        "recovery_frame": recovered,
        "finish_frame": stopped[0].frame,
        "retry_frame": retry[0].frame,
        "retry_end_m": retry[-1].x,
        "failures": failures,
    }


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("log", type=Path)
    parser.add_argument("--route", choices=("Touch", "Clear"), required=True)
    args = parser.parse_args()
    try:
        with args.log.open("rb") as source:
            bom = source.read(2)
        encoding = "utf-16" if bom in (b"\xff\xfe", b"\xfe\xff") else "utf-8-sig"
        with args.log.open(encoding=encoding, errors="replace") as lines:
            report = analyze(read_trace(lines), args.route)
    except (OSError, ValueError) as error:
        print(f"{args.log}: {error}", file=sys.stderr)
        return 1
    print(json.dumps(report, indent=2))
    return int(bool(report["failures"]))


if __name__ == "__main__":
    sys.exit(main())
