"""Component-wise single precision operations. X+iZ in horizontal planes."""
import math
import struct

_FLOAT = struct.Struct('f')


def f32(x):
    return _FLOAT.unpack(_FLOAT.pack(x))[0]


def vec(x, z):
    return complex(f32(x), f32(z))


def add(a, b):
    return vec(a.real+b.real, a.imag+b.imag)


def mul(a, k):
    return vec(a.real*k, a.imag*k)


def dot(a, b):
    return f32(f32(a.real*b.real) + f32(a.imag*b.imag))


def length(v):
    return f32(math.sqrt(dot(v, v)))


def unit(v):
    n = length(v)
    return mul(v, f32(1/n)) if n >= .001 else 0j
