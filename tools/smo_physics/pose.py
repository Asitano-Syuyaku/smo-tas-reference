"""Binary32 rotations. Coordinates are XYZ, quaternions are XYZW, matrices row-major."""
import math
import struct

from .vector import f32 as f

UP = (0., 1., 0.)


def scale(a, t):
    return tuple(f(x*t) for x in a)


def dot(a, b):
    total = 0.
    for x, y in zip(a, b):
        total = f(total + f(x*y))
    return total


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return f(f(y*w)-f(z*v)), f(f(z*u)-f(x*w)), f(f(x*v)-f(y*u))


def size(v):
    return f(math.sqrt(dot(v, v)))


def unit(a):
    length = size(a)
    if length < .001:
        raise ValueError('degenerate axis')
    return scale(a, f(1/length))


def _acos_tail(z):
    p = f(z*f(_ACOS_P[0]+f(z*f(_ACOS_P[1]+f(z*_ACOS_P[2])))))
    return f(p/f(1+f(z*_ACOS_Q)))


_ACOS_P = tuple(map(f, (1.6666586697e-01, -4.2743422091e-02, -8.6563630030e-03)))
_ACOS_Q = f(-7.0662963390e-01)
_HALF_PI = f(1.5707962513), f(7.5497894159e-08)
_BITS = struct.Struct('<I'), struct.Struct('<f')


def acos(x):
    """The game's acosf (msun). Unlike sinf and cosf it is not always correctly rounded."""
    if abs(x) >= 1:
        return 0. if x > 0 else f(math.pi)
    if abs(x) < .5:
        return f(_HALF_PI[0]-f(x-f(_HALF_PI[1]-f(x*_acos_tail(f(x*x))))))
    z = f(f(1-abs(x))*.5)
    s = f(math.sqrt(z))
    if x < 0:
        return f(2*f(_HALF_PI[0]-f(s+f(f(_acos_tail(z)*s)-_HALF_PI[1]))))
    head, = _BITS[1].unpack(_BITS[0].pack(_BITS[0].unpack(_BITS[1].pack(s))[0] & 0xfffff000))
    return f(2*f(head+f(f(_acos_tail(z)*s)+f(f(z-f(head*head))/f(s+head)))))


def to_quat(m):
    """Recover the largest component first to avoid division by a small number."""
    a, b, c, d, e, g, h, i, j = m
    w = f(f(f(f(a+e)+j)+1)*.25)
    squares = f(w-f(e+j)*.5), f(w-f(a+j)*.5), f(w-f(a+e)*.5), w
    k = max((2, 1, 0, 3), key=squares.__getitem__)
    root = f(math.sqrt(squares[k]))
    factor = f(.25/root)
    terms = ((0, b+d, c+h, i-g), (b+d, 0, g+i, c-h),
             (c+h, g+i, 0, d-b), (i-g, c-h, d-b, 0))
    return tuple(root if k == index else f(factor*f(x)) for index, x in enumerate(terms[k]))


def basis(q):
    x, y, z, w = q

    def diag(a, b):
        return f(f(1-f(2*a*a))-f(2*b*b))

    def pair(a, b, c, d):
        return f(f(2*a*b)+f(2*c*d))

    return (diag(y, z), pair(x, y, -w, z), pair(x, z, w, y),
            pair(x, y, w, z), diag(x, z), pair(y, z, -w, x),
            pair(x, z, -w, y), pair(y, z, w, x), diag(x, y))


def align(up, front):
    """Give up priority over front when making an orthogonal basis."""
    right = unit(cross(up, front))
    up = unit(up)
    forward = cross(right, up)
    return to_quat(tuple(x for row in zip(right, up, forward) for x in row))


def slerp(a, b, t):
    t = f(t)
    d = dot(a, b)
    angle = acos(min(1., abs(d)))
    sine = f(math.sin(angle))
    if sine < 2**-23:
        u = f(1-t)
    else:
        step = f(t*angle)
        inv = f(1/sine)
        u = f(inv*f(math.sin(f(angle-step))))
        t = f(inv*f(math.sin(step)))
    if d < 0:
        t = -t
    return tuple(f(f(u*x)+f(t*y)) for x, y in zip(a, b))


def rotate(q, v):
    """q * (v, 0) * conjugate(q), with rounding after each product and sum."""
    x, y, z, w = q
    a, b, c = (f(h+k) for h, k in zip(scale(v, w), cross(q[:3], v)))
    d = -dot(v, q[:3])
    return (f(f(f(y*c)+f(f(w*a)-f(z*b)))-f(x*d)),
            f(f(f(f(z*a)+f(w*b))-f(x*c))-f(y*d)),
            f(f(f(w*c)+f(f(x*b)-f(y*a)))-f(z*d)))


