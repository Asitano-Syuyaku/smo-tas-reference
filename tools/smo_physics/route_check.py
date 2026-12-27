"""Replay the tree triple to the cliff, the record approach, the wall climb, and whole runs from F2 to the goal.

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
from .romfs import joint_heights, placements
from .vector import f32, vec

EXAMPLES = Path(__file__).resolve().parent / 'examples'


def world(region=None, *, pillars=False):
    """Ground, stem and the three upper leaves. With region = (lo, hi), ready for Batch.export's format."""
    stem = json.loads((EXAMPLES / 'tree_triple.json').read_text())['stem']
    result = World()
    for name, matrix in placements('ClashWorldHomeStageMap', 6, ('ClashWorldHomeGround000',)):
        result.part(name, matrix)
    result.part('ClashWorldHomeTree000/Stem', stem)
    if pillars:
        for name, matrix in placements('ClashWorldHomeStageMap', 6, ('ClashWorldHomeTimer000FixParts000',), True):
            # The pillar has a -90 degree rotation. Preserve the binary32 cosine in its wall normals.
            c = f32(math.cos(f32(math.pi / 2)))
            result.part(name, (c, *matrix[1:10], c, matrix[11]))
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


def replay(route, pads, terrain=None, history=None):
    stride = 13 if history is None else 16
    out = (C.c_float*(stride*len(pads)))()
    w = world() if terrain is None else terrain
    start = route['start']
    done = w.lib.tree_replay(
        w.ptr, floats(*start), ACTIONS.index(route.get('action', 'FJ')), 0, C.c_uint32(route['seed']),
        route['wind'], floats(*(x for p in pads for x in p)), len(pads), 1, out,
        None if history is None else floats(*(x for h in history for x in h)),
        len(history) if history else 0, *getattr(w, 'switch', (0, None, 0, 0)))
    if done < 0:
        raise RuntimeError(f'collision error {-1-done}')
    size = 6 if history is None else stride
    return [tuple(out[i:i+size]) for i in range(0, done*stride, stride)]


RECORDS = EXAMPLES.parents[2] / 'research/tree-triple'
# Frames of the recorded approach on which a roll is boosted (100) or a move begins.
APPROACH = dict.fromkeys((19, 35, 52, 68, 88, 108, 126, 142, 377, 398, 420, 438, 574, 597), 100)
APPROACH |= {f: ACTIONS.index(a) + 1 for f, a in [(311, 'CT'), (321, 'Still'), (322, 'Dive'), (348, 'CapBounce'),
                                                  (361, 'Still'), (362, 'Dive'), (558, 'Still'), (559, 'Dive')]}


def roll_goal(state):
    """RaceManGoal::receiveMsg for a Roll's SquatBody, while the race accepts goals.

    ClashWorldHomeStageMap scenario 6, RaceManGoal obj2771. RaceGoal/InitSensor
    gives Body Y=500 and r=550. PlayerActorHakoniwa/InitSensor gives SquatBody
    Y=40 and r=40. These are hit sensors, distinct from the terrain collider.
    """
    if state[9] != ACTIONS.index('Roll'):
        return None
    goal = (-2750., 7748.56494140625, 4550.)
    sensor = tuple(f32(p + f32(40 * u)) for p, u in zip(state[:3], state[13:16]))
    dx, dy, dz = (f32(a - b) for a, b in zip(sensor, goal))
    if f32(f32(f32(dx*dx) + f32(dy*dy)) + f32(dz*dz)) >= (550 + 40)**2:
        return None

    def distance(x, z):
        return f32(math.sqrt(f32(f32(x*x) + f32(z*z))))

    radius = 250 + 40
    now = distance(dx, dz)
    if now >= radius:
        return None
    # The game subtracts velocity from the current sensor, not the change in pose.
    previous = distance(f32(f32(sensor[0] - state[3]) - goal[0]),
                        f32(f32(sensor[2] - state[5]) - goal[2]))
    return 1. if previous <= radius else f32(f32(radius - now) / f32(previous - now))


def climb(terrain, position, controls):
    """Tree Triple's repeated Wall Jump, starting two frames before the kick.

    Jump on contact, normal gravity. Collision determines the displacement
    at the lip and the contact history, including the frame leaving each wall.
    """
    terrain.reset(position, (1, 0, 0, 0, 1, 0, 0, 0, 1))
    tilt = f32(math.cos(f32(math.pi / 2)))
    normal = -tilt, 0., -1.
    age = None
    held = False
    for pad in controls:
        if pad.held and not held:
            if not normal[2]:
                raise ValueError('Wall Jump without contact')
            direction = normal[2]
            age = 0
        if age is None:
            raise ValueError('expected jump at the start of WallA')
        held = pad.held
        if age < 2:
            # Press against the wall. Normalize again on each of the two frames.
            vz = -direction * 15
            if age == 0:
                vx = f32(tilt * vz)
            vx = f32(f32(vx * f32(1/15)) * 15)
            vy = 0
        else:
            vy = f32((23 if age == 2 else vy) - f32(.95))
            vz = direction * f32(8.6)
            vx = f32(tilt * vz)
        pose = (direction, 0, 0, 0, 1, 0, 0, 0, direction)
        velocity = vx, vy, vz
        position, touch = terrain.collide(position, pose, velocity)
        normal = touch.wall_normal
        yield (*position, *velocity), normal
        age += 1


