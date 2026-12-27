"""Upright PlayerActionAirMoveControl model. X+iZ, game yaw from +Z toward +X."""
import cmath
from dataclasses import dataclass, replace
from functools import lru_cache
import math

from . import pose
from .platform_motion import inertia

from .vector import add, dot, f32, length, mul, unit, vec


def heading(v):
    return math.degrees(math.atan2(v.real, v.imag)) % 360


def front(yaw):
    a = math.radians(yaw)
    return vec(math.sin(a), math.cos(a))


def stick_axes(x, y, camera=180.):
    """Signed STAS stick units. Absolute uses camera=180 (up points along -Z)."""
    if not (-32768 <= x <= 32767 and -32768 <= y <= 32767):
        raise ValueError('stick axes outside int16')
    raw = vec(x/32767, -y/32767)
    size = length(raw)
    if size < f32(.1):
        return 0j
    if camera == 180:
        return raw if size <= 1 else unit(raw)
    rotated = raw * cmath.rect(1., math.radians(180-camera))
    return mul(unit(rotated), min(1., size))


@lru_cache(maxsize=4096)
def stick(angle, radius=1., camera=180.):
    """TSV ls(radius; angle), truncated to STAS integers before normalization."""
    if not 0 <= radius <= 1 or not math.isfinite(angle):
        raise ValueError('invalid ls radius or angle')
    theta = math.radians(angle)
    return stick_axes(int(32767*radius*math.cos(theta)),
                      int(32767*radius*math.sin(theta)), camera)


def limit(v, axis, cap):
    # Reassemble even below the cap: cancellation changes the last bit.
    parallel = mul(axis, dot(v, axis))
    other = add(v, -parallel)
    if dot(parallel, parallel) > f32(cap*cap):
        parallel = mul(parallel, f32(cap/length(parallel)))
    return add(parallel, other)


def accelerate(v, axis, side, cap, control):
    """Match the order of the two world-space additions and two axis limits."""
    axis = unit(axis)
    forward = dot(axis, v)
    amount = dot(axis, control)
    accel = .5 if amount*forward >= 0 or abs(forward) < f32(.001) else 1.
    v = add(v, mul(axis, f32(amount*accel)))
    v = add(v, mul(add(control, -mul(axis, amount)), f32(.3)))
    return limit(limit(v, axis, cap), side, cap), axis


def jump_power(stage, speed):
    """speed is the signed component along the projected player front."""
    ratio = max(0., min(1., f32(f32(abs(speed)-3.)/11.)))
    low, high = {'FJ': (17.,19.5), 'SJ': (19.5,21.), 'TJ': (19.5,25.)}[stage]
    return f32(low + f32((high-low)*ratio))


def tangent(v, vy, normal):
    x, y, z = normal
    n = vec(x, z)
    projection = f32(dot(n, v)+f32(y*vy))
    return add(v, -mul(n, projection)), f32(vy-f32(y*projection))


def front_speed(v, vy, ahead, normal=(0., 1., 0.)):
    """Speed along the pose's front direction projected onto the ground."""
    into = pose.dot(normal, ahead)
    h = tuple(f32(x-f32(n*into)) for x, n in zip(ahead, normal))
    if pose.size(h) < .001:
        raise ValueError('cannot project facing onto the ground')
    return pose.dot((v.real, vy, v.imag), pose.unit(h))


def delta(a, b):
    return (b-a+180) % 360-180


def radians_between(a, b):
    return pose.acos(min(1., max(-1., pose.dot(a, b))))


def rotation_sign(value):
    if abs(value) < f32(.001):
        return 0
    return 1 if value > 0 else -1


@dataclass(frozen=True, slots=True)
class Turn:
    yaw: float
    speed: float = 0.
    previous: tuple = ()
    sign: int = 0
    history: tuple = ()
    direction: tuple = ()

    def update(self, control, facing=None):
        """PlayerActionTurnControl for a horizontal input under normal gravity."""
        if facing is None:
            v = front(self.yaw)
            facing = (v.real, 0., v.imag)
        facing = pose.unit(facing)
        if not control:
            return Turn(heading(complex(facing[0], facing[2])),
                        max(0., f32(self.speed-f32(.6))), direction=facing)
        target = pose.unit((control.real, 0., control.imag))
        # The saved stick is normalized a second time. Even a held stick can
        # lose angular speed if its binary32 dot product is just below one.
        prev = pose.unit(self.previous) if self.previous else target
        twist = f32(radians_between(prev, target)*f32(57.295776)) if self.previous else 0.
        twist_sign = rotation_sign(pose.cross(prev, target)[1])
        history = () if twist >= 70 else (*self.history[-4:], twist)
        angle = radians_between(facing, target)
        error = f32(angle*f32(57.295776))
        axis = pose.cross(facing, target)
        sign = rotation_sign(axis[1])
        omega = self.speed
        keep = revolve = False
        if self.sign:
            if twist_sign*self.sign <= 0:
                keep = twist < 1.
                omega = max(0., f32(omega-twist))
            elif sign*twist_sign < 0:
                revolve = sum(history)/5 > 10 or twist > 3
                keep = not revolve
        bound = f32(6*min(1., max(.25, f32(length(control)/f32(.8)))))
        if error >= 135:
            omega = min(25., f32(omega+25.))
        elif error < 1:
            omega = max(0., f32(omega-f32(.6)))
        elif omega >= bound:
            omega = max(0., f32(omega-2.5))
        else:
            omega = min(bound, f32(omega+f32(bound/20)))
        limit = f32(omega*f32(math.pi/180))
        if revolve or (pose.dot(facing, target) < 0 and max(map(abs, axis)) <= .01):
            sign = 1 if twist_sign > 0 else -1
            rotation = pose.axis_angle((0., sign, 0.), limit)
        elif pose.size(axis) >= f32(.001) and angle >= f32(.001):
            fraction = min(1., f32(limit/angle))
            rotation = pose.axis_angle(pose.unit(axis), f32(angle*fraction))
        else:
            rotation = (0., 0., 0., 1.)
        direction = pose.unit(pose.rotate(rotation, facing))
        yaw = heading(complex(direction[0], direction[2]))
        return Turn(yaw, omega, target, self.sign if keep and sign else sign, history, direction)


