"""CPU sweep without private KCL. Recheck shortlisted paths locally with --screen."""
import argparse
import csv
import itertools
from concurrent.futures import ProcessPoolExecutor
from contextlib import nullcontext
from functools import lru_cache
from pathlib import Path
from types import SimpleNamespace

from search import HEADER, candidates, flight, rank, traces

MAX_JOBS = 64


@lru_cache(maxsize=1)
def dataset():
    return traces()


def sweep(task):
    name, angles, step, maximum = task
    opts = SimpleNamespace(free_sj=True, reference=False, step=step, angles=angles,
                           max_sj=maximum, max_delay=1, spiral=True, radius=220,
                           lag=5, duration=8, half=200, margin=20, collider=None,
                           appear=None)
    count = 0
    kept = []
    # Consecutive TJ angles share the same launch. Retain every projection
    # inside, plus the best miss per 25-unit clearance band per launch.
    stream = candidates({name: dataset()[name]}, opts)
    for _, group in itertools.groupby(stream, key=lambda r: r[1:9]):
        bands = {}
        for row in group:
            count += 1
            if row[0] <= 0:
                kept.append(row)
            else:
                band = int(row[16] // 25)
                if band not in bands or rank(row) < rank(bands[band]):
                    bands[band] = row
        kept.extend(bands.values())
    return count, kept


def tasks_for(jobs, step, maximum):
    if not 1 <= jobs <= MAX_JOBS:
        raise ValueError("jobs must be 1 to 64")
    angles = range(30, 271, step)
    names = [name for name in dataset() if not name.startswith('v')]
    # Some angles miss the cloud entirely. Leave multiple tasks per core.
    width = max(1, min(24, len(names)*len(angles)//(jobs*6)))
    return [(name, angles[i:i+width], step, maximum)
            for i in range(0, len(angles), width) for name in names]


def run(jobs, step, maximum):
    tasks = tasks_for(jobs, step, maximum)
    count, rows = 0, []
    with (ProcessPoolExecutor(max_workers=min(jobs, len(tasks))) if jobs > 1 else nullcontext()) as pool:
        results = pool.map(sweep, tasks) if pool else map(sweep, tasks)
        for size, batch in results:
            count += size
            rows.extend(batch)
    print(f'{count} trajectories, {len(rows)} shortlisted')
    return sorted(rows, key=lambda r: (rank(r), r))


def screen(src, mesh):
    from contact import Stump
    collider = Stump(mesh)
    with src.open() as f:
        reader = csv.DictReader(f)
        if reader.fieldnames != HEADER:
            raise ValueError('expected a worker CSV')
        for row in reader:
            def pair(key):
                return complex(float(row[key+'_x']), float(row[key+'_z']))
            p, g = pair('foot'), pair('ground')
            v = complex(float(row['launch_vx']), float(row['launch_vz']))
            path = list(flight(p, v, g, int(row['tj_angle']), 8))
            if collider.hit(p, path) < 0:
                row['wall_tick'] = -1
                yield [row[k] for k in HEADER]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--jobs', type=int, default=1)
    parser.add_argument('--step', type=int, default=1)
    parser.add_argument('--max-sj', type=int, default=3)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--screen', type=Path)
    parser.add_argument('--mesh', type=Path)
    args = parser.parse_args()
    if not 1 <= args.jobs <= MAX_JOBS or args.step <= 0 or not 1 <= args.max_sj <= 10:
        parser.error('jobs must be 1 to 64, step must be positive and SJ hold must be 1 to 10')
    if bool(args.screen) != bool(args.mesh):
        parser.error('use --screen and --mesh together')
    if args.screen and args.screen.resolve() == args.out.resolve():
        parser.error('use separate input and output paths')
    rows = (screen(args.screen, args.mesh) if args.screen
            else run(args.jobs, args.step, args.max_sj))
    with args.out.open('w', newline='') as f:
        writer = csv.writer(f, lineterminator='\n')
        writer.writerow(HEADER)
        writer.writerows(rows)


if __name__ == '__main__':
    main()
