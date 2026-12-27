"""Convert one ordered LunaKit watch stream per run to a compact CSV."""
import csv
import json
import sys
from pathlib import Path


def samples(stream):
    last = 0
    seen = {}
    for _, row in stream:
        frame = row.get("qtf", 0)
        if frame < last:
            if frame or last < 520:
                raise ValueError("unexpected frame reset")
            last = 0
            continue
        if frame and not last and seen:
            raise ValueError("multiple replays")
        last = frame
        if frame < 390:
            continue
        state = int(row["qts"]).to_bytes(8, "little").rstrip(b"\0").decode()
        value = [round(row["qt"+k], 5) for k in "xyzuvwa"] + [state]
        if frame in seen and seen[frame] != value:
            raise ValueError(f"conflicting F{frame}")
        seen[frame] = value
    if max(seen, default=0) < 520:
        raise ValueError("incomplete run")
    return seen


if __name__ == "__main__":
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow("run frame x y z vx vy vz facing state_fragment".split())
    for path in map(Path, sys.argv[1:]):
        for frame, value in samples(json.loads(path.read_text())).items():
            out.writerow([path.stem, frame, *value])