def wall_hit(v, normal, power=(0., 0., 0.), limit=14.):
    """rs::scaleVelocityInertiaWallHit(0.25, 1, limit), horizontal under normal gravity.

    Only a wall met within 60 degrees of head-on slows Mario down.
    """
    n, d = unit(vec(normal[0], normal[2])), unit(v)
    if not n or not dot(d, n) < -.5:
        return v
    speed = length(v)
    target = min(speed, 1.)
    if target <= f32(speed*.25):
        target = min(limit, f32(speed*.25))
    v = mul(v, f32(target/speed))
    push = dot(vec(power[0], power[2]), d)
    if -push < dot(d, n):
        v = mul(v, f32(push/length(v)))
    return v


@dataclass(frozen=True, slots=True)
class Profile:
    gravity: float
    power: float | None = None
    extend: int = 0
    base: float = 14.
    maximum: float = 30.
    initial: float = 24.


# PlayerConst defaults. A profile describes an already accepted action.
PROFILES = {
    'FJ': Profile(1.5, extend=10),
    'SJ': Profile(1.5, extend=10),
    'TJ': Profile(1., extend=10),
    'CRJ': Profile(1.3, 22., 10),
    'SpinJump': Profile(.4, 20., base=8., maximum=8., initial=8.),
    'CT': Profile(.3, 6., base=7., maximum=7., initial=7.),
    'Fall': Profile(1.5, base=11., initial=30.),
    'CapBounce': Profile(1., 22.),    # off Cappy, out of a dive
    'Vault': Profile(1., 32.),        # off Cappy, out of a roll
    'GroundPoundJump': Profile(1.5, 40.),
    'Dive': Profile(2., 28., initial=20.),
    'Still': Profile(0., 0.),         # start of a ground pound: no motion
}
JUMPS = 'FJ', 'SJ', 'TJ', 'CRJ', 'CapBounce', 'Vault', 'GroundPoundJump'


def dive(v, matrix, control):
    """rs::controlDirectionalVelocity as used by a dive: brake 0.5, side 0.125, speed 2.5 to 20."""
    front, up = matrix[2::3], matrix[1::3]
    side = pose.cross(up, front)
    if pose.size(side) >= .001:
        side = pose.unit(side)
    move, now = (control.real, 0., control.imag), (v.real, 0., v.imag)
    amount = pose.dot(front, move)
    along = pose.dot(front, now)
    rest = tuple(f32(x-f32(a*along)) for x, a in zip(now, front))
    along = min(20., max(2.5, f32(along+f32(amount*(0. if amount >= 0 else .5)))))
    v = tuple(f32(f32(along*a)+x) for a, x in zip(front, rest))
    if control and length(control) >= .001:
        push = f32(pose.dot(side, pose.unit(move))*.125)
        v = tuple(f32(x+f32(a*push)) for x, a in zip(v, side))
    return v


