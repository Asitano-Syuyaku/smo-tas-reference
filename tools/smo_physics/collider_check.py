"""Compare the collider with recorded PlayerCollider::collide calls (SMO 1.3.0, yuzu)."""
import ctypes as C
import gzip
from pathlib import Path
import struct

from .native import World, floats
from .romfs import placements

TRACES = Path(__file__).resolve().parents[2] / 'research/kfr-cascade/simulator/trace130'
OBJECTS = 'WaterfallWorldHomeGround000', 'WaterfallWorldBreakParts006'
COLLIDE_IN, COLLIDE_OUT, FIND_IN = 3, 4, 5


def calls(path):
    """(frame, collide input, final quaternion, output) for Mario's own collider."""
    data = gzip.open(path, 'rb').read()
    count, = struct.unpack_from('<I', data, 0x10)
    start = pose = owner = None
    for at in range(0x40, 0x40 + 128*count, 128):
        frame, kind = struct.unpack_from('<IH', data, at)
        body, = struct.unpack_from('<Q', data, at+16)
        words = struct.unpack_from('<26f', data, at+24)
        if kind == COLLIDE_IN:
            start, pose, owner = words, None, body
        elif kind == FIND_IN and start and pose is None:
            pose = words[12:16]
        elif kind == COLLIDE_OUT and start and body == owner:
            # The other collider in the scene is a single sphere of radius 60.
            if pose and start[18] > 70:
                yield frame, start, pose, words
            start = None


def check(path, world):
    """Exact position and ground depth, over the number of calls."""
    exact = total = 0
    for _, start, pose, out in calls(path):
        world.reset(start[3:6], (*start[6:9], *start[10:13], *start[14:17]))
        result = (C.c_float*15)()
        world.lib.body_collide(world.ptr, floats(*start[3:6]), None, floats(*pose),
                               floats(*start[:3]), int(start[18] < 90), result)
        exact += tuple(result[:4]) == (*out[3:6], out[7])
        total += 1
    return exact, total


def results():
    world = World()
    for name, matrix in placements('WaterfallWorldHomeStageMap', 5, OBJECTS):
        world.part(name, matrix)
    for path in sorted(TRACES.glob('*/**/*.trace.bin.gz')):
        yield path.relative_to(TRACES), *check(path, world)


if __name__ == '__main__':
    for name, exact, total in results():
        print(f'{name}: {exact}/{total}')
