"""Sweep a normal, upright or tilted player over rectangular platform tops."""
from dataclasses import dataclass
import math

from .pose import basis, dot, scale, size, slerp, to_quat, unit
from .vector import dot as dot_xz, f32 as f

ZERO = (0., 0., 0.)
LEGS = ((0., 40., 30.), (f(15*math.sqrt(3)), 40., -15.), (-f(15*math.sqrt(3)), 40., -15.))


def xyz(p, y):
    return p.real, y, p.imag


def split(point):
    return complex(point[0], point[2]), point[1]


def plus(a, b):
    return tuple(f(x+y) for x, y in zip(a, b))


def minus(a, b):
    return tuple(f(x-y) for x, y in zip(a, b))


def transform(matrix, point):
    return xyz(*matrix.apply(*split(point)))


def direction(matrix, v):
    p, y = split(v)
    return dot_xz(matrix.x_row, p), f(y*matrix.y_scale), dot_xz(matrix.z_row, p)


def leg_push(top, origin, matrix):
    """Return maximum Y correction. A depth of exactly 20 supports with zero push."""
    inverse = top.matrices()[1]
    up = matrix[1::3]
    ray = scale(up, -60.)
    dx, dy, dz = direction(inverse, ray)
    best = None
    for leg in LEGS:
        start = plus(origin, tuple(dot(matrix[k:k+3], leg) for k in (0, 3, 6)))
        x, y, z = transform(inverse, start)
        if not 0 < y <= -dy:
            continue
        rate = f(y/-dy)
        if abs(f(x+f(rate*dx))) > top.half_x+.01 or abs(f(z+f(rate*dz))) > top.half_z+.01:
            continue
        depth = f(f(1-rate)*size(ray))
        if depth >= 20:
            best = max(best or 0., f((depth-20)*up[1]))
    return best


def motion_samples(top, previous, center):
    """Sample the sphere in platform-local space as the platform moves past it."""
    now, inverse = top.matrices()
    here = transform(inverse, center)
    if previous and previous != top:
        offset = minus(transform(previous.matrices()[1], center), here)
        length = size(offset)
        if length > .001:
            step = f(min(35., .99*55/top.scale[0])/length)
            t = 0.
            for _ in range(1024):
                if t >= 1:
                    break
                remaining = scale(offset, f(1-t))
                yield plus(here, remaining), direction(now, remaining)
                t = f(t+step)
            else:
                raise ValueError('platform moved too far for one frame')
    yield here, ZERO


def sphere_hits(top, local):
    """Contact point, penetration along the face normal and face axis.

    The top is split along the local (-x,-z)..(+x,+z) diagonal. At an
    exterior corner both triangles can contribute to the horizontal push.
    """
    x, y, z = local
    if y < 0:
        return
    hx, hz = top.half_x, top.half_z
    sx, sy, sz = top.scale
    radius = f(55*f(1/sx))
    # Scale offsets into X units for non-uniformly scaled platforms.
    q = (max(-hx, min(hx, x)), 0., max(-hz, min(hz, z)))
    distances = (abs(x-q[0]), f(y*sy/sx), f(abs(z-q[2])*sz/sx))
    axis = max(range(3), key=distances.__getitem__)
    if axis != 1 and not top.sides:
        return
    rr = f(radius*radius)
    if dot(distances, distances) >= rr:
        return
    lateral = distances[:axis]+distances[axis+1:]
    depth = f(f(f(math.sqrt(max(0., f(rr-dot(lateral, lateral)))))-distances[axis])*sx)
    normal = tuple(math.copysign(1., u) if i == axis else 0. for i, u in enumerate(local))
    yield q, depth, normal
    if axis == 1 and top.diagonal and (x != q[0] or z != q[2]):
        # The second triangle's closest point is on the shared diagonal.
        t = (x*hx*sx*sx+z*hz*sz*sz)/((hx*sx)**2+(hz*sz)**2)
        t = min(1., max(-1., t))
        corner = (f(hx*t), 0., f(hz*t))
        delta = (f(x-corner[0]), f((z-corner[2])*sz/sx))
        if abs(t) == 1:
            # At a vertex, resolve the two prism edge distances using the
            # supplied (rounded) normal. Renormalizing it changes the depth.
            nx, nz = top.diagonal
            dx, _, dz = distances
            side = max(dx, dz)
            a, b = (abs(nx), abs(nz)) if dx > dz else (abs(nz), abs(nx))
            along = abs(z)-hz if dx > dz else abs(x)-hx
            e = dot((a, -b), (side, along))
            v = f(f(f(e*-b)-along)/f(f(b*b)-1))
            u = f(e+f(b*v))
            delta = f(a*u), f(v-f(b*u))
        r2 = f(rr-dot(delta, delta))
        if corner != q and 0 < dot(delta, delta)*.5 <= distances[1]**2 < r2:
            yield corner, f(f(f(math.sqrt(r2))-distances[1])*sx), normal


