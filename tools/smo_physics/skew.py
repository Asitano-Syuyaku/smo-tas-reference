"""How far Mario moves on the first frame of an air Cap Throw during a Triple Jump (MASTER 17.2)."""
import math

import numpy as np

from .romfs import joint_curves

UP = np.array([0., 1., 0.])
f32 = np.float32
FROZEN = 36     # animation frame (0 on the first rising frame) held as the start of the blend
BLEND = 5       # frames to return from it to the running animation


def _table():
    """The library's sine table: 256 lines, a little outside the circle so that their error averages out."""
    points = []
    for i in range(257):
        c, s = math.cos(math.tau * i / 256), math.sin(math.tau * i / 256)
        points.append((round(c), round(s)) if i % 64 == 0 else (1.000037655 * c, 1.000037655 * s))
    return [tuple(f32(x) for x in (*a, b[0] - a[0], b[1] - a[1])) for a, b in zip(points, points[1:])]


TABLE = _table()


def rotation(angle):
    """(cos, sin) as the animation library's matrix holds them: on the table's lines, then normalized."""
    turns = int(f32(angle) * (f32(2 ** 31) / f32(math.pi)))
    part = f32(turns & 0xffffff) * f32(2 ** -24)
    c, s, dc, ds = TABLE[turns >> 24 & 255]
    c, s = c + part * dc, s + ds * part
    scale = f32(1) / np.sqrt(s * s + c * c)
    return float(c * scale), float(s * scale)


def animation_joint(animation, frame):
    """JointRoot orientation and offset, plus whether its use for a throw was verified."""
    base, curves = joint_curves('PlayerAnimation', animation, 'JointRoot')
    def read(key, i):
        return curves[key](float(frame)) if key in curves else base[i]
    return [*rotation(read(0x20, 3)), read(0x14, 8), read(0x18, 9)], animation == 'Jump3' and 36 <= frame <= 41


def root_joint(frame, blend=True):
    """(cos and sin of rotation X, translation Y, translation Z) of JointRoot on an animation frame of Jump3.

    Measured [execution log 1.3.0]: when Cappy was caught on the 29th frame of the jump, the pose is
    blended from animation frame 36 back to the running animation in 5 frames. When he was caught
    on the 36th, no blend had begun by frame 40: pass blend=False. The rule between is not known.
    """
    if not blend:
        return animation_joint('Jump3', frame)[0]
    _, curves = joint_curves('PlayerAnimation', 'Jump3', 'JointRoot')
    now = [curves[k](float(frame)) for k in (0x20, 0x14, 0x18)]
    if not blend or not FROZEN < frame < FROZEN + BLEND:
        return [*rotation(now[0]), *now[1:]]
    held = [curves[k](float(FROZEN)) for k in (0x20, 0x14, 0x18)]
    weight = (frame - FROZEN) / BLEND
    turn = (now[0] - held[0] + math.pi) % math.tau - math.pi
    angle = held[0] + weight * turn
    return [math.cos(angle), math.sin(angle), *(a + weight * (b - a) for a, b in zip(held[1:], now[1:]))]


def basis(up, front):
    up = up / np.linalg.norm(up)
    side = np.cross(up, front)
    side /= np.linalg.norm(side)
    return np.column_stack([side, up, np.cross(side, up)])


def displacement(joint, front, throw):
    """D of an upright Mario facing front, or None when the joint leans less than 60 degrees.

    joint is root_joint() of the frame before the Cap Throw; throw is the horizontal direction of
    the stick on the frame after the throw input. The first frame shows 0.9 D, then 0.8 D and so on.
    """
    c, s, height, depth = joint
    actor = basis(UP, front)
    pose = actor @ np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
    if pose[1, 1] >= .5:
        return None
    local = np.array([0, height, depth])
    aim = throw - UP * (UP @ throw)
    aim /= np.linalg.norm(aim)
    up, ahead = pose[:, 1], pose[:, 2]
    if abs(up @ aim) <= abs(ahead @ aim):
        ahead = aim
    else:
        along = UP * (up @ UP)
        size = np.linalg.norm(up - along)
        lean, rise = up @ aim, ahead @ UP
        if lean > 0 and rise > 0 or lean < 0 and rise < 0:
            size = -size
        up = aim * size + along
    return actor @ local - basis(up, ahead) @ local
