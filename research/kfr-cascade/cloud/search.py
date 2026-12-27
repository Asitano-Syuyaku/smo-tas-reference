"""Offline Cascade cloud TJ screening. Complex numbers represent X + iZ."""
import argparse
import cmath
import csv
import math
import heapq
from pathlib import Path

from spiral import trigger
from platform_motion import Top, inertia, step

HERE = Path(__file__).resolve().parent
CLOUD = complex(10394.47, 3323.40)
TARGETS = (8555.05+1837.87j, 8909.54+2050.61j, 9157.03+1732.41j, 9050.97+1343.50j)


def traces():
    runs = {}
    with (HERE / 'watch.csv').open() as f:
        for r in csv.DictReader(f):
            p = complex(float(r['x']), float(r['z']))
            v = complex(float(r['vx']), float(r['vz']))
            runs.setdefault(r['run'], {})[int(r['frame'])] = (p, float(r['y']), v, float(r['vy']))
    return runs


def stick(angle):
    return cmath.rect(1, -math.radians(angle))


def scale(age, duration):
    # Assumed linear calcNerveRate(step, 1, maxFrame).
    return min(1., max(.2, (age - 1) / (duration - 1)))


def support(p, age, duration, half, margin=0):
    if age < 1:
        return None
    old = scale(age, duration)
    local = (p - CLOUD) * stick(45)
    if max(abs(local.real), abs(local.imag)) > half * old + margin:
        return None
    return (p - CLOUD) * (scale(age + 1, duration) / old - 1)


def flight(p, v, ground, angle, steps):
    axis = v / abs(v)
    h = min(24., abs(v))
    boost = inertia(v, ground)
    cap = max(h, min(30., 14 + abs(boost)))
    u = h + boost / axis
    a = stick(angle) / axis
    for _ in range(steps):
        rate = .5 if u.real * a.real >= 0 else 1.
        x = max(-cap, min(cap, u.real + rate * a.real))
        z = max(-cap, min(cap, u.imag + .3 * a.imag))
        u = complex(x, z)
        p += axis * u
        yield p, axis * u


def miss(p):
    # L-infinity distance to a 45-degree rotated 400 x 400 top.
    return min(max(abs(q.real), abs(q.imag)) - 200
               for q in ((p - center) * stick(45) for center in TARGETS))


def crossing(y, power, gravity, held, floor):
    for n in range(1, 100):
        vy = max(-35., power - gravity * max(0, n - held))
        y += vy
        if vy < 0 and y <= floor:
            return n
    raise ValueError("no descending crossing")


def spin_timing(name, rows, start, path, hold, radius):
    rc = 395 if name.startswith('v') else int(name[1:]) if name[0]=='m' else 417
    angle = int(name[1:]) if name.startswith('p') else 151
    # Do not read measured Mario positions after the stick input branches.
    history = {f: row for f, row in rows.items() if f <= start}
    _, y, _, vy = rows[start]
    for tick, (point, _) in enumerate(path, 1):
        if tick >= hold:
            vy -= 1.5
        y += vy
        history[start+tick] = point, y
    return trigger(history, rc, angle, start+len(path), CLOUD, radius)


def jump_ticks(p, v, original, angle):
    # Recover the fixed axis from a measured first tick with lateral acceleration.
    axis = v/abs(v)
    for _ in range(5):
        forward = v - axis*.3j*(stick(original)/axis).imag
        axis = forward/abs(forward)
    speed = abs(forward)
    u = complex(speed)
    a = stick(angle)/axis
    for _ in range(99):
        rate = .5 if u.real*a.real >= 0 else 1.
        u = complex(max(-speed, min(speed, u.real+rate*a.real)),
                    max(-speed, min(speed, u.imag+.3*a.imag)))
        p += axis*u
        yield p, axis*u


