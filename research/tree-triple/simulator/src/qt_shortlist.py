"""Reduce the F519–600 diagnostic grid to at most three replay options."""
import json
import math
import sys
from pathlib import Path


def shortlist(lines):
    seen = set()
    passing = {}
    for line_no, line in enumerate(lines, 1):
        row = list(map(float, line.split()))
        if len(row) != 14 or not all(map(math.isfinite, row)):
            raise ValueError(f"malformed row {line_no}")
        a, w, first, second, pulse, gap, speed, heading, early, x, y, z, vx, vz = row
        key = (a, w, first, second, pulse, gap)
        if key in seen:
            raise ValueError(f"duplicate input at row {line_no}")
        seen.add(key)
        distance = math.hypot(6244-x, -811-z)
        if not (speed >= 28.3 and 230 <= heading <= 270 and 0 <= early < 3651
                and 0 < distance < 2070 and y >= 1070 and z <= 850):
            continue
        toward = ((6244-x)*vx + (-811-z)*vz) / distance
        if toward >= 29:
            passing[key] = (distance, -toward)

    # Test one stick at a time. Missing or rejected neighbours never count.
    stable = []
    for key in passing:
        a, w, *tail = key
        neighbours = sum((round(a+da, 1), round(w+dw, 1), *tail) in passing
                         for da, dw in ((.5, 0), (-.5, 0), (0, .5), (0, -.5)))
        if neighbours >= 2:
            stable.append(key)
    groups = {}
    for key in sorted(stable, key=lambda k: (passing[k], k)):
        groups.setdefault(key[2:], key)
    return dict(simulation_only=True, rows=len(seen), competitive=len(passing),
                stable=len(stable), groups=len(groups), replay=list(groups.values())[:3])


if __name__ == "__main__":
    with Path(sys.argv[1]).open() as source:
        print(json.dumps(shortlist(source), indent=2))
