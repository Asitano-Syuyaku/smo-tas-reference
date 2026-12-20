"""Spinpound RCV → QT Roll. All angles are AB degrees, distances in u."""
import argparse
import csv
from collections import defaultdict
from pathlib import Path

import numpy as np

ROOT = Path(__file__).parent
# Turn magnitude -> AB on first ZL before QT Roll, from bike-arc400 trials
LOW_ZL = {10.05: 97.95, 15: 119.5, 20: 138.26, 21: 141.78,
          22: 145.2, 25: 155.06, 30: 170.5, 40.978: 120.722}


def trials():
    groups = defaultdict(list)
    for filename in ("bike-arc400.csv", "bike-arc2000.csv", "grid-arc.csv"):
        routes = defaultdict(list)
        with (ROOT / filename).open() as stream:
            for row in csv.DictReader(stream):
                if "turn_deg" in row:
                    turn = float(row["turn_deg"])
                    key = 400, 180 - turn, LOW_ZL[turn]
                else:
                    key = int(row.get("height", 2000)), float(row["aim"]), float(row["zl_ab"])
                routes[key].append(row)
        for (height, aim, zl), rows in routes.items():
            start = rows[0]
            roll = next(r for r in rows if r["state"] == "Rolling")
            frame = int(roll["frame"])
            dx = float(roll["x"]) - float(start["x"])
            dz = float(roll["z"]) - float(start["z"])
            # Project onto the target axis and its perpendicular.
            heading = {400: 270, 2000: 180}.get(height, 90)
            forward, side = {270: (-dx, dz), 180: (-dz, dx), 90: (dx, dz)}[heading]
            drift = np.radians(float(roll["direction"]) - heading)
            if heading != 270:
                drift = -drift
            groups[height, frame].append(
                [aim, zl, forward, side, float(roll["speed"]), drift])
    return groups


def candidates(samples, measured_only):
    data = np.array(sorted(samples))
    for row in data:
        yield "実測入力", row
    if measured_only or len(data) < 4:
        return
    # Fit the outputs together within one landing and button timing.
    angles = data[:, 0]
    center = angles.mean()
    fit = np.polynomial.polynomial.polyfit(angles - center, data[:, 1:], 2)
    for aim in np.arange(np.ceil(angles.min() * 10), angles.max() * 10) / 10:
        if np.min(abs(angles - aim)) < 1e-6:
            continue
        values = np.polynomial.polynomial.polyval(aim - center, fit)
        yield "回帰入力", (aim, *values)


def search(height, distance, tolerance, measured_only=False):
    results = []
    for (drop, frame), samples in trials().items():
        if height != drop:
            continue
        for source, (aim, zl, forward, side, speed, drift) in candidates(samples, measured_only):
            if forward > distance:
                continue
            velocity = speed
            for elapsed in range(46):
                if forward >= distance:
                    if abs(side) <= tolerance:
                        results.append((frame + elapsed, abs(side), source, aim, zl,
                                        frame, speed, forward, side))
                    break
                if elapsed == 15:
                    velocity = min(35, velocity)
                elif elapsed > 15:
                    velocity *= 0.998
                forward += velocity * np.cos(drift)
                side += velocity * np.sin(drift)
    return sorted(results)


def grid_script(height, aim, zl):
    """DevTestShapesStage, with the same ten settling frames as the trials."""
    x, z, inputs, falling, angle, weak = {
        600: (1592, 1900, [(1, 0), (1, 270), (2, 270.6563)], 22, 83.5126, [240, 265]),
        800: (1792, 2600, [(1, 330), (1, 270), (2, 270.4629)], 29, 81.8258, [260]),
        1000: (1990, 3200, [(1, 270), (3, 271.0567)], 34, 80.1702, [260]),
    }[height]
    lines = [
        "/absStick on", f"/tp {x} {height + 2} {z} 0", "15", "1\tls(0)", "18",
        "12\tls(90)/ls(180)/ls(270)/ls(0)", "6", "1\tb", "2", "3\tzl",
        f"5\tzl\tls({aim:.4f})", f"1\tzl\ty\tls({aim:.4f})\tm-u", "1\tb", "15",
    ]
    for frames, offset in inputs + [(falling, angle)]:
        lines.append(f"{frames}\tls({(aim + offset) % 360:.4f})")
    for offset in weak:
        lines.append(f"1\tls(0.11; {(aim + offset) % 360:.4f})")
    lines.extend([f"1\tls({(aim + 320) % 360:.4f})", f"1\tls({zl:.4f})",
                  f"1\tzl\tls({zl:.4f})", "1\tzl\ty", "60\tzl"])
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="横ずれ上限内で目標距離に達する最短候補を探す")
    parser.add_argument("height", type=int, choices=sorted({h for h, _ in trials()}))
    parser.add_argument("distance", type=float, help="開始地点からの前進距離 (u)")
    parser.add_argument("tolerance", type=float, help="到達時の横ずれ絶対値の上限 (u)")
    parser.add_argument("--measured-only", action="store_true", help="実測した入力だけを比較")
    parser.add_argument("--tsv", type=Path, help="DevTestShapesStage の最短候補を新規保存")
    args = parser.parse_args()
    if args.tsv and args.height not in (600, 800, 1000):
        parser.error("TSV 出力は DevTestShapesStage の 600 / 800 / 1000u 用です")
    if not (0 < args.distance < np.inf and 0 <= args.tolerance < np.inf):
        parser.error("距離は正、横ずれ上限は 0 以上の有限値を指定してください")
    choices = search(args.height, args.distance, args.tolerance, args.measured_only)
    if not choices:
        parser.exit(1, "該当候補なし（探索範囲は Roll 開始から 45f 後まで）\n")
    if args.tsv:
        _, _, source, aim, zl, *_ = choices[0]
        try:
            with args.tsv.open("x") as stream:
                stream.write(grid_script(args.height, aim, zl))
        except OSError as exc:
            parser.error(str(exc))
        print(f"{source} を {args.tsv} に保存（再生時は冒頭の待機分 +10f）")
    for kind in ("実測入力", "回帰入力"):
        best = next((r for r in choices if r[2] == kind), None)
        if best:
            arrival, _, source, aim, zl, roll, speed, distance, side = best
            print(f"{source} 予測 f{arrival} 前進 {distance:.2f}u 横ずれ {side:+.2f}u "
                  f"AB f49 {aim:.4f}° ZL時 {zl:.4f}° Roll f{roll} 初速 {speed:.3f} u/fr")
