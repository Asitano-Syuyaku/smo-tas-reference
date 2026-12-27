"""Explicit, deterministic collisions for a segment with rectangular platforms."""
from dataclasses import dataclass, replace
from bisect import bisect_right

from .air import front
from .platform_motion import Top, step
from .vector import add, f32, mul, vec


@dataclass(frozen=True, slots=True)
class Track:
    """One top's timeline with a fixed shape and a sequence of world transforms."""
    name: str
    frames: tuple[int, ...]
    poses: tuple[Top, ...]

    def __post_init__(self):
        if not self.frames or len(self.frames)!=len(self.poses) or any(
                a>=b for a,b in zip(self.frames,self.frames[1:])):
            raise ValueError('platform keys must have strictly increasing frame numbers')
        if not self.name or any(p.scale is None for p in self.poses):
            raise ValueError('platform needs a name and explicit scale')

    def at(self, frame):
        k = bisect_right(self.frames,frame)-1
        if k < 0:
            return None
        a = self.poses[k]
        if k+1 == len(self.frames) or self.frames[k] == frame:
            return a
        b = self.poses[k+1]
        t = (frame-self.frames[k])/(self.frames[k+1]-self.frames[k])
        def mix(x, y):
            return f32(x+(y-x)*t)
        return replace(a, center=complex(mix(a.center.real,b.center.real),mix(a.center.imag,b.center.imag)),
                       height=mix(a.height,b.height), yaw=a.yaw+(b.yaw-a.yaw)*t,
                       scale=tuple(mix(x,y) for x,y in zip(a.scale,b.scale)))

    def motion(self, frame, p):
        before, after = self.at(frame-1), self.at(frame)
        return after.motion(before,p)[0] if before and after else 0j


@dataclass(frozen=True, slots=True)
class Contact:
    support: str | None = None
    landed: bool = False
    edge: bool = False
    ceiling: bool = False


def shift_skew(state, displacement):
    """Air CT root-joint offset D. Apply D once and undo 1/10 on steps 0..9."""
    if state.action != 'CT' or state.age >= 10 or displacement is None:
        return state
    x, dy, z = map(f32, displacement)
    d = complex(x,z)
    p = add(state.p,d) if state.age==0 else state.p
    y = f32(state.y+dy) if state.age==0 else state.y
    return replace(state, p=add(p,-mul(d,f32(.1))), y=f32(y-f32(dy*f32(.1))))


def advance(state, pad, frame, tracks=(), contact=Contact(), ceiling=None, skew=None):
    """Integrate from frame-1 to frame. Preserve velocity on the impact tick."""
    if contact.landed:
        raise ValueError('start a new action after landing')
    if contact.edge:
        # Approximate deep rim slowdown, calibrated on Cascade.
        state = replace(state, v=mul(state.v,.25))
    if contact.ceiling:
        state = replace(state, vy=0., extending=False)
    state = shift_skew(state,skew)
    air = state.tick(pad.control,pad.held)
    ceiling_hit = ceiling is not None and air.y+160 > ceiling and air.vy>0
    if ceiling_hit:
        air = replace(air, y=f32(ceiling-160))
    p, y = state.p, state.y
    if contact.support:
        track = next(t for t in tracks if t.name == contact.support)
        old, new = track.at(frame-1), track.at(frame)
        if old and new:
            p, moved_y = new.transport(old,p,y)
            y = min(y,moved_y)
    if not tracks:
        return air, Contact(ceiling=ceiling_hit)
    # Apply prior support only once, even with several potential landing surfaces.
    dx = air.v
    dy = air.vy if not ceiling_hit else air.y-state.y
    free = vec(p.real+dx.real,p.imag+dx.imag), f32(y+dy)
    best = None
    for track in tracks:
        top = track.at(frame)
        if top is None:
            continue
        end, foot, support, edge = step(None, top, False, p, y, dx, dy, front(air.turn.yaw))
        if not (support or edge or end != free[0] or foot != free[1]):
            continue
        landing = support and dy<0 and foot==top.height and free[1]<foot
        key = (landing, foot>free[1], foot, support, edge, abs(end-free[0]))
        if best is None or key>best[0]:
            hit = Contact(track.name if support else None, landing, edge, ceiling_hit)
            best = key, (vec(end.real,end.imag),f32(foot)), hit
    _, (end,foot), hit = best or (None,free,Contact(ceiling=ceiling_hit))
    return replace(air,p=end,y=foot), hit
