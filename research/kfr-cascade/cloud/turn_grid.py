"""Local TJ stick-change sweep from measured SJ starts; requires NumPy and KCL."""
import argparse
import csv
import heapq
from itertools import islice
from pathlib import Path
from types import SimpleNamespace

import numpy as np

from air_batch import integrate
from contact import Stump
from search import HEADER, TARGETS, TJ_FRAMES, candidates, flight, traces

TURN = 8
OFFSETS = tuple(i for i in range(-100, 101, 10) if i)


def finish(rows, offsets, gpu=False):
    # Reuse tick eight when available. No second
    # setup at the stick change: lateral velocity and axis cap carry through.
    foot = np.array([complex(r[20], r[21]) for r in rows])
    velocity = np.array([complex(r[22], r[23]) for r in rows])
    axis = velocity / np.abs(velocity)
    speed = np.minimum(np.abs(velocity), 24)
    cap = np.maximum(speed, np.minimum(30, 14 + np.array([r[11] for r in rows])))
    p = []
    u = []
    for origin, v, direction, row in zip(foot, velocity, axis, rows):
        if row[0] is None:
            pos, vel = row[-2:]
        else:
            pos, vel = list(flight(origin, v, complex(row[24], row[25]), row[9], TURN))[-1]
        p.append(pos)
        u.append(vel/direction)
    angles = (np.array([r[9] for r in rows])[:, None] + np.asarray(offsets)) % 360
    stick = np.exp(-1j * np.deg2rad(angles)) / axis[:, None]
    pos = np.asarray(p)
    local = np.asarray(u)
    data = np.empty((9, *angles.shape))
    for dest, col in zip(data, (pos.real, pos.imag, local.real, local.imag,
                                axis.real, axis.imag, cap)):
        dest[:] = col[:, None]
    data[7] = stick.real
    data[8] = .3*stick.imag
    x, z = integrate(data.reshape(9, -1), TJ_FRAMES - TURN, gpu)
    end = (x + 1j*z).reshape(angles.shape)
    gap = np.full(end.shape, np.inf)
    for center in TARGETS:
        d = (end - center) * np.exp(-1j*np.pi/4)
        gap = np.minimum(gap, np.maximum(abs(d.real), abs(d.imag))-200)
    return angles, end, gap


def order(row):
    return row[0] > 0, row[1]+row[2], row[0], row[3:10], row[-1]


def run(mesh, out, top, gpu=False):
    opts = SimpleNamespace(max_sj=3, max_delay=1, reference=False, free_sj=True,
                           spiral=True, step=1, radius=220, lag=2, duration=8,
                           half=200, margin=20, appear=None, keep_hits=False,
                           prefix_only=True, collider=Stump(mesh))
    stream = candidates(traces(), opts)
    best = []
    counts = {}
    while rows := list(islice(stream, 1024)):
        angles, end, gap = finish(rows, OFFSETS, gpu)
        for i, row in enumerate(rows):
            key = row[3], row[2]
            stats = counts.setdefault(key, [0, 0, float('inf')])
            stats[0] += len(OFFSETS)
            stats[1] += int(np.count_nonzero(gap[i] <= 0))
            stats[2] = min(stats[2], float(gap[i].min()))
            j = int(gap[i].argmin())
            point = end[i,j]
            best.append((float(gap[i,j]), *row[1:14], point.real, point.imag,
                         *row[16:len(HEADER)], row[6]+TURN, int(angles[i,j])))
        best = heapq.nsmallest(top, best, key=order)
    with out.open('w', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(HEADER+['turn_input', 'end_angle'])
        w.writerows(best)
    with out.with_suffix('.summary.csv').open('w', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(['seed', 'sj_B', 'paths', 'inside', 'min_miss'])
        for key, (n, hits, dist) in sorted(counts.items()):
            w.writerow([*key, n, hits, round(dist, 3)])
    print('paths', sum(s[0] for s in counts.values()), 'inside', sum(s[1] for s in counts.values()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--gpu', action='store_true', help='CUDA binary64 via CuPy')
    parser.add_argument('--mesh', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--top', type=int, default=100)
    args = parser.parse_args()
    if args.top < 1:
        parser.error('top must be positive')
    run(args.mesh, args.out, args.top, args.gpu)