def moving_sj(name, rows, sj, angle, hold, args):
    original = int(name[1:]) if name.startswith('p') else 151
    p, y, v, power = rows[sj]
    p -= v
    y -= power
    n = crossing(y, power, 1.5, hold, 600)
    ticks = list(jump_ticks(p, v, original, angle))
    history = {f: row for f, row in rows.items() if f < sj}
    free_y = y
    for i, (point, _) in enumerate(ticks[:n+3]):
        free_y += power - 1.5*max(0, i+1-hold)
        history[sj+i] = point, free_y
    rc = 395 if name.startswith('v') else int(name[1:]) if name.startswith('m') else 417
    timing = trigger(history, rc, original, sj+n+2, CLOUD, args.radius)
    if timing is None:
        return
    hit, sensor = timing
    previous, supported = None, False
    heading = math.degrees(cmath.phase(v))
    axis = v/abs(v)
    a = stick(angle)/axis
    rebound = None
    for i, (_, vel) in enumerate(ticks):
        f = sj+i
        vy = max(-35., power-1.5*max(0, i+1-hold))
        if rebound is not None:
            rate = .5 if rebound.real*a.real >= 0 else 1.
            rebound = complex(max(-abs(v), min(abs(v), rebound.real+rate*a.real)),
                               rebound.imag+.3*a.imag)
            vel = axis*rebound
        old_y = y
        if f >= hit:
            half = args.half*scale(f-hit-args.lag, args.duration)
            top = Top(CLOUD, 600, half, half, math.pi/4)
            # Approximate yaw acceleration for the leg rays only.
            delta = (-angle-heading+180)%360-180
            facing = stick(-heading-max(-.15*(i+1)*(i+2), min(.15*(i+1)*(i+2), delta)))
            p, y, supported, edge = step(previous, top, supported, p, y, vel, vy, facing)
            if edge:
                # Empirical speed loss on a deep edge, not a confirmed game constant.
                rebound = .25*vel/axis
            previous = top
        else:
            p, y = p+vel, y+vy
        landed = vy < 0 and y == 600 and supported and (old_y + vy < 600)
        yield f, p, y, vel, hit, sensor, landed
        if landed or (vy < 0 and y < 580):
            return


def candidates(runs, args):
    # Retain observed FJ and first SJ tick. Use only measured 1F FJ starts
    # unless the longer reference is explicitly requested.
    for name, rows in runs.items():
        if name.startswith('v') and (name != 'v135' or not args.reference):
            continue
        fj = 11 if name.startswith('v') else 1
        sj = next(f for f, r in rows.items() if f > 440 and r[3] == 21)
        pos, y, velocity, _ = rows[sj]
        for hold in range(1, args.max_sj + 1):
            n = crossing(y - 21, 21, 1.5, hold, 600)
            if not args.free_sj:
                if name not in ('m417', 'p154', 'p157', 'v135'):
                    continue
                # Begin after the observed upward correction and lateral push.
                hold = 3 if fj == 11 else 1
                start = 462
                pos, y, velocity, _ = rows[start]
                n = (468 if fj == 11 else 471) - start
            else:
                start = sj
                n -= 1
            for angle in getattr(args, 'angles', range(30, 271, args.step)):
                if args.free_sj and args.spiral:
                    arc = list(moving_sj(name, rows, sj, angle, hold, args))
                    if not arc or not arc[-1][-1]:
                        continue
                    landing, p, _, v, hit, sensor, _ = arc[-1]
                    n = landing-start
                else:
                    # The first SJ tick is already in the measurement.
                    approach = list(flight(pos, velocity, 0j, angle, n))
                    p, v = approach[-1]
                    hit, sensor = -1, -1
                    if args.spiral:
                        timing = spin_timing(name, rows, start, approach,
                                             hold if args.free_sj else 1, args.radius)
                        if timing is None:
                            continue
                        hit, sensor = timing
                for delay in range(1, args.max_delay + 1):
                    foot = p + delay * v
                    takeoff = start + n + delay
                    ages = (range(1, args.duration + 1) if args.appear is None
                            else [takeoff - args.appear])
                    if args.spiral:
                        ages = [takeoff - hit - args.lag]
                    for age in ages:
                        at_contact = age - delay
                        if args.spiral:
                            # The small top can support the player before visible growth.
                            at_contact = max(1, at_contact)
                            age = max(1, age)
                        if support(p, at_contact, args.duration, args.half, args.margin) is None:
                            continue
                        g = support(foot, age, args.duration, args.half, args.margin)
                        if g is None:
                            continue
                        for tj in range(45, 196, args.step):
                            prefix = getattr(args, 'prefix_only', False)
                            path = list(flight(foot, v, g, tj, 8 if prefix else TJ_FRAMES))
                            blocked = args.collider.hit(foot, path) if args.collider else -2
                            if blocked >= 0 and not args.keep_hits:
                                continue
                            end = path[-1][0]
                            row = (None if prefix else miss(end), fj, hold, name, sj-1, angle,
                                   start+n+delay, start, age, tj, abs(g), abs(inertia(v, g)),
                                   abs(path[0][1]), abs(path[5][1]), end.real, end.imag,
                                   min(abs(pt - (10126+3019j)) for pt, _ in path[:8]),
                                   hit, sensor, blocked, foot.real, foot.imag,
                                   v.real, v.imag, g.real, g.imag)
                            yield row + path[-1] if prefix else row