def wall_run(terrain, position, first, inputs):
    """No measured states or goal frame are used after the initial position."""
    states, history, pads = [], [], []
    # Initial contact already established when WallA starts.
    normal = (-f32(math.cos(f32(math.pi / 2))), 0, -1)
    # In these routes the first Y after the kicks updates CT. ZL and the next
    # Y switch states on the input frame, with the new motion one frame later.
    ct = next(f for f, p in inputs.items() if f > first and p.throw) - 1
    pound = next(f for f, p in inputs.items() if f > ct and p.crouch)
    dive = next(f for f, p in inputs.items() if f > pound and p.throw)
    changes = {f: ACTIONS.index(a) + 1 for f, a in [(ct + 1, 'CT'), (pound + 1, 'Still'), (dive + 1, 'Dive')]}
    jumps = climb(terrain, position, (inputs[f] for f in range(first + 1, ct + 1)))
    for f, pad in inputs.items():
        x, z = pad.control.real, pad.control.imag
        if f <= ct:
            history.append((x, z, normal[0], normal[2]))
            if f > first:
                state, normal = next(jumps)
                states.append(state)
        else:
            pads.append((x, z, pad.held, 100 if pad.right_shake else changes.get(f, 0)))
    # CT faces the stick on its first update. The preceding kick faces -Z.
    start = [*states[-1], -1, 0, 0, 0, 1, 0, 0, 0, -1, 0, 1, 0, 0, 0]
    route = dict(action='Fall', start=start, wind=-100, seed=0)
    tail = replay(route, pads, terrain, history)
    if len(tail) != len(pads):
        raise RuntimeError(f'wall replay stopped at F{ct + len(tail)}')
    predicted = correction = None
    for f, m in enumerate(tail, ct + 1):
        if predicted == f:
            # The capture takes over on the next update, after its displacement.
            states.append((*m[:3], 0., 0., 0.))
            break
        states.append(m[:6])
        correction = roll_goal(m)
        if correction is not None:
            predicted = f + 1
    return states, predicted, correction


def wall_finishes():
    """Compare the switch pillars through goal capture. Keep repeated runs separate."""
    from .inputs import window

    terrain = world(pillars=True)
    for name, goal in [('1681', 1107), ('1681_repeat', 1107), ('1683', 1108), ('1683_t3', 1108),
                       ('1686', 1109), ('1689', 1111)]:
        begin, first = (844, 846) if name == '1689' else (842, 845)
        with (RECORDS / f'tt_goal_{name}.csv').open() as src:
            rows = {int(r['f']): r for r in csv.DictReader(src)}
        position = tuple(float(rows[first][k]) for k in 'xyz')
        with (RECORDS / f"tt_goal_{name.removesuffix('_repeat')}.tsv").open() as src:
            inputs = dict(enumerate(window(src, begin + 298, 1113 + 297), begin + 1))
        states, predicted, correction = wall_run(terrain, position, first, inputs)
        errors = {}
        for f, m in enumerate(states, first + 1):
            if f > goal or f not in rows:
                continue
            actual = [float(rows[f][k]) for k in ('x', 'y', 'z', 'vx', 'vy', 'vz')]
            errors[f] = math.dist(m[:3], actual[:3]), math.dist(m[3:], actual[3:])
        yield name, first, goal, predicted, correction, errors


def course():
    """world(), then the race switch and the pillars it makes appear. The switch moves by itself in replay()."""
    result = world()
    base, = (m for name, m in placements('ClashWorldHomeStageMap', 6, ('HipDropSwitchTimer',)))
    for part in 'HipDropSwitch', 'HipDropSwitch_Body':
        result.part('HipDropSwitch/' + part, base, True, part.endswith('Body'))
    for name, matrix in placements('ClashWorldHomeStageMap', 6, ('ClashWorldHomeTimer000FixParts000',), True):
        c = f32(math.cos(f32(math.pi / 2)))  # as in world()
        result.part(name, (c, *matrix[1:10], c, matrix[11]))
    land, on = (joint_heights('HipDropSwitch', a, 'Move') for a in ('ReactionLand', 'On'))
    result.switch = 3, floats(*land, *on), len(land), len(on)
    return result