@dataclass(frozen=True, slots=True)
class Hit:
    push: tuple = ZERO
    floor: bool = False
    wall: bool = False


def contact(top, previous, point, matrix):
    """One sweep sample. Collect arrow and sphere reactions component by component."""
    if point[1] > top.height+60 or point[1] < top.height-160:
        return Hit()
    lift = leg_push(top, point, matrix)
    floor = lift is not None
    lo = ZERO
    hi = (0., lift or 0., 0.)
    wall = False
    world = top.matrices()[0]
    for height in (65., 105.):
        sphere = plus(point, scale(matrix[1::3], height))
        if sphere[1] > top.height+55 or sphere[1] < top.height:
            continue
        for local, movement in motion_samples(top, previous, sphere):
            for hit, depth, normal in sphere_hits(top, local):
                face = unit(direction(world, normal))
                delta = minus(transform(world, local), transform(world, hit))
                if normal[1] and height == 65 and (floor or math.hypot(delta[0], delta[2]) < 14.5):
                    floor = True
                    force = (0., depth, 0.)
                elif normal[1] and floor:
                    continue
                else:
                    if size(delta) < .001:
                        continue
                    axis = unit(delta)
                    force = scale(axis, dot(scale(face, depth), axis))
                    force = force[0], 0., force[2]
                    wall |= not normal[1]
                reaction = scale(face, dot(movement, face))
                if dot(reaction, force) < 0 and size(force) > .001:
                    axis = unit(force)
                    force = scale(axis, max(0., size(force)+dot(axis, reaction)))
                    reaction = ZERO
                lo = tuple(map(min, lo, force, reaction))
                hi = tuple(map(max, hi, force, reaction))
    return Hit(plus(lo, hi), floor, wall)


def sweep(top, previous, origin, velocity, start, end, *, carry=False, skip_start=False):
    """Repeat from the point before correction, including the push in the next sweep."""
    target = plus(origin, velocity)
    floor = wall = False
    old_direction = ZERO
    for _ in range(101):
        move = minus(target, origin)
        distance = size(move)
        stride = 29.7 if carry else 30.
        step = f(stride/distance) if distance > stride else 1.
        t = step if skip_start else 0.
        while True:
            point = target if t == 1 else plus(origin, scale(move, t))
            matrix = end if t == 1 else start if t == 0 else basis(slerp(to_quat(start), to_quat(end), t))
            hit = contact(top, previous, point, matrix)
            floor |= hit.floor
            wall |= hit.wall
            corrected = plus(point, hit.push)
            if t == 1:
                return corrected, floor, wall
            if hit.floor or hit.wall or hit.push != ZERO:
                break
            t = min(1., f(t+step))
        remaining = scale(move, f(1-t))
        length = size(hit.push)
        axis = ZERO
        if length:
            axis = scale(hit.push, f(1/length))
            remaining = minus(remaining, scale(axis, min(length, dot(remaining, axis))))
        if dot(velocity, remaining) < -.001 or (
                size(remaining) < .001 and dot(axis, old_direction) < 0):
            return corrected, floor, wall
        origin, target = point, plus(corrected, remaining)
        start, old_direction, skip_start = matrix, axis, True
    raise ValueError('platform contact did not converge')


def collide(top, previous, point, velocity, start, end, transport=ZERO):
    """Resolve prior support motion before sweeping this frame's requested movement."""
    moved = size(transport) >= .001
    floor = wall = False
    if moved:
        point, floor, wall = sweep(top, previous, point, transport, start, end, carry=True)
    point, ground, side = sweep(top, previous, point, velocity, end if moved else start, end, skip_start=moved)
    return point, floor or ground, wall or side
