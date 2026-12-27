import unittest
from types import SimpleNamespace

from capture import samples
from inputs import build
from search import CLOUD, TJ_FRAMES, candidates, flight, inertia, scale, support, traces


class CloudTests(unittest.TestCase):
    def test_platform(self):
        self.assertAlmostEqual(inertia(14, 10), 7)
        self.assertEqual(inertia(14, -10), 0)
        self.assertEqual(inertia(14, 10j), 0)
        self.assertAlmostEqual(inertia(14, 10+10j), (7+7j) / 2**.5)
        self.assertAlmostEqual(inertia(2, -10), -7)
        self.assertEqual(scale(1, 8), .2)
        self.assertEqual(support(CLOUD+50, 8, 8, 200), 0)
        self.assertIsNone(support(CLOUD+400, 8, 8, 200))
        self.assertAlmostEqual(support(CLOUD+50, 3, 8, 200), 25)

    def test_single_run(self):
        row = dict(qtx=0, qty=0, qtz=0, qtu=0, qtv=0, qtw=0, qta=0, qts='0')
        with self.assertRaises(ValueError):
            samples([(1, dict(row, qtf=540)), (2, dict(row, qtf=1))])

    def test_reference_flight(self):
        self.assertEqual(TJ_FRAMES, 52)
        for name, rows in traces().items():
            if not name.startswith('v'):
                continue
            p, _, v, vy = rows[470]
            self.assertEqual(vy, 25)
            end, vel = list(flight(p, v, 0j, int(name[1:]), 51))[-1]
            self.assertLess(abs(end-rows[521][0]), 9)
            self.assertLess(abs(vel-rows[521][2]), .21)

    def test_minimum(self):
        args = SimpleNamespace(reference=False, max_sj=1, free_sj=False, step=40,
                               duration=8, half=200, max_delay=1, appear=459)
        from search import HEADER
        grid = list(candidates(traces(), args))
        self.assertTrue(grid)
        for row in grid:
            self.assertEqual(row[1:3], (1, 1))
            self.assertEqual(row[6], 472)
            self.assertEqual(row[10], 0)
            script = build(row[3], dict(zip(HEADER, row)))
            self.assertIn('1\tzl\tm-rr', script)
