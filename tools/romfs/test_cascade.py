"""合成した地形のみを使う。python3 -m unittest tools.romfs.test_cascade"""
import struct
import unittest

import numpy as np

from .cascade import prisms, raycast, search, sphere_depth


class CascadeTest(unittest.TestCase):
    def setUp(self):
        # 直角三角形 x+z <= 10 の KCL を1面だけ作る。
        data = struct.pack('<5I', 0x202, 0, 16, 1, 20)
        data += struct.pack('<4I', 16, 28, 76, 96)
        data += struct.pack('<15f', 0, 0, 0, 0, 1, 0, -1, 0, 0,
                            0, 0, -1, 2**-.5, 0, 2**-.5)
        data += struct.pack('<f6HI', 10*2**-.5, 0, 0, 1, 2, 3, 0, 42)
        self.mesh, = prisms(data)

    def test_ray(self):
        down = [0, -1, 0]
        idx, point, _ = raycast(self.mesh, [2, 5, 2], down, 5)
        self.assertEqual(idx, 42)
        np.testing.assert_allclose(point, [2, 0, 2])
        self.assertIsNone(raycast(self.mesh, [6, 5, 6], down))
        self.assertIsNone(raycast(self.mesh, [2, 5, 2], down, 4))
        self.assertIsNone(raycast(self.mesh, [2, -5, 2], [0, 1, 0]))

    def test_sphere(self):
        for center in ([2, 5, 2], [-3, 4, 2], [-3, 0, -4]):
            self.assertEqual(sphere_depth(self.mesh, np.array(center), 6), (42, 1.))
        self.assertEqual(sphere_depth(self.mesh, np.array([7, 5, 7]), 5), (None, 0.))

    def test_ascent(self):
        tri = np.array([[[0., 22., 0.], [2., 24., 0.], [0., 22., 2.]]])
        mesh = tri, np.array([[-1., 1., 0.]])/np.sqrt(2), np.array([1])
        rows = list(search(mesh, [0, 0], 2, [90, 270], [20, 21], [0], 1))
        self.assertTrue(rows)
        self.assertEqual({(r[1], r[5], r[6]) for r in rows}, {(1, 90, 20)})
        np.testing.assert_allclose(rows[0][2:5], [-50, 0, 0], atol=1e-8)
