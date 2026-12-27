"""テキスト形式の TAS 入力の可変部分を全列挙し、任意の再生コマンドで採点する。"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import heapq
from itertools import islice, product
import json
import math
from pathlib import Path
import re
import subprocess
import sys
import tempfile

SLOT = re.compile(r"{{(\w+)}}")


def load_axes(path, template):
    axes = json.loads(path.read_text(encoding="utf-8-sig"))
    names = set(SLOT.findall(template))
    if not names or not isinstance(axes, dict) or names != axes.keys():
        raise ValueError(f"入力中の変数と JSON のキーを一致させてください {sorted(names)}")
    for key, values in axes.items():
        if not isinstance(values, list) or not values:
            raise ValueError(f"{key} に空でない配列を指定してください")
        for v in values:
            if type(v) not in (str, int, float) or (isinstance(v, float) and not math.isfinite(v)):
                raise ValueError(f"{key} の候補には文字列か有限の数値を指定してください")
        if len(set(map(str, values))) != len(values):
            raise ValueError(f"{key} の候補が重複しています")
    return axes


def score_trace(path, column, minimize, filters):
    best = None
    with path.open(encoding="utf-8-sig", newline="") as f:
        reader = csv.DictReader(f)
        missing = {column, *filters} - set(reader.fieldnames or [])
        if missing:
            raise ValueError(f"採点用 CSV に列がありません {sorted(missing)}")
        for row in reader:
            if any(row[k] != v for k, v in filters.items()):
                continue
            if not row[column]:
                raise ValueError(f"採点用 CSV の {reader.line_num} 行目に {column} がありません")
            value = float(row[column])
            if not math.isfinite(value):
                raise ValueError(f"{column} に有限でない値があります")
            if best is None or (value < best if minimize else value > best):
                best = value
    return best


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("template", type=Path)
    p.add_argument("axes", type=Path, help="変数ごとの候補を並べた JSON")
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--budget", type=int, default=1000, help="全組み合わせ数の上限")
    p.add_argument("--jobs", type=int, default=1)
    p.add_argument("--gpu", action="store_true", help="OpenCL GPU で入力を一括生成")
    p.add_argument("--top", type=int, default=10, help="採点後に残す入力数")
    scores = p.add_mutually_exclusive_group()
    scores.add_argument("--min", metavar="COLUMN")
    scores.add_argument("--max", metavar="COLUMN")
    p.add_argument("--where", action="append", default=[], metavar="COLUMN=VALUE")
    p.add_argument("--run", nargs=argparse.REMAINDER, help="末尾に再生コマンドを指定。{input} と {csv} を置換")
    a = p.parse_args()
    column = a.min or a.max
    if min(a.jobs, a.top, a.budget) < 1:
        p.error("jobs、top、budget は正の整数")
    if a.run is not None:
        if not column or not {"{input}", "{csv}"}.issubset(a.run):
            p.error("--min または --max と、独立した引数 {input}、{csv} が必要です")
    elif column or a.where:
        p.error("採点には --run が必要です")
    filters = dict(item.split("=", 1) for item in a.where)
    if len(filters) != len(a.where):
        p.error("--where で同じ列を複数回指定できません")
    template = a.template.read_bytes().decode("utf-8")
    axes = load_axes(a.axes, template)
    total = math.prod(map(len, axes.values()))
    if total > a.budget:
        p.error(f"全 {total} 通りが --budget {a.budget} を超えています")
    a.out.mkdir(parents=True, exist_ok=False)

    def render(values):
        params = dict(zip(axes, values))
        return SLOT.sub(lambda match: str(params[match[1]]), template).encode("utf-8")

    def evaluate(item):
        i, values, data = item
        if data is None:
            data = render(values)
        name = f"{i:06d}{a.template.suffix}"
        if not a.run:
            (a.out / name).write_bytes(data)
            return None
        with tempfile.TemporaryDirectory(dir=a.out.resolve()) as tmp:
            source, trace = Path(tmp) / name, Path(tmp) / "trace.csv"
            source.write_bytes(data)
            paths = {"{input}": source, "{csv}": trace}
            subprocess.run([paths.get(arg, arg) for arg in a.run], check=True)
            return score_trace(trace, column, bool(a.min), filters)

    def candidates():
        if a.gpu:
            try:
                import grid_opencl
            except ImportError as exc:
                raise ValueError("--gpu には pyopencl と numpy が必要です") from exc
            try:
                rendered = grid_opencl.expand(template, SLOT, axes)
                for i, (values, data) in enumerate(zip(product(*axes.values()), rendered, strict=True)):
                    yield i, values, data
            except grid_opencl.cl.Error as exc:
                raise ValueError(f"OpenCL で入力を生成できません {exc}") from exc
        else:
            for i, values in enumerate(product(*axes.values())):
                yield i, values, None

    items = candidates()
    top = []
    hits = 0
    with (a.out / "results.csv").open("w", encoding="utf-8", newline="") as file, \
            ThreadPoolExecutor(max_workers=a.jobs) as pool:
        writer = csv.writer(file)
        writer.writerow(["id", "score", *("input." + key for key in axes)])
        while batch := list(islice(items, a.jobs * 4)):
            for (i, values, _), score in zip(batch, pool.map(evaluate, batch)):
                writer.writerow([i, score, *values])
                if score is not None:
                    hits += 1
                    heapq.heappush(top, (score if a.max else -score, -i, values))
                    if len(top) > a.top:
                        heapq.heappop(top)
    for rank, (_, neg_id, values) in enumerate(sorted(top, reverse=True), 1):
        name = f"rank-{rank:03d}-{abs(neg_id):06d}{a.template.suffix}"
        (a.out / name).write_bytes(render(values))
    print(f"{total} 通り完了" + (f"、条件一致 {hits} 通り" if a.run else ""))


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        sys.exit(f"探索を中断しました {exc}")
