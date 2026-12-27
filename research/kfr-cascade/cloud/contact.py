"""Static collider for a TJ from the cloud. Requires a local KFRKCL1 cache."""
import ctypes as c
from pathlib import Path


class Stump:
    def __init__(self, mesh):
        lib = c.CDLL(str(Path(__file__).resolve().parent / '.build/contact.so'))
        lib.open_course.argtypes = [c.c_char_p]
        lib.open_course.restype = c.c_void_p
        lib.close_course.argtypes = [c.c_void_p]
        lib.close_course.restype = None
        lib.stump_hit.argtypes = [c.c_void_p, c.POINTER(c.c_double)]
        lib.stump_hit.restype = c.c_int
        self.lib = lib
        self.mesh = lib.open_course(bytes(Path(mesh)))
        if not self.mesh:
            raise ValueError(f'cannot read KFRKCL1 cache: {mesh}')

    def __del__(self):
        if getattr(self, 'mesh', None):
            self.lib.close_course(self.mesh)

    def hit(self, foot, path):
        points = [foot] + [p for p, _ in path[:8]]
        if len(points) != 9:
            raise ValueError('need eight TJ ticks')
        xz = (c.c_double * 18)(*(v for p in points for v in (p.real, p.imag)))
        return self.lib.stump_hit(self.mesh, xz)
