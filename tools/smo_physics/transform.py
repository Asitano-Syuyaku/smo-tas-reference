"""Upright affine platform transforms with explicit float32 rounding."""
from dataclasses import dataclass
from functools import lru_cache
import math

from .vector import add, dot, f32, vec


@dataclass(frozen=True, slots=True)
class Transform:
    x_row: complex
    z_row: complex
    origin: complex
    y_scale: float
    y_offset: float

    def apply(self, p, y):
        return add(self.origin, vec(dot(self.x_row,p), dot(self.z_row,p))), f32(
            self.y_offset + f32(self.y_scale*y))

    def inverse(self):
        a, b = self.x_row.real, self.x_row.imag
        c, d = self.z_row.real, self.z_row.imag
        h = self.y_scale
        determinant = f32(f32(f32(a*h)*d) - f32(f32(c*h)*b))
        inv = f32(1/determinant)
        ia, ib, ic, id_ = (f32(f32(k*h)*inv) for k in (d,-b,-c,a))
        iy = f32(f32(f32(a*d)-f32(c*b))*inv)
        x, z = complex(ia,ib), complex(ic,id_)
        return Transform(x, z, -vec(dot(x,self.origin), dot(z,self.origin)),
                         iy, -f32(iy*self.y_offset))


@lru_cache(maxsize=512)
def transforms(center, height, yaw, scale):
    """yaw in radians from +X toward +Z. Scale is the model transform, not size."""
    half = f32(yaw*.5)
    q, w = f32(math.sin(half)), f32(math.cos(half))
    c, s = f32(1-f32(2*q*q)), f32(2*q*w)
    sx, sy, sz = map(f32, scale)
    pose = Transform(vec(c*sx,-s*sz), vec(s*sx,c*sz),
                     vec(center.real,center.imag), sy, f32(height))
    return pose, pose.inverse()
