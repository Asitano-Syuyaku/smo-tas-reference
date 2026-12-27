"""A straight Cap Throw out of an air Cap Throw into a wall, and the Cap Bounce off it (MASTER 10.2.1, 10.4).

[game code 1.3.0] and [execution log 1.3.0]. Not covered: Cappy sliding along a wall it meets at more
than 30 degrees from head-on, throws with a swing direction, 2P.
"""
import ctypes as C
import math
import struct

import numpy as np

from .pose import cross, unit
from .romfs import kcl

f32 = np.float32
HEIGHT = 70.   # start of the throw above Mario's feet
REACH = 210.   # free space needed ahead of it: 150, plus Cappy's radius
FIRST = 150.   # where Cappy appears ahead of the start
SPEED = 32., 64.   # first throw of a chain, later ones
CAPPY = 2      # shapes() in api.cpp
SHRUNK = 20.   # radius of the collider when it is reset for a throw


def triangles(placed):
    """[(normal, corners)] in world space of [(object, 3x4 matrix)]."""
    result = []
    for name, matrix in placed:
        data = kcl(name)
        turn = np.array(matrix).reshape(3, 4)
        _, _, models, count = struct.unpack_from('<4I', data)
        for m in struct.unpack_from(f'<{count}I', data, models):
            points, normals, prisms, end = struct.unpack_from('<4I', data, m)
            p = np.frombuffer(data, '<f4', (normals - points) // 12 * 3, m + points).reshape(-1, 3).astype(float)
            n = np.frombuffer(data, '<f4', (prisms - normals) // 12 * 3, m + normals).reshape(-1, 3).astype(float)
            for k in range((end - prisms) // 20):
                height, at, face, a, b, c, _ = struct.unpack_from('<f6H', data, m + prisms + 20 * k)
                left, right = np.cross(n[a], n[face]), np.cross(n[b], n[face])
                x, y = left @ n[c], right @ n[c]
                if abs(x) < 1e-9 or abs(y) < 1e-9:
                    continue
                corners = np.array([p[at], p[at] + right * height / y, p[at] + left * height / x])
                result.append((turn[:, :3] @ n[face], corners @ turn[:, :3].T + turn[:, 3]))
    return result


def first_hit(faces, start, vector):
    """(share of vector, normal) of the first front face on the way, or None."""
    best = None
    for normal, corners in faces:
        toward = normal @ vector
        if toward >= 0:
            continue
        t = (corners[0] - start) @ normal / toward
        if not 0 <= t <= 1 or best and t >= best[0]:
            continue
        point, out = start + vector * t, np.cross(corners[1] - corners[0], corners[2] - corners[0])
        if all(np.cross(corners[(i + 1) % 3] - corners[i], point - corners[i]) @ out >= 0 for i in range(3)):
            best = t, normal
    return best


def throw(world, faces, mario, rest, direction, speed=SPEED[1]):
    """Cappy's position on its first frame and how it is: 'blocked', 'stays', 'slides' or 'flies'.

    Only the inside of a triangle stops or turns him. On an edge or a corner he flies on along the wall.

    mario: his position on that frame. rest: what is left there of the Skew displacement D (0.7 D on
    the third frame of the Cap Throw). direction: unit vector of the throw.
    """
    ahead = np.array(direction, f32)
    start = np.array(mario, f32) - np.array(rest, f32) + np.array([0, HEIGHT, 0], f32)
    hit = first_hit(faces, start.astype(float) - ahead * 5., ahead.astype(float) * REACH)
    if hit:
        # Floors and ceilings turn the throw instead; that is not covered.
        if abs(hit[1][1]) >= .34202015:
            raise NotImplementedError('a throw turned by a floor or ceiling')
        return None, 'blocked'
    point = [float(x) for x in start + ahead * f32(FIRST)]
    back = tuple(float(-x) for x in ahead)
    side = unit(cross((0., 1., 0.), back))
    front = cross(side, (0., 1., 0.))
    pose = side[0], 0., front[0], side[1], 1., front[1], side[2], 0., front[2]
    world.reset(point, pose)
    world.lib.body_size(world.ptr, C.c_float(SHRUNK))
    place, touch = world.collide(point, pose, [float(x) for x in ahead * f32(speed)], CAPPY)
    if touch.wall is None or not world.lib.body_wall_face(world.ptr):
        return place, 'flies'
    level = np.array([touch.wall_normal[0], 0., touch.wall_normal[2]])
    head_on = abs(level @ ahead) / np.linalg.norm(level) >= .86602545
    return place, 'stays' if head_on else 'slides'


def bounces(mario, cappy):
    """Whether an upright Mario's Body or Head touches Cappy's Catch once a Ground Pound has ended the throw.

    The Foot route (elevation over 20 degrees) is separate.
    """
    return any(math.dist((mario[0], mario[1] + height, mario[2]), cappy) < reach
               for height, reach in ((75, 150), (110, 140)))
