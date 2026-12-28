"""PlayerCollider bindings. The library is built on first use (make, C++17)."""
import ctypes as C
from dataclasses import dataclass
from functools import lru_cache
from pathlib import Path
import subprocess

from .romfs import kcl

HERE = Path(__file__).resolve().parent / 'native'


@lru_cache(maxsize=1)
def library():
    subprocess.run(['make', '-s'], cwd=HERE, check=True)
    lib = C.CDLL(str(HERE / '.build' / 'libsmo.so'))
    lib.world_new.restype = C.c_void_p
    lib.world_free.argtypes = [C.c_void_p]
    lib.body_ground.argtypes = [C.c_void_p, C.c_void_p]
    lib.body_wall_face.argtypes = [C.c_void_p]
    lib.body_size.argtypes = [C.c_void_p, C.c_float]
    return lib


# Order of smo::Action.
ACTIONS = ('FJ', 'SJ', 'TJ', 'CRJ', 'SpinJump', 'CT', 'Fall', 'CapBounce', 'Vault', 'GroundPoundJump', 'Dive', 'Still', 'Run', 'Roll', 'SpinGround', 'CatchBounce', 'WallSlide', 'WallJump', 'CapCatchPop', 'Damage')


def floats(*values):
    return (C.c_float * len(values))(*values)


@dataclass(frozen=True, slots=True)
class Touch:
    """Contacts left by one collide(). Parts are indices, None without contact."""
    ground: int | None = None
    normal: tuple = (0., 1., 0.)
    wall: int | None = None
    wall_normal: tuple = ()
    ceiling: bool = False
    depth: float = -1.
    sweeps: int = 0


class World:
    """Placed meshes and the collider's own previous position, pose and support."""

    def __init__(self):
        self.lib = library()
        self.ptr = C.c_void_p(self.lib.world_new())
        self.meshes = {}
        self.origins = {}
        self.indexed = set()

    def __del__(self):
        if hasattr(self, 'ptr'):
            self.lib.world_free(self.ptr)

    def mesh(self, name):
        if name not in self.meshes:
            data = kcl(name)
            index = self.lib.world_mesh(self.ptr, data, C.c_size_t(len(data)))
            if index < 0:
                raise ValueError(f'unsupported KCL {name}')
            self.meshes[name] = index
        return self.meshes[name]

    def spinthrow(self, mario, direction, up, hand=-1):
        """Cappy around Mario's positions, one a frame from the launch: [(cap, first tail)]. hand: -1 for a swing right."""
        out = (C.c_float * (19*len(mario)))()
        n = self.lib.cap_spiral(self.ptr, floats(*(x for p in mario for x in p)), len(mario),
                                floats(*direction), floats(*up), hand, out)
        return [(tuple(out[19*i:19*i+3]), tuple(out[19*i+3:19*i+6])) for i in range(n)]

    def part(self, name, matrix, active=True, dynamic=False):
        index = self.lib.world_part(self.ptr, self.mesh(name), floats(*matrix), int(dynamic))
        self.lib.part_active(self.ptr, index, int(active))
        self.origins.setdefault(name, []).append(matrix)
        return index

    def index_region(self, name, lo, hi):
        """Prepare a fixed, unrotated mesh for the fast path inside a world-space box."""
        placed = self.origins[name]
        if len(placed) != 1 or [placed[0][i] for i in (0, 1, 2, 4, 5, 6, 8, 9, 10)] != [1, 0, 0, 0, 1, 0, 0, 0, 1]:
            raise ValueError(f'{name}: only a single unrotated placement can be indexed')
        origin = placed[0][3::4]
        self.indexed.add(name)
        for other, mesh in self.meshes.items():
            if other not in self.indexed:
                self.lib.mesh_grid(self.ptr, mesh, None, None)
                self.indexed.add(other)
        return self.lib.mesh_grid(self.ptr, self.meshes[name], floats(*(a-b for a, b in zip(lo, origin))),
                                  floats(*(a-b for a, b in zip(hi, origin))))

    def place(self, index, matrix, active=True):
        """Appear here, without motion from an earlier pose."""
        self.lib.part_place(self.ptr, index, floats(*matrix))
        self.lib.part_active(self.ptr, index, int(active))

    def activate(self, index, active=True):
        self.lib.part_active(self.ptr, index, int(active))

    def move(self, index, matrix):
        self.lib.part_move(self.ptr, index, floats(*matrix))

    def carry(self, index, point):
        """Displacement of a point fixed to the part during this frame's move."""
        out = floats(*point)
        self.lib.part_carry(self.ptr, index, out)
        return tuple(out)

    def reset(self, point, pose, support=None, normal=(0., 1., 0.)):
        self.lib.body_reset(self.ptr, floats(*point), floats(*with_origin(pose)))
        if support is not None:
            self.lib.body_support(self.ptr, support, floats(*normal))

    def collide(self, point, pose, velocity, mini=False):
        out = (C.c_float * 15)()
        self.lib.body_collide(self.ptr, floats(*point), floats(*with_origin(pose)), None,
                              floats(*velocity), int(mini), out)
        ground = None if out[12] < 0 else int(out[12])
        wall = None if out[13] < 0 else int(out[13])
        return tuple(out[:3]), Touch(ground, tuple(out[6:9]), wall, tuple(out[9:12]),
                                     out[5] >= 0, out[3], int(out[14]))

    def on_ground(self, velocity):
        """rs::isOnGround: supported and not moving away from the ground normal."""
        return bool(self.lib.body_ground(self.ptr, floats(*velocity)))

    def keep_frame(self):
        """Append the current placement to the timeline used by run()."""
        self.lib.world_frame(self.ptr)

    def run(self, action, seed, chain, pads, octree=False):
        """pads: (control, held, action beginning on this frame or None)."""
        count = len(pads)
        out = (C.c_float * (12*count))()
        done = self.lib.player_run(
            self.ptr, floats(*seed), ACTIONS.index(action), int(chain),
            floats(*(x for p in pads for x in (p[0].real, p[0].imag, p[1], ACTIONS.index(p[2])+1 if p[2] else 0))),
            count, int(octree), out)
        if done < 0:
            raise ValueError(('', 'left the indexed region', 'too many triangles at once')[-1-done])
        return [tuple(out[12*i:12*i+12]) for i in range(done)]


def with_origin(pose):
    return (*pose[:3], 0., *pose[3:6], 0., *pose[6:9], 0.)
