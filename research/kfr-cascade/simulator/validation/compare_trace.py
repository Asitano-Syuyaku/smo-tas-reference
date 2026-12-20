#!/usr/bin/env python3
"""One-way comparison of a completed replay against the saved watch data.

Nothing here is imported by the predictor. It is a diagnostic, not the acceptance gate.
Use --qt-seed to also verify just the crouch-to-roll component, using observed F521.
"""
import argparse
import csv
import json
import math
from pathlib import Path

VEC = ("x", "y", "z", "vx", "vy", "vz")
REF = ("qtx", "qty", "qtz", "qtu", "qtv", "qtw")

def measured(path):
    a = {}
    duplicates = 0
    for r in json.loads(Path(path).read_text()):
        f = r["qtf"]
        duplicates += f in a
        a[f] = r
    return a, duplicates

def predicted(path):
    samples = {}
    with open(path, newline="") as h:
        for r in csv.DictReader(h):
            f = int(r["frame"])
            vec = tuple(float(r[k]) for k in VEC)
            if f in samples or not all(map(math.isfinite, vec)):
                raise ValueError(f"bad predicted row {f}")
            samples[f] = (vec, r["state"], float(r["facing"]))
    if not samples:
        raise ValueError("empty prediction")
    return samples

def bearing(vx, vz):
    return math.degrees(math.atan2(vx, vz)) % 360

def angle_distance(a, b):
    return abs((a-b+180) % 360-180)

def qt_seed(rows):
    s, g = rows[521], rows[522]
    x, z = s["qtu"], s["qtw"]
    a = math.radians(s["qta"])
    si, co = math.sin(a), math.cos(a)
    fw, side = x*si+z*co, x*co-z*si
    assert fw > 0 and math.hypot(x, z) > 14, "this check is for v19 high-speed neutral Crouch"
    # No 1.2x low-speed Crouch boost. The roll clamps its forward component to 20.
    fw, side = max(20., fw * .95), side * .93
    qx, qz = fw*si+side*co, fw*co-side*si
    return dict(scope="SEEDED_LOCAL_ONLY", frame=522,
                predicted_speed=math.hypot(qx,qz), observed_speed=math.hypot(g["qtu"],g["qtw"]),
                predicted_heading=bearing(qx,qz), observed_heading=bearing(g["qtu"],g["qtw"]),
                vector_error=math.hypot(qx-g["qtu"],qz-g["qtw"]))

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--watch", required=True)
    p.add_argument("--trace")
    p.add_argument("--qt-seed", action="store_true")
    args = p.parse_args()
    if not (args.trace or args.qt_seed):
        p.error("need --trace and/or --qt-seed")
    rows, dup = measured(args.watch)
    if args.trace:
        sim = predicted(args.trace)
        report = {"duplicates_in_watch":dup, "segments":[]}
        for name,lo,hi in [("start",298,300),("normal",298,411),("absolute_roll",412,437),
                            ("rcj",438,473),("sj_rock",474,479),("tj",480,519),("qt",520,538)]:
            matches = sorted(set(rows)&set(sim)&set(range(lo,hi+1)))
            samples = []
            for f in matches:
                v, state, face = sim[f]
                truth = rows[f]
                g = tuple(float(truth[k]) for k in REF)
                samples.append((f,math.dist(v[:3],g[:3]),math.dist(v[3:],g[3:]),
                                angle_distance(face, truth["qta"])))
            report["segments"].append({"segment":name,"coverage":f"{len(matches)}/{hi-lo+1}",
              "missing_watch":sorted(set(range(lo,hi+1))-set(rows)),
              "missing_trace":sorted(set(range(lo,hi+1))-set(sim)),
              "first_pos_gt_1u":next((f for f,x,_,_ in samples if x>1),None),
              "max_pos_error":max((x for _,x,_,_ in samples),default=None),
              "max_vel_error":max((x for _,_,x,_ in samples),default=None),
              "max_facing_error":max((x for _,_,_,x in samples),default=None)})
        print(json.dumps(report, ensure_ascii=False, indent=2, allow_nan=False))
    if args.qt_seed:
        print(json.dumps(qt_seed(rows),indent=2,allow_nan=False))

if __name__ == "__main__":
    main()
