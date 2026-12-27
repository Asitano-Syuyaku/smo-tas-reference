"""Batches of input programs from given starts. CPU here, or the same code on a CUDA GPU."""
import ctypes as C
import struct

import numpy as np

from .air import stick
from .native import ACTIONS, floats
from .replay import track
from .scene import Terrain

NEUTRAL = 0xffff
INPUT = np.dtype([('frames', '<u2'), ('angle', '<u2'), ('jump', 'u1'), ('change', 'u1'), ('pad', 'u1', 2)])
PROGRAM = np.dtype([('seed', '<u4'), ('inputs', INPUT, 12)])
OUTCOME = np.dtype([('p', '<f4', 3), ('v', '<f4', 3), ('cap', '<f4'), ('frames', '<u2'), ('launch', '<u2'),
                    ('landed', 'u1'), ('action', 'u1'), ('status', 'u1'), ('wall', 'u1')])


class Batch:
    """Seeds sharing one timeline of moving parts. Angles are multiples of `step` degrees.

    Every seed starts at its own `frame`; the timeline covers all of them up to `end`.
    status in the results: 0 decided, 1 left `region`, 2 too many triangles at once.
    """

    def __init__(self, configs, end, region, step=1.):
        first = min(c['frame'] for c in configs)
        shared = configs[0]
        if any((c.get('platforms'), c.get('terrain')) != (shared.get('platforms'), shared.get('terrain'))
               or c.get('support') or c.get('events') for c in configs):
            raise ValueError('seeds must share platforms and terrain, without support or events')
        self.terrain = Terrain(tuple(map(track, shared.get('platforms', ()))), **shared['terrain'])
        self.world = self.terrain.world
        for name in shared['terrain']['objects']:
            self.world.index_region(name, *region)
        self.terrain.step(first)
        for frame in range(first+1, end+1):
            self.terrain.step(frame)
            self.world.keep_frame()
        self.step = step
        table = [stick(k*step) for k in range(round(360/step))]
        self.sticks = floats(*(x for c in table for x in (c.real, c.imag)))
        self.seeds = floats(*(x for c in configs for x in (
            *c['initial']['position'], *c['initial']['velocity'], *c['pose'],
            *c.get('normal', c['pose'][1::3]), *c.get('last_landing', (0., 0.)))))
        self.actions = (C.c_int*len(configs))(*(ACTIONS.index(c['action']) for c in configs))
        self.offsets = (C.c_int*len(configs))(*(c['frame']-first for c in configs))
        if (self.world.lib.sizes(0), self.world.lib.sizes(1)) != (PROGRAM.itemsize, OUTCOME.itemsize):
            raise RuntimeError('record layout changed')

    def angle(self, degrees):
        return NEUTRAL if degrees is None else round(degrees/self.step) % round(360/self.step)

    @staticmethod
    def change(action):
        """Value of an input's `change`: this action begins on its first frame."""
        return ACTIONS.index(action)+1

    def run(self, programs, threads=1, octree=False):
        programs = np.ascontiguousarray(programs, PROGRAM)
        out = np.zeros(len(programs), OUTCOME)
        self.world.lib.batch_run(self.world.ptr, self.seeds, self.actions, self.offsets, len(self.actions),
                                 self.sticks, programs.ctypes.data_as(C.c_void_p), C.c_long(len(programs)),
                                 int(octree), threads, out.ctypes.data_as(C.c_void_p))
        return out

    def export(self, path):
        """Scene file for native/cuda.cu. Contains game geometry: do not publish."""
        if self.world.lib.batch_export(self.world.ptr, str(path).encode(), self.seeds, self.actions, self.offsets,
                                       len(self.actions), self.sticks, len(self.sticks)//2):
            raise OSError(f'cannot write {path}')


def write_programs(path, programs):
    programs = np.ascontiguousarray(programs, PROGRAM)
    with open(path, 'wb') as out:
        out.write(struct.pack('<QI', len(programs), PROGRAM.itemsize))
        out.write(programs.tobytes())


def read_outcomes(path):
    return np.fromfile(path, OUTCOME)
