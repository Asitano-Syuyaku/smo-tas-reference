"""Replay the tree triple up to the landing on the cliff from inputs and the wind seed alone.

Nothing measured is fed in after the start: the rolls, the cap throw, running on the leaves, their sway
under Mario and the wind are all computed. The first two runs start at the takeoff at F156, the third at F2.
None was used to fit the model. The frame on which the leaves start to move (wind) is measured.
"""
import csv
import ctypes as C
import json
import math
from pathlib import Path

from .air import stick
from .native import ACTIONS, World, floats
from .romfs import placements
from .vector import f32

EXAMPLES = Path(__file__).resolve().parent / 'examples'


def world(region=None):
    """Ground, stem and the three upper leaves. With region = (lo, hi), ready for Batch.export's format."""
    stem = json.loads((EXAMPLES / 'tree_triple.json').read_text())['stem']
    result = World()
    for name, matrix in placements('ClashWorldHomeStageMap', 6, ('ClashWorldHomeGround000',)):
        result.part(name, matrix)
    result.part('ClashWorldHomeTree000/Stem', stem)
    for _ in range(3):  # placed by the wind
        result.part('ClashWorldHomeLeaf000/Leaf', stem, True, True)
    if region:
        result.index_region('ClashWorldHomeGround000', *region)
    return result


def run(data, name):
    """[(x, y, z, vx, vy, vz)] for each frame after the start."""
    pads = []
    route = data['runs'][name]
    for count, degrees, jump, change in route['inputs']:
        control = stick(degrees)
        pads += [(control.real, control.imag, jump, change)]*count
    out = (C.c_float*(13*len(pads)))()
    w = world()
    start = route.get('start', data['start'])
    done = w.lib.tree_run(w.ptr, floats(*start), ACTIONS.index(route.get('action', 'FJ')), 0, C.c_uint32(route['seed']),
                          route.get('wind', data['wind']), floats(*(x for p in pads for x in p)), len(pads), 1, out)
    return [tuple(out[13*i:13*i+6]) for i in range(done)]


def results():
    data = json.loads((EXAMPLES / 'tree_route.json').read_text())
    with (EXAMPLES / 'tree_route.csv').open() as source:
        rows = list(csv.DictReader(source))
    for name in data['runs']:
        frames, first = run(data, name), data['runs'][name].get('frame', data['frame'])
        errors = []
        for row in rows:
            if row['run'] == name:
                k = int(row['frame'])-first-1
                errors.append(math.dist(frames[k][:3], [f32(float(row[c])) for c in 'xyz']))
        yield name, first+len(frames), len(errors), max(errors)


if __name__ == '__main__':
    for name, last, count, worst in results():
        print(f'{name}: landed F{last}, {count} frames compared, largest position error {worst:.4f}')
