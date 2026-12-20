"""3段 Jumpfire 後の QT Roll の水平速度だけを判定する。"""
import argparse
import csv
import math
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "trace130" / "landing"))
from decode import load


def samples(path):
    if path.suffix == ".csv":
        with path.open(newline="") as stream:
            for row in csv.DictReader(stream):
                yield int(row["frame"]), float(row["vx"]), float(row["vz"])
    else:
        header, records = load(str(path))
        if header["dropped"]:
            raise ValueError("dropped trace records")
        for row in records:
            if row["k"] == "Frame":
                yield row["f"], row["F"][3], row["F"][5]


def evaluate(rows, start=522, end=600):
    if start > end:
        raise ValueError("empty interval")
    speeds = {}
    for f, vx, vz in rows:
        if start <= f <= end:
            speed = math.hypot(vx, vz)
            if f in speeds or not math.isfinite(speed):
                raise ValueError(f"duplicate or invalid F{f}")
            speeds[f] = speed
    for f in range(start, end + 1):
        if f not in speeds:
            raise ValueError(f"missing F{f}")
    low = min(speeds, key=speeds.get)
    high = max(speeds, key=speeds.get)
    slow = sorted(f for f, v in speeds.items() if v < 28)
    return dict(passed=not slow and speeds[high] >= 37,
                minimum=speeds[low], minimum_frame=low,
                peak=speeds[high], peak_frame=high,
                below_28=len(slow), first_below=slow[0] if slow else None)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path", type=Path)
    parser.add_argument("--start", type=int, default=522)
    parser.add_argument("--end", type=int, default=600)
    args = parser.parse_args()
    result = evaluate(samples(args.path), args.start, args.end)
    print(result)
    sys.exit(0 if result["passed"] else 1)
