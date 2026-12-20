"""保存済みの右 DT / 右 UT と 10.31 の比較。Python 3.11、外部依存なし。"""

import csv
from math import cos, hypot, radians, sin
from pathlib import Path


def read_rows():
    runs = {}
    with Path(__file__).with_name("checkpoints.csv").open(encoding="utf-8", newline="") as f:
        for row in csv.DictReader(f):
            name = row["run"]
            frame = int(row["watch_frame"])
            reference = name == "1031"
            if row["version"] != ("1.0.0" if reference else "1.3.0"):
                raise ValueError(f"{name} F{frame} の版が不一致")
            if frame != int(row["source_frame"]) + (12 if reference else 0):
                raise ValueError(f"{name} F{frame} の時刻換算が不一致")
            speed = hypot(float(row["vx"]), float(row["vz"]))
            if abs(speed - float(row["horizontal_speed"])) > 0.00002:
                raise ValueError(f"{name} F{frame} の水平速度が不一致")
            samples = runs.setdefault(name, {})
            if frame in samples:
                raise ValueError(f"{name} F{frame} の重複")
            samples[frame] = row
    return runs


def main():
    runs = read_rows()
    ref = runs["1031"]
    angle = radians(230)
    for name, samples in runs.items():
        for frame, row in samples.items():
            lag = row["behind_1031_230"]
            if frame not in ref:
                if lag:
                    raise ValueError(f"{name} F{frame} は比較元が欠測")
                continue
            dx = float(ref[frame]["x"]) - float(row["x"])
            dz = float(ref[frame]["z"]) - float(row["z"])
            if abs(dx * sin(angle) + dz * cos(angle) - float(lag)) > 0.0006:
                raise ValueError(f"{name} F{frame} の先行量が不一致")

    dt, ut = runs["air133"], runs["ru10"]
    common = dt.keys() & ut.keys() & set(range(437, 669))
    if len(common) != 229:
        raise ValueError(f"比較できる F は {len(common)} 件")
    for frame in sorted(common):
        if dict(dt[frame], run="ru10") != ut[frame]:
            raise ValueError(f"右 DT と右 UT が F{frame} で不一致")
    print(f"右 DT / 右 UT 共通 {len(common)}F で記録値が一致")
    for name in ("air133", "ru10"):
        samples = runs[name]
        speeds = [float(samples[f]["horizontal_speed"]) for f in range(528, 615)]
        if min(speeds) < 28 or max(speeds) < 32:
            raise ValueError(f"{name} が坂の条件を満たさない")
        print(f"{name} F528〜614  最低 {min(speeds):.3f}  最高 {max(speeds):.3f} u/F")
        print(f"F667 の 10.31 の先行量 {samples[667]['behind_1031_230']} u")
    for name in ("1031", "air133", "ru10"):
        rise = runs[name][668]
        if float(rise["y"]) != 1225 or float(rise["vy"]) != 25:
            raise ValueError(f"{name} の岩 TJ が F668 で不一致")


if __name__ == "__main__":
    main()
