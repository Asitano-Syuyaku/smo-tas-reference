"""KFR の木探索と Tree Triple の序盤探索をローカルで実行する。"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import json
import math
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
KFR = ROOT / "research/kfr-cascade"
TREE = ROOT / "research/tree-triple"
AIR133 = KFR / "results/air133-rock666-tj668.tsv"
SWEEPS = {"roll": "roll_sweep.cpp", "roll2": "roll_sweep2.cpp"}


def write_seeds(a):
    path = a.out / "seeds"
    with a.seeds.open(encoding="utf-8-sig", newline="") as f:
        reader = csv.DictReader(f)
        fields = "jf weak x y z vx vy vz facing".split()
        if reader.fieldnames != fields:
            raise ValueError(f"列名が roll-seeds.csv と異なります {a.seeds}")
        rows = []
        for row in reader:
            if not all(row[k] and math.isfinite(float(row[k])) for k in fields):
                raise ValueError(f"seed の値が不正です {reader.line_num} 行目")
            rows.append(" ".join(str(float(row[k])) for k in fields))
    if a.start + a.count > 4 * len(rows):
        raise ValueError(f"指定できる区画は 0〜{4 * len(rows) - 1}")
    path.write_text("\n".join(rows) + "\n", encoding="ascii")
    return path


def arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest="mode", required=True)
    for name in ("kfr", "tree", *SWEEPS):
        p = modes.add_parser(name)
        inputs = p.add_mutually_exclusive_group(required=True)
        inputs.add_argument("--romfs", type=Path, help="StageData と ObjectData の親")
        inputs.add_argument("--mesh", type=Path, help="生成済みのコース地形")
        p.add_argument("--out", type=Path, required=True, help="新規の出力ディレクトリ")
        p.add_argument("--start", type=int, default=0, help="最初の探索 ID / seed")
        p.add_argument("--count", type=int, default=1, help="連続する ID / seed の個数")
        p.add_argument("--jobs", type=int, default=1, help="同時に起動するプロセス数")
        p.add_argument("--cxx", default=os.environ.get("CXX", "c++"), help="GCC / Clang のパス")
        backend = p.add_mutually_exclusive_group()
        backend.add_argument("--gpu", action="store_true", help="OpenCL GPUで接触候補を事前計算")
        backend.add_argument("--binary", type=Path, help="ビルド済みの探索器を使う")
    modes.choices["kfr"].add_argument("--base", type=Path, default=AIR133, help="基準 TSV")
    tree = modes.choices["tree"]
    tree.add_argument("--seconds", type=float, default=5, help="各 seed の探索秒数")
    tree.add_argument("--pre", type=Path, help="固定する序盤入力")
    tree.add_argument("--init", type=Path, help="前回の候補ファイル")
    for name in SWEEPS:
        p = modes.choices[name]
        p.add_argument("--seeds", type=Path, default=KFR / "results/roll-seeds.csv")
        p.add_argument("--smoke", action="store_true", help="区画の冒頭だけ試算")
    a = parser.parse_args()
    if a.jobs < 1 or a.count < 1 or a.start < 0 or a.start + a.count > 2**31:
        parser.error("jobs と count は正の整数、ID / seed は 0〜2147483647")
    if a.mode == "tree" and not (0 < a.seconds < math.inf):
        parser.error("seconds は正の有限値")
    for key in ("mesh", "binary", "base", "pre", "init", "seeds"):
        path = getattr(a, key, None)
        if path is not None and not path.is_file():
            parser.error(f"--{key} のファイルがありません {path}")
    if a.romfs and not all((a.romfs / d).is_dir() for d in ("StageData", "ObjectData")):
        parser.error("--romfs には StageData と ObjectData の親を指定してください")
    return a


def prepare(a):
    kfr = a.mode != "tree"
    sim = (KFR if kfr else TREE) / "simulator"
    src = sim / "src"
    mesh = a.mesh
    if a.romfs:
        mesh = a.out / ("course.kclcache" if kfr else "lost.kcl")
        export = src / "geometry_export.py" if kfr else TREE / "scripts/export_lost.py"
        args = ["--romfs-tools", ROOT / "tools/romfs"] if kfr else []
        subprocess.run([sys.executable, "-I", export, a.romfs, mesh, *args], check=True)
    if a.binary:
        return a.binary.resolve(), mesh
    main = src / "opt.cpp"
    if kfr:
        main = sim / "validation" / SWEEPS.get(a.mode, "tree_search.cpp")
    exe = a.out / (a.mode + "_search" + (".exe" if os.name == "nt" else ""))
    flags = ["-DSMO_OPENCL"] if a.gpu else []
    libs = ["-lOpenCL"] if a.gpu else []
    subprocess.run([a.cxx, *flags, "-O3", "-std=c++20", "-ffp-contract=off", "-I", src,
                    main, src / "motion.cpp", src / "input.cpp", src / "jumpfire.cpp",
                    "-o", exe, *libs], check=True)
    return exe.resolve(), mesh


def search(a):
    a.out.mkdir(parents=True, exist_ok=False)
    seeds = write_seeds(a) if a.mode in SWEEPS else None
    exe, mesh = prepare(a)
    env = os.environ.copy()
    for name in ("PRE", "INIT"):
        env.pop(name, None)
    kfr = a.mode == "kfr"
    if a.mode == "tree":
        if a.pre:
            env["PRE"] = str(a.pre.resolve())
        if a.init:
            env["INIT"] = str(a.init.resolve())

    def run(i):
        if seeds:
            args = [seeds, str(i)]
            if a.smoke:
                args.append("smoke")
        elif kfr:
            args = [a.base, str(i)]
        else:
            args = [str(i), str(a.seconds)]
        raw = a.out / f"run-{i}.txt"
        with raw.open("wb") as output:
            subprocess.run([exe, mesh, *args], env=env, stdout=output, check=True)
        return raw

    rows = []
    with ThreadPoolExecutor(max_workers=min(a.jobs, a.count)) as pool:
        for raw in pool.map(run, range(a.start, a.start + a.count)):
            with raw.open(encoding="utf-8") as f:
                for line in f:
                    if line.startswith("count "):
                        print(line.strip())
                    elif line.strip():
                        score = float(line.split()[-1 if seeds else 0])
                        if not math.isfinite(score) or (not seeds and "|" not in line):
                            raise ValueError(f"候補の形式が不正です {raw}")
                        rows.append((score, line))
    rows.sort(key=lambda item: item[0], reverse=kfr)
    with (a.out / "ranked.txt").open("w", encoding="utf-8") as f:
        f.writelines(line for _, line in rows)
    if rows and not seeds:
        params = rows[0][1].split("|")[1].split()
        if len(params) != (14 if kfr else 26):
            raise ValueError("候補のパラメータ数が不正です")
        args = [a.base, "--trace"] if kfr else ["dump"]
        with (a.out / "best.csv").open("wb") as trace:
            subprocess.run([exe, mesh, *args, *params], stdout=trace, env=env, check=True)
    summary = dict(vars(a), candidates=len(rows), game_replay_verified=False)
    (a.out / "summary.json").write_text(
        json.dumps(summary, default=str, indent=2) + "\n", encoding="utf-8")
    print(f"{len(rows)} 件の計算候補を保存しました {a.out}")


if __name__ == "__main__":
    try:
        search(arguments())
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        sys.exit(f"探索を完了できませんでした {exc}")
