"""How far Mario moves on the first frame of an air Cap Throw during a Triple Jump (MASTER 17.2)."""
import math

import numpy as np

from .romfs import joint_curves

UP = np.array([0., 1., 0.])
FROZEN = 36     # animation frame (0 on the first rising frame) held as the start of the blend
BLEND = 5       # frames to return from it to the running animation


def root_joint(frame):
    """(rotation X, translation Y, translation Z) of JointRoot on an animation frame of Jump3.

    Measured [execution log 1.3.0]: after frame 36 the pose is blended linearly from that frame
    back to the animation in 5 frames. What starts the blend is not known, so frames past 36 are
    only checked for a jump whose A was held for the full rise.
    """
    _, curves, = joint_curves('PlayerAnimation', 'Jump3', 'JointRoot')
    now = [curves[k](float(frame)) for k in (0x20, 0x14, 0x18)]
    if not FROZEN < frame < FROZEN + BLEND:
        return now
    held = [curves[k](float(FROZEN)) for k in (0x20, 0x14, 0x18)]
    weight = (frame - FROZEN) / BLEND
    turn = (now[0] - held[0] + math.pi) % math.tau - math.pi
    return [held[0] + weight * turn, *(a + weight * (b - a) for a, b in zip(held[1:], now[1:]))]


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
    angle, height, depth = joint
    c, s = math.cos(angle), math.sin(angle)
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
