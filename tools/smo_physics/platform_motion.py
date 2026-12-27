"""Standalone Y-up TAS helpers. X+iZ positions, yaw in radians from +X to +Z."""
import cmath
import math
from dataclasses import dataclass

from .transform import transforms
from .vector import add, f32, vec


def inertia(v, ground):
    rate = .7
    if abs(v) >= 3 and ground:
        rate *= max(0, (ground / v).real / abs(ground / v))
    return ground * rate


@dataclass(frozen=True)
class Top:
    center: complex
    height: float
    half_x: float
    half_z: float
    yaw: float = 0.
    # When supplied, half extents are model-space, before applying this scale.
    scale: tuple[float, float, float] | None = None
    sides: bool = False
    diagonal: tuple[float, float] | None = None

    def __post_init__(self):
        if self.diagonal is not None:
            nx, nz = self.diagonal
            if (abs(math.hypot(nx, nz)-1) > 1e-4 or not nx*nz
                    or abs(nx*self.half_x + nz*self.half_z) > 1e-4*max(self.half_x, self.half_z)):
                raise ValueError('diagonal normal must be perpendicular to the shared edge')
        if min(self.half_x, self.half_z) <= 0:
            raise ValueError('positive half extents required')
        if self.scale is not None and (len(self.scale)!=3 or min(self.scale)<=0):
            raise ValueError('positive XYZ scales required')
        if self.scale is not None:
            object.__setattr__(self, 'scale', tuple(map(f32,self.scale)))
            object.__setattr__(self, 'center', vec(self.center.real,self.center.imag))
            object.__setattr__(self, 'height', f32(self.height))

    def matrices(self):
        return transforms(self.center, self.height, self.yaw, self.scale or (1.,1.,1.))

    def transport(self, previous, p, y):
        if self == previous:
            return p, y
        if self.scale is None and previous.scale is None:
            q = previous.local(p)
            q = complex(q.real*self.half_x/previous.half_x, q.imag*self.half_z/previous.half_z)
            return self.center + q*cmath.rect(1,self.yaw), y+self.height-previous.height
        old_inv = previous.matrices()[1]
        now = self.matrices()[0]
        return now.apply(*old_inv.apply(p,y))

    def local(self, p):
        return (p-self.center)*cmath.rect(1, -self.yaw)

    def motion(self, previous, p):
        """Transform a point on the previous plane through normalized local space."""
        target, y = self.transport(previous, p, previous.height)
        return target-p, y-previous.height

    def outside(self, p):
        q = self.local(p)
        sx, _, sz = self.scale or (1.,1.,1.)
        hx, hz = self.half_x*sx, self.half_z*sz
        x = max(-hx, min(hx, q.real))
        z = max(-hz, min(hz, q.imag))
        return (q-complex(x,z))*cmath.rect(1, self.yaw)

    def supports(self, p, facing):
        if abs(self.outside(p)) <= 14.5:
            return True
        return any(not self.outside(p + facing*offset)
                   for offset in (30, -15+25.98j, -15-25.98j))


def step(previous, top, supported, p, y, v, vy, facing):
    """Approximate one ordinary Mario tick against a single horizontal top.

    Returns position, support and deep edge contact for next tick. Velocity is owned by the caller.
    Edge response is a single lower sphere approximation, no side wall solver.
    """
    if supported and previous is not None:
        p, moved_y = top.transport(previous, p, y)
        y = min(y, moved_y)
    end, foot = add(p,v), f32(y+vy)
    origin = top.height-20 <= y <= top.height and top.supports(p, facing)
    # At the start of the sweep the leg rays begin 40 above the feet.
    # A rising player can already straddle the plane before the final tick.
    if (vy > 0 and top.height-40 <= y and foot < top.height-20
            and top.supports(p, facing) and top.supports(end, facing)):
        # For an overlap deeper than a 30-unit sweep even at the sphere
        # centre line, retain the horizontal part of the edge reaction.
        edge = top.outside(p)
        h = y+65-top.height
        if h < 30 and abs(edge) > 14.5:
            depth = max(0., 55/math.hypot(h, abs(edge))-1)
            if depth:
                return end+edge*depth, top.height, True, True
        return end, top.height, True, False
    if vy > 0 and foot < top.height-20:
        edge = top.outside(end)
        d = abs(edge)
        h = foot+65-top.height
        if d and 0 < h < 55 and math.hypot(h,d) < 55:
            return end + edge*(math.sqrt(55**2-h*h)/d-1), foot, False, True
    if foot <= top.height and max(foot, y) >= top.height-20:
        edge = top.outside(p)
        d = abs(edge)
        h = y+65-top.height
        if (vy > 0 and not top.supports(p, facing) and 14.5 < d < 55
                and 0 < h < 55 and math.hypot(h,d) < 55):
            normal = edge/d
            end -= normal*min(0., (v/normal).real)
        elif top.supports(end, facing):
            return end, top.height, True, False
    return end, foot, origin, False
