"""Replay controller input against the original octree."""
import ctypes as C
from functools import lru_cache

from .native import ACTIONS, floats
from .skew import animation_joint

REASONS = ('ok', 'unknown gesture', 'unsupported player motion', 'unverified JointRoot', 'launch',
           'edge or seam', 'floor/ceiling', 'cap return or catch', 'ground transition', 'spin',
           'vault', 'wall', 'outside', 'full', 'throw order', 'directional swing curve',
           'dive landing on edge or slope', 'wall slide release', 'cap catch pop exit',
           'damage recovery or control', 'ground pound landing', 'ceiling transition',
           'steep slope', 'unsupported input', 'roll exit', 'possible ledge grab')


@lru_cache(maxsize=1)
def joint_table():
    # Keep the packed Joint layout. A cosine below -1 marks unverified Skew.
    samples = []
    for i in range(64):
        joint, verified = animation_joint('Jump3', i)
        if joint[0] < .5 and not verified:
            joint = (-2, 0, 0, 0)
        samples.extend(joint)
    return tuple(samples)


def control(p):
    return p.control.real, p.control.imag, p.raw.real, p.raw.imag, p.buttons, p.gesture


def simulate(terrain, start, action, pads, config=(-1, 0, 0, -1, 0, 0, 0, 0, -1, 0), data=(0, 0, 0), goal=None, *, detail=False):
    if (len(start) != 20 or len(config) != 10 or len(data) != 3+config[4]+config[5]
            or not -1 <= config[0] <= 3 or (config[3] >= 0 and min(config[4:6]) <= 0)):
        raise ValueError('invalid start or actor data')
    pads = list(pads)
    joints = joint_table()
    out = (C.c_float * (14*len(pads)))()
    extra = (C.c_float * (5*len(pads)))() if detail else None
    reason = C.c_int()
    n = terrain.lib.sim_replay_detail(terrain.ptr, floats(*start), ACTIONS.index(action),
                               floats(*(x for p in pads for x in control(p))), len(pads),
                               floats(*joints), len(joints)//4, C.byref(reason), out,
                               (C.c_int * len(config))(*config), floats(*data), floats(*goal) if goal else None, extra)
    rows = [tuple(out[14*i:14*i+14]) for i in range(n)]
    if detail:  # Facing vector, spin input timer, ground contact
        rows = [row + tuple(extra[5*i:5*i+5]) for i, row in enumerate(rows)]
    return rows, REASONS[reason.value]
