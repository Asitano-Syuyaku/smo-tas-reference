"""Replay the Cascade race from inputs, with a measured state on the first frame only.

air133: from a roll at F412 over the Jumpfire, the QT Roll and the slope to the jump off the rock at F668.
ab1: from standing at F298 to F520, predicted before it was played. Neither run was used to fit the model.
"""
import csv
import ctypes as C
import json
from pathlib import Path

from .inputs import window
from .native import ACTIONS, World, floats
from .romfs import placements
from .skew import root_joint
from .vector import f32

EXAMPLES = Path(__file__).resolve().parent / 'examples'
RESULTS = EXAMPLES.parents[2] / 'research/kfr-cascade/results'
RUNS = {'air133': 'air133-rock666-tj668.tsv', 'ab1': 'ab1.tsv', 'ct708': 'ct708.tsv', 'ct710': 'ct710.tsv',
        'fs295': 'fs-tt-right295.tsv', 'wj738': 'fs-wj738.tsv'}
OBJECTS = 'WaterfallWorldHomeGround000', 'WaterfallWorldBreakParts006', 'WaterfallWorldBreakParts005'
SHAKE, SQUAT_ROLL = 100, 112


def world():
    result = World()
    for name, matrix in placements('WaterfallWorldHomeStageMap', 5, OBJECTS):
        result.part(name, matrix)
    return result


def replay(terrain, start, action, pads, joint=None):
    """[(x, y, z, vx, vy, vz, front, up, action, relaunch, ground part, wall, ground depth)] on fixed ground."""
    out = (C.c_float * (17 * len(pads)))()
    done = terrain.lib.ground_replay(terrain.ptr, floats(*start), ACTIONS.index(action),
                                     floats(*(x for p in pads for x in p)), len(pads), 1, out, joint and floats(*joint))
    if done < 0:
        raise RuntimeError(f'collision error {-1 - done}')
    return [tuple(out[17 * i:17 * i + 17]) for i in range(done)]


def errors(name, terrain=None):
    """{frame: largest difference in any component of position and velocity}"""
    data = json.loads((EXAMPLES / f'kfr_{name}.json').read_text())
    first, changes = data['frame'], {int(f): c for f, c in data['changes'].items()}
    with (EXAMPLES / f'kfr_{name}.csv').open() as src:
        rows = {int(r['frame']): [f32(float(r[k])) for k in ('x', 'y', 'z', 'vx', 'vy', 'vz')] for r in csv.DictReader(src)}
    with (RESULTS / RUNS[name]).open() as src:
        pads = [(p.control.real, p.control.imag, p.held, changes.get(f, 0))
                for f, p in enumerate(window(src, first + 1, max(rows)), first + 1)]
    # With /absStick on, the game took the stick for neutral on this one frame. The cause is in the input, not the motion.
    for f in data.get('neutral', ()):
        pads[f - first - 1] = (0., 0., *pads[f - first - 1][2:])
    states = replay(terrain or world(), data['start'], data.get('action', 'Roll'), pads,
                    root_joint(data['joint'], data.get('blend', True)) if 'joint' in data else None)
    if len(states) != len(pads):
        raise RuntimeError(f'stopped at F{first + len(states)}')
    return {f: max(abs(a - b) for a, b in zip(m, rows[f])) for f, m in enumerate(states, first + 1) if f in rows}


if __name__ == '__main__':
    for run in RUNS:
        found = errors(run)
        print(f'{run}: {sum(e == 0 for e in found.values())}/{len(found)} frames equal, F{min(found)} to F{max(found)}')
