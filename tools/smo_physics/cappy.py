"""A straight Cap Throw out of an air Cap Throw into a wall, and the Cap Bounce off it (MASTER 10.2.1, 10.4).

[game code 1.3.0] and [execution log 1.3.0]. Not covered: Cappy sliding along a wall it meets at more
than 30 degrees from head-on, throws with a swing direction, 2P.
"""
import ctypes as C
from .native import floats, library

SPEED = 32., 64.
STATES = 'flies', 'stays', 'slides', 'blocked', 'trample', 'return', 'catch'
ISSUES = None, 'seam', 'floor/ceiling', 'swing', '2P', 'return path', 'collision', 'throw order'


class Throw(tuple):
    """Compatible with (position, state) unpacking. Check unsupported before continuing."""
    def __new__(cls, position, state, unsupported):
        result = super().__new__(cls, (position, state))
        result.unsupported = unsupported
        return result


def triangles(placed):
    """Compatibility handle. The native world already owns the placed KCL."""
    return tuple(placed)


def throw(world, faces, mario, rest, direction, speed=SPEED[1], *, curved=False, two=False):
    """First update of a straight throw. The placed parts are read from world."""
    out = (C.c_float * 3)()
    order = 3 if speed == 64 else 1 if speed == 32 else 0
    status = world.lib.cap_launch(world.ptr, floats(*mario), floats(*rest), floats(*direction),
                                  order, int(curved) | int(two) << 1, out)
    state = STATES[status & 255]
    return Throw(None if state in ('blocked', 'catch') else tuple(out), state, ISSUES[status >> 8])


def contacts(mario, cappy):
    bits = library().cap_contact(floats(*mario), floats(*cappy))
    return tuple(name for i, name in enumerate(('Foot', 'Body', 'Head')) if bits & (1 << i))


def bounces(mario, cappy):
    return bool(contacts(mario, cappy))