def moves(name):
    """{frame: change} from F3 to the first frame on the wall, from the buttons and the records' Cappy contacts."""
    from .inputs import window

    with (RECORDS / f'tt_goal_{name}.tsv').open() as src:
        pads = dict(enumerate(window(src, 297 + 3, 297 + 1113), 3))
    late = name == '1689'  # this run holds each cap throw one frame longer
    first = 846 if late else 845
    act = {a: i + 1 for i, a in enumerate(ACTIONS)}
    # On the switch: the landing turns into a spin (B), a spin jump and its pound (ZL), then the cutscene.
    changes = APPROACH | {623: 101, 624: 102, 625: 103, 627: 104, 628: 105, **dict.fromkeys(range(629, 638), 106),
                          **dict.fromkeys(range(638, 736), 107), 734: 106, 736: 200 + act['GroundPoundJump']}
    # ZL and Y take effect one frame later. The dive then lands on the ledge: turn, squat, roll, Vault.
    pound = next(f for f, p in pads.items() if f > 736 and p.crouch)
    dive = next(f for f, p in pads.items() if f > pound and p.throw)
    changes |= {757: act['CT'], pound + 1: act['Still'], dive + 1: act['Dive']}
    ledge = 785 if late else 784
    for k, change in enumerate((108, 109, 110, 111, act['Vault'])):
        changes[ledge + k] = change
    pound = next(f for f, p in pads.items() if f > ledge + 5 and p.crouch)
    dive = next(f for f, p in pads.items() if f > pound and p.throw)
    changes |= {815 + late: act['CT'], pound + 1: act['Still'], dive + 1: act['Dive'], 825 if late else 824: act['CapBounce']}
    return pads, changes, first


def full_run(name, terrain, climbing):
    """F3 to the goal in one replay up to the wall, from the TSV, the wind seed and moves(). {frame: state}."""
    route = json.loads((EXAMPLES / 'tree_route.json').read_text())['runs']['landing375']
    pads, changes, first = moves(name)
    rows = [(p.control.real, p.control.imag, p.held, changes.get(f, 0)) for f, p in pads.items() if f <= first]
    states = replay(route, rows, terrain, ())
    if len(states) != len(rows):
        raise RuntimeError(f'{name}: replay stopped at F{2 + len(states)}')
    states = {f: m[:6] for f, m in enumerate(states, 3)}
    begin = first - 2 if name == '1689' else first - 3
    tail, goal, correction = wall_run(climbing, states[first][:3], first, {f: p for f, p in pads.items() if f > begin})
    states |= {f: m[:6] for f, m in enumerate(tail, first + 1)}
    return states, goal, correction


def full_runs():
    """(name, predicted goal, correction, {frame: (position error, velocity error)}). Every measured frame counts,
    but for two misread ones in 1681: 1681_repeat and 1683 agree with each other there."""
    terrain, climbing = course(), world(pillars=True)
    for name in '1681', '1681_repeat', '1683', '1683_t3', '1686', '1689':
        states, goal, correction = full_run(name.removesuffix('_repeat'), terrain, climbing)
        with (RECORDS / f'tt_goal_{name}.csv').open() as src:
            rows = {int(r['f']): [f32(float(r[k])) for k in ('x', 'y', 'z', 'vx', 'vy', 'vz')] for r in csv.DictReader(src)}
        errors = {}
        for f, m in sorted(states.items()):
            if f in rows and (name, f) not in {('1681', 425), ('1681', 469)}:
                e = [a - b for a, b in zip(m, rows[f])]
                errors[f] = math.hypot(*e[:3]), math.hypot(*e[3:])
        yield name, goal, correction, errors


def goal_errors():
    """Replay the record from F2 through the last frame before switch contact.

    The TSV supplies stick and jump. Shake and special action requests use the
    route's schedule, as in the native search. No state corrections after F2.
    """
    from .inputs import window

    data = json.loads((EXAMPLES / 'tree_route.json').read_text())
    stem = RECORDS / 'tt_goal_1683'
    with stem.with_suffix('.tsv').open() as src:
        pads = [(p.control.real, p.control.imag, p.held, APPROACH.get(f, 0))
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
    for name, first, goal, predicted, correction, errors in wall_finishes():
        print(f'{name} from F{first}: stop {predicted} vs measured {goal}, correction {correction}')
        for i, label in enumerate(('position', 'velocity')):
            misses = [f for f, e in errors.items() if e[i]]
            where = f'first difference F{misses[0]}' if misses else 'no difference'
            print(f'  {label}: exact {len(errors)-len(misses)}/{len(errors)}, {where}, '
                  f'max {max(e[i] for e in errors.values()):.9g}')
    for name, goal, correction, errors in full_runs():
        misses = [[f for f, e in errors.items() if e[i]] for i in range(2)]
        print(f'{name} from F2 to the goal at F{goal}, correction {correction}: {len(errors)} frames, '
              f'position misses {len(misses[0])}, velocity misses {len(misses[1])} {misses[1][:1]}, '
              f'max {max(e[0] for e in errors.values()):.3g} / {max(e[1] for e in errors.values()):.3g}')
