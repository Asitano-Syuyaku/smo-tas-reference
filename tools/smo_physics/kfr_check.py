"""Replay the Cascade race from a roll at F412 over the Jumpfire, the QT Roll and the slope to the jump off the rock.

Inputs only: the measured state is used at F412 and nowhere after. The run was not used to fit the model.
"""
import csv
import ctypes as C
import json
from pathlib import Path

from .inputs import window
from .native import ACTIONS, World, floats
from .romfs import placements
from .vector import f32

EXAMPLES = Path(__file__).resolve().parent / 'examples'
TSV = EXAMPLES.parents[2] / 'research/kfr-cascade/results/air133-rock666-tj668.tsv'
OBJECTS = 'WaterfallWorldHomeGround000', 'WaterfallWorldBreakParts006', 'WaterfallWorldBreakParts005'
SHAKE, SQUAT_ROLL = 100, 112


def world():
    result = World()
    for name, matrix in placements('WaterfallWorldHomeStageMap', 5, OBJECTS):
        result.part(name, matrix)
    return result


def replay(terrain, start, action, pads):
    """[(x, y, z, vx, vy, vz, front, up, action, relaunch, ground part, wall, ground depth)] on fixed ground."""
    out = (C.c_float * (17 * len(pads)))()
    done = terrain.lib.ground_replay(terrain.ptr, floats(*start), ACTIONS.index(action),
                                     floats(*(x for p in pads for x in p)), len(pads), 1, out)
    if done < 0:
        raise RuntimeError(f'collision error {-1 - done}')
    return [tuple(out[17 * i:17 * i + 17]) for i in range(done)]


def errors(terrain=None):
    """{frame: largest difference in any component of position and velocity}"""
    data = json.loads((EXAMPLES / 'kfr_air133.json').read_text())
    first, changes = data['frame'], {int(f): c for f, c in data['changes'].items()}
    with (EXAMPLES / 'kfr_air133.csv').open() as src:
        rows = {int(r['frame']): [f32(float(r[k])) for k in ('x', 'y', 'z', 'vx', 'vy', 'vz')] for r in csv.DictReader(src)}
    with TSV.open() as src:
        pads = [(p.control.real, p.control.imag, p.held, changes.get(f, 0))
                for f, p in enumerate(window(src, first + 1, max(rows)), first + 1)]
    states = replay(terrain or world(), data['start'], 'Roll', pads)
    if len(states) != len(pads):
        raise RuntimeError(f'stopped at F{first + len(states)}')
    return {f: max(abs(a - b) for a, b in zip(m, rows[f])) for f, m in enumerate(states, first + 1) if f in rows}


if __name__ == '__main__':
    found = errors()
    print(f'{sum(e == 0 for e in found.values())}/{len(found)} frames equal, F{min(found)} to F{max(found)}')
