"""Replay the tree triple to the cliff, the record approach and the final dives separately.

Nothing measured is fed in after each segment starts: the rolls, the cap throw, running on the leaves, their sway
under Mario and the wind are all computed. The first two runs start at the takeoff at F156, the third at F2.
The three cliff runs were not used to fit the model. The frame on which the leaves start to move (wind) is measured.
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
    return replay(dict(data, **route), pads)


def replay(route, pads, terrain=None):
    out = (C.c_float*(13*len(pads)))()
    w = world() if terrain is None else terrain
    start = route['start']
    done = w.lib.tree_run(w.ptr, floats(*start), ACTIONS.index(route.get('action', 'FJ')), 0, C.c_uint32(route['seed']),
                          route['wind'], floats(*(x for p in pads for x in p)), len(pads), 1, out)
    return [tuple(out[13*i:13*i+6]) for i in range(done)]


RECORDS = EXAMPLES.parents[2] / 'research/tree-triple'


def dive_controls(name):
    """Infer effective world stick direction from lateral Dive acceleration in another run.

    Only for these full-stick forward dives. The forward component of acceleration
    vanishes in the projection on the previous frame's right vector.
    """
    with (RECORDS / f'tt_goal_{name}.csv').open() as src:
        rows = [r for r in csv.DictReader(src) if int(r['f']) > 1050 and r['state'].startswith('Head')]
    controls = {}
    for a, b in zip(rows, rows[1:]):
        if int(b['f']) != int(a['f']) + 1 or float(b['vy']) < -6:
            continue
        angle = math.radians(float(a['ang']))
        dx, dz = (float(b[k]) - float(a[k]) for k in ('vx', 'vz'))
        side = dx * math.cos(angle) - dz * math.sin(angle)
        direction = angle + math.asin(side / .125)
        controls[int(b['f'])] = math.sin(direction), math.cos(direction)
    return controls


def finishes(cross_check=False):
    """Replay from the last stationary HeadSliding frame, with the measured yaw as initial facing.

    Use the search's 257 u horizontal threshold. Compare position through the
    frame before goal capture, which takes over Mario's motion in the log.
    """
    from .inputs import window

    # Same Dive stick. The 1689 input sequence is one frame later than 1686.
    donors = {'1683': ('1683_t3', 0), '1683_t3': ('1683', 0), '1686': ('1689', 1), '1689': ('1686', -1)}
    terrain = world()
    for name, goal, shake in [('1683', 1108, 1088), ('1683_t3', 1108, 1088),
                              ('1686', 1109, 1088), ('1689', 1111, 1087)]:
        stem = RECORDS / f'tt_goal_{name}'
        with stem.with_suffix('.csv').open() as src:
            rows = {int(r['f']): r for r in csv.DictReader(src)}
        first = min(f for f, row in rows.items() if f > 1050 and row['state'].startswith('Head'))
        row = rows[first]
        yaw = math.radians(float(row['ang']))
        c, s = math.cos(yaw), math.sin(yaw)
        start = [float(row[k]) for k in ('x', 'y', 'z', 'vx', 'vy', 'vz')]
        if any(start[3:]):
            raise ValueError(f'{name}: missing stationary Dive start')
        # The leaves are far below the finish. Keep their wind start outside this window.
        route = dict(action='Dive', start=start + [c, 0, s, 0, 1, 0, -s, 0, c, 0, 1, 0, 0, 0], wind=-100, seed=0)
        with stem.with_suffix('.tsv').open() as src:
            pads = [(p.control.real, p.control.imag, p.held, 100 if f in (shake, shake + 15) else 0)
                    for f, p in enumerate(window(src, first + 298, 1113 + 297), first + 1)]
        if cross_check:
            donor, offset = donors[name]
            controls = dive_controls(donor)
            pads = [(*controls.get(f + offset, pad[:2]), *pad[2:])
                    if f < shake else pad for f, pad in enumerate(pads, first + 1)]
        states = replay(route, pads, terrain)
        if len(states) != len(pads):
            raise RuntimeError(f'{name}: replay stopped at F{first + len(states)}')
        predicted = next((f for f, m in enumerate(states, first + 1)
                          if math.hypot(m[0] + 2750, m[2] - 4550) < 257), None)
        errors = [math.dist(m[:3], [float(rows[f][k]) for k in 'xyz'])
                  for f, m in enumerate(states, first + 1) if f < goal and f in rows]
        yield name, first, goal, predicted, max(errors)


def goal_errors():
    """Replay the record from F2 through the last frame before switch contact.

    The TSV supplies stick and jump. Shake and special action requests use the
    route's schedule, as in the native search. No state corrections after F2.
    """
    from .inputs import window

    data = json.loads((EXAMPLES / 'tree_route.json').read_text())
    stem = RECORDS / 'tt_goal_1683'
    changes = dict.fromkeys((19, 35, 52, 68, 88, 108, 126, 142, 377, 398, 420, 438, 574, 597), 100)
    for action, frames in [('CT', (311,)), ('Still', (321, 361, 558)), ('Dive', (322, 362, 559)), ('CapBounce', (348,))]:
        changes.update(dict.fromkeys(frames, ACTIONS.index(action) + 1))
    with stem.with_suffix('.tsv').open() as src:
        pads = [(p.control.real, p.control.imag, p.held, changes.get(f, 0))
                for f, p in enumerate(window(src, 297 + 3, 297 + 616), 3)]
    states = replay(data['runs']['landing375'], pads)
    if len(states) != len(pads):
        raise RuntimeError(f'replay stopped at F{2 + len(states)}')
    with stem.with_suffix('.csv').open() as src:
        for row in csv.DictReader(src):
            f = int(row['f'])
            if 3 <= f <= 616:
                actual = [f32(float(row[key])) for key in ('x', 'y', 'z', 'vx', 'vy', 'vz')]
                model = states[f - 3]
                yield f, math.dist(model[:3], actual[:3]), math.dist(model[3:], actual[3:])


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

    errors = list(goal_errors())
    for col, label in enumerate(('position', 'velocity'), 1):
        misses = [f for f, *e in errors if e[col-1]]
        worst = max(errors, key=lambda row: row[col])
        first = f'F{misses[0]}' if misses else 'none'
        print(f'1683 {label}: exact {len(errors)-len(misses)}/{len(errors)}, first difference {first}, '
              f'max {worst[col]:.9g} at F{worst[0]}')
    for cross_check in (False, True):
        print('Dive controls inferred from a different run:' if cross_check else 'TSV controls:')
        for name, first, goal, predicted, worst in finishes(cross_check):
            print(f'{name} from Dive F{first}: goal {predicted} vs measured {goal}, max pre-goal error {worst:.5f}')
