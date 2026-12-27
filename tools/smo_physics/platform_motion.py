"""Standalone Y-up TAS helpers. X+iZ positions, yaw in radians from +X to +Z."""
from dataclasses import dataclass

from .transform import transforms
from .vector import dot, f32, length, mul, unit, vec


def inertia(v, ground):
    """rs::calcJumpInertia with JumpInertiaRate 0.7. A ground motion below 0.001 has no direction."""
    rate = f32(.7)
    if length(v) >= 3:
        rate = f32(max(0., dot(unit(ground), unit(v))) * rate)
    return mul(ground, rate)


@dataclass(frozen=True)
class Top:
    """World transform of a yaw-rotated moving object. Only `scale` may be non-uniform."""
    center: complex
    height: float
    yaw: float = 0.
    scale: tuple[float, float, float] = (1., 1., 1.)

    def __post_init__(self):
        if len(self.scale)!=3 or min(self.scale)<=0:
            raise ValueError('positive XYZ scales required')
        object.__setattr__(self, 'scale', tuple(map(f32,self.scale)))
        object.__setattr__(self, 'center', vec(self.center.real,self.center.imag))
        object.__setattr__(self, 'height', f32(self.height))

    def matrices(self):
        return transforms(self.center, self.height, self.yaw, self.scale)

    def matrix(self):
        """Row-major 3x4 model matrix."""
        t = self.matrices()[0]
        return (t.x_row.real, 0., t.x_row.imag, t.origin.real, 0., t.y_scale, 0., t.y_offset,
                t.z_row.real, 0., t.z_row.imag, t.origin.imag)

    def motion(self, previous, p):
        """Displacement of a point on the previous plane, carried with the object."""
        if self == previous:
            return 0j, 0.
        now, before = self.matrices()[0], previous.matrices()[1]
        target, y = now.apply(*before.apply(p, previous.height))
        return target-p, y-previous.height


@dataclass(frozen=True)
class Placed:
    """A measured model matrix, row-major 3x4. Held until the next one."""
    values: tuple

    def matrix(self):
        return self.values