def atan2(y, x):
    """The game's atan2f (msun), for nonzero x; the same steps as atan2Game in native/math.hpp."""
    high = [f(v) for v in (4.6364760399e-01, 7.8539812565e-01, 9.8279368877e-01, 1.5707962513e+00)]
    low = [f(v) for v in (5.0121582440e-09, 3.7748947079e-08, 3.4473217170e-08, 7.5497894159e-08)]
    a = [f(v) for v in (3.3333328366e-01, -1.9999158382e-01, 1.4253635705e-01, -1.0648017377e-01, 6.1687607318e-02)]
    q, part = abs(f(y/x)), None
    if q < .4375:
        pass
    elif q < .6875:
        part, q = 0, f(f(f(2*q)-1)/f(2+q))
    elif q < 1.1875:
        part, q = 1, f(f(q-1)/f(q+1))
    elif q < 2.4375:
        part, q = 2, f(f(q-1.5)/f(1+f(1.5*q)))
    else:
        part, q = 3, f(-1/q)
    z = f(q*q)
    w = f(z*z)
    even = f(z*f(a[0]+f(w*f(a[2]+f(w*a[4])))))
    odd = f(w*f(a[1]+f(w*a[3])))
    t = f(q*f(even+odd))
    t = f(q-t) if part is None else f(high[part]-f(f(t-low[part])-q))
    if x < 0:
        t = f(f(math.pi)-f(t-f(-8.7422776573e-08)))
    return -t if y < 0 else t


def axis_angle(axis, angle):
    half = f(angle*.5)
    return (*scale(axis, f(math.sin(half))), f(math.cos(half)))


def along(v, up, normal=UP):
    """al::alongVectorNormalH projects before rotating around the common tangent."""
    axis = cross(up, normal)
    squared = dot(axis, axis)
    turn = squared >= f(f(.001)**2)
    n = up if turn else normal
    projection = scale(n, dot(n, v))
    projected = tuple(f(x-y) for x, y in zip(v, projection))
    if not turn:
        return projected
    length = f(math.sqrt(squared))
    return rotate(axis_angle(scale(axis, f(1/length)), atan2(length, dot(up, normal))), projected)


def level(m):
    """Carry the actor's front from actor up to world up."""
    return along(m[2::3], m[1::3])


def horizontal(m):
    x, _, z = level(m)
    return complex(x, z)


# The observation build computes atan2f from a rounded quotient and a
# range-reduced atanf. These constants belong to the readout, not air control.
_ATAN_HI = (0.46364760398864746, 0.7853981256484985, 0.9827936887741089, 1.570796251296997)
_ATAN_LO = (5.01215824399992e-09, 3.774894707930798e-08, 3.447321716976148e-08, 7.549789415861596e-08)


def _atan_positive(x):
    if x < .4375:
        index = None
    elif x < .6875:
        x, index = f(f(2*x-1)/f(2+x)), 0
    elif x < 1.1875:
        x, index = f(f(x-1)/f(x+1)), 1
    elif x < 2.4375:
        x, index = f(f(x-1.5)/f(1+1.5*x)), 2
    else:
        x, index = f(-1/x), 3
    z = f(x*x)
    w = f(z*z)
    odd = f(z*f(0.333333283662796 + w*f(0.14253635704517365 + w*0.06168760731816292)))
    even = f(w*f(-0.19999158382415771 - w*0.106480173766613))
    correction = x*f(odd+even)
    if index is None:
        return f(x-correction)
    return f(_ATAN_HI[index] - f(f(correction-_ATAN_LO[index])-x))


def yaw(q):
    """Reproduce LunaKit's QuatToEuler Y and the mailbox degree conversion."""
    x, y, z, w = q
    sine = f(2*f(w*y+f(x*z)))
    cosine = f(1-2*f(z*z+f(y*y)))
    if cosine:
        rad = _atan_positive(abs(f(sine/cosine)))
        if cosine < 0:
            rad = f(f(math.pi)-f(rad-f(math.pi-f(math.pi))))
    else:
        rad = f(math.pi/2) if sine else 0.
    rad = math.copysign(rad, sine)
    if rad < 0:
        rad = f(rad+math.tau)
    return f(f(rad*180)/math.pi)


def quat_up(q):
    x, y, z, w = q
    return f(f(2*x*y)-f(2*w*z)), f(f(1-f(2*x*x))-f(2*z*z)), f(f(2*x*w)+f(2*y*z))


def update(m, direction, rate=.15):
    """Horizontal specialization of rs::slerpUpFront."""
    # With vertical target up, makeQuatFrontUp also has vertical up.
    front = unit((direction[0], 0., direction[2]))
    goal = align(UP, front)
    current = to_quat(m)
    return align(quat_up(slerp(current, goal, rate)), front)