TJ_FRAMES = crossing(600, 25, 1, 10, 1000)
HEADER = 'miss fj_B sj_B seed sj_input sj_angle tj_input turn_from age tj_angle ground inertia speed1 speed6 x z stump_distance hit_F sensor wall_tick foot_x foot_z launch_vx launch_vz ground_x ground_z'.split()


def rank(row):
    # Prefer the shortest holds among geometrically reachable candidates.
    gap, fj, sj = row[:3]
    return (gap > 0, fj + sj, fj, gap, -row[13])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--duration', type=int, required=True)
    parser.add_argument('--half', type=float, required=True)
    timing = parser.add_mutually_exclusive_group(required=True)
    timing.add_argument('--spiral', action='store_true')
    parser.add_argument('--radius', type=float, default=220)
    parser.add_argument('--lag', type=int)
    parser.add_argument('--margin', type=float, default=0.)
    parser.add_argument('--mesh', type=Path)
    parser.add_argument('--keep-hits', action='store_true')
    timing.add_argument('--appear', type=int)
    timing.add_argument('--phase-sweep', action='store_true')
    parser.add_argument('--max-delay', type=int, choices=(1, 2, 3), default=1)
    parser.add_argument('--step', type=int, default=5)
    parser.add_argument('--max-sj', type=int, choices=range(1, 11), default=1)
    parser.add_argument('--free-sj', action='store_true')
    parser.add_argument('--reference', action='store_true')
    parser.add_argument('--min-stump', type=float, default=0.)
    parser.add_argument('--top', type=int, default=0)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    if args.lag is None:
        args.lag = 2 if args.free_sj else 5
    if args.radius <= 0 or args.lag < 0 or args.margin < 0:
        parser.error('invalid contact parameters')
    args.collider = None
    if args.mesh:
        from contact import Stump
        args.collider = Stump(args.mesh)
    if args.min_stump < 0 or args.top < 0:
        parser.error('min-stump and top must be nonnegative')
    if args.duration < 2 or args.half <= 0 or args.step < 1:
        parser.error('duration >= 2, half > 0, step >= 1')
    if args.max_sj != 1 and not args.free_sj:
        parser.error('--max-sj > 1 requires --free-sj')
    grid = (r for r in candidates(traces(), args) if r[16] >= args.min_stump)
    rows = heapq.nsmallest(args.top, grid, key=rank) if args.top else sorted(grid, key=rank)
    with args.out.open('w', newline='') as f:
        out = csv.writer(f)
        out.writerow(HEADER)
        for row in rows:
            out.writerow([round(x, 4) if isinstance(x, float) else x for x in row])
    print(f'{len(rows)} retained, {sum(r[0] <= 0 for r in rows)} projected inside')


if __name__ == '__main__':
    main()