@dataclass(frozen=True, slots=True)
class Air:
    p: complex
    y: float
    v: complex
    vy: float
    axis: complex
    side: complex
    cap: float
    turn: Turn
    action: str
    age: int = 0
    extending: bool = True
    matrix: tuple[float, ...] | None = None

    def tick(self, control, held):
        """One update. The tick on which the button is released is still extended."""
        if self.action == 'Still':
            return replace(self, age=self.age+1)
        profile = PROFILES[self.action]
        if self.action == 'Dive':
            x, lift, z = dive(self.v, self.matrix, control)
            v = vec(x, z)
            vy = f32(lift+max(-35., f32(self.vy-profile.gravity)))
            # Normalized by the caller, then again inside.
            rotation = pose.update(self.matrix, pose.unit((x, 0., z)), .4)
            return replace(self, p=add(self.p, v), y=f32(self.y+vy), v=v, vy=vy, age=self.age+1,
                           matrix=pose.basis(rotation), turn=Turn(pose.yaw(rotation)))
        extend = self.extending and self.age < profile.extend
        vy = self.vy if extend else max(-35., f32(self.vy-f32(profile.gravity)))
        v, axis = accelerate(self.v, self.axis, self.side, self.cap, control)
        matrix = self.matrix
        facing = pose.level(matrix) if matrix is not None else None
        turn = self.turn.update(control, facing)
        if matrix is not None:
            rotation = pose.update(matrix, turn.direction, .1 if self.action == 'CT' else .15)
            matrix = pose.basis(rotation)
            turn = replace(turn, yaw=pose.yaw(rotation))
        return Air(add(self.p,v), f32(self.y+vy), v, vy, axis, self.side, self.cap,
                   turn, self.action, self.age+1, extend and held, matrix)

    def land(self):
        """Horizontal total-speed cap at the end of Jump, after the air update."""
        speed = length(self.v)
        return replace(self, v=mul(self.v, f32(self.cap/speed))) if speed > self.cap else self


def start(action, p, y, v, vy=0., *, facing=None, normal=(0.,1.,0.), ground=0j,
          power=None, matrix=None):
    """Construct the state before the first update from the transition frame."""
    profile = PROFILES[action]
    if abs(math.hypot(*normal)-1) > 1e-5 or normal[1] <= 0:
        raise ValueError('expected a unit, upward ground normal')
    if matrix is not None:
        facing = pose.yaw(pose.to_quat(matrix))
    if facing is None:
        if abs(v) < .001:
            raise ValueError('stationary launches require a facing')
        facing = heading(v)
    # Use the pose itself when known: going through the yaw angle costs a rounding.
    ahead = front(facing) if matrix is None else vec(*matrix[2::6])
    v, vy = vec(v.real, v.imag), f32(vy)
    if action == 'CapBounce' and length(v) >= .001:  # out of a dive: set to 16, not scaled
        v = mul(unit(v), 16.)
    if action in ('Dive', 'Still') and matrix is None:
        matrix = pose.basis(pose.align(pose.UP, (ahead.real, 0., ahead.imag)))
    if action == 'Still':
        return Air(vec(p.real, p.imag), f32(y), 0j, 0., 0j, 0j, 0., Turn(facing), action, 0, False, matrix)
    if action == 'Dive':
        h = mul(unit(v) if length(v) >= .001 else ahead, 20.)  # the front is not normalized again
        return Air(vec(p.real, p.imag), f32(y), h, f32(28.+max(0., vy)), unit(h), 0j, 20., Turn(facing),
                   action, 0, False, matrix)
    if power is None:
        power = profile.power
        if action == 'Fall':
            power = vy
        elif power is None:
            power = jump_power(action, front_speed(v, vy, matrix[2::3] if matrix else (ahead.real, 0., ahead.imag), normal))
    h, _ = tangent(v, vy, normal)
    axis = unit(h) or ahead
    speed = min(profile.initial, length(h))
    boost = inertia(mul(axis,speed), ground) if ground and action not in ('CT','Fall') else 0j
    boost = vec(boost.real, boost.imag)
    cap = max(speed, min(profile.maximum, f32(profile.base+length(boost))))
    return Air(vec(p.real,p.imag), f32(y), add(mul(axis,speed),boost), f32(power),
               axis, unit(-1j*axis), cap, Turn(facing), action, 0, profile.extend > 0, matrix)


def from_first(action, p, y, v, vy, control, held, *, facing=None, cap=None):
    """Resume from airborne tick 1, assuming a normal jump without lateral inertia."""
    if action not in ('FJ','SJ','TJ','CRJ'):
        raise ValueError('first tick recovery requires an ordinary jump')
    v = vec(v.real, v.imag)
    axis = unit(v)
    if abs(v) < 1:
        raise ValueError('low speed requires the pre-launch state')
    for _ in range(6):
        forward = dot(axis,control)
        along = add(v, -mul(add(control, -mul(axis,forward)), f32(.3)))
        axis = unit(along)
    if cap is None:
        cap = max(14., min(24., f32(length(along)-min(0.,forward))))
    if facing is None:
        facing = heading(axis)
    return Air(vec(p.real,p.imag), f32(y), v, f32(vy), axis, unit(-1j*axis),
               f32(cap), replace(Turn(facing).update(control), yaw=facing), action, 1, held)


def follow_jump(state, launch_power, last_landing):
    """Choose a buffered ordinary jump after a countable SJ, for normal gravity."""
    direction = unit(state.v)
    if launch_power < f32(19.5*f32(.99)) or dot(direction, unit(last_landing)) < f32(2**-.5):
        return 'FJ'
    forward = unit(pose.horizontal(state.matrix)) if state.matrix else front(state.turn.yaw)
    projected = mul(forward, dot(forward, state.v))
    if length(projected) < f32(14*f32(.99)) or dot(unit(projected), direction) < f32(2**-.5):
        return 'FJ'
    return 'TJ'
