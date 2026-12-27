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
                               duration=8, half=200, max_delay=1, appear=459, spiral=False, margin=0, collider=None)
        from search import HEADER
        grid = list(candidates(traces(), args))
        self.assertTrue(grid)
        for row in grid:
            self.assertEqual(row[1:3], (1, 1))
            self.assertEqual(row[6], 472)
            self.assertEqual(row[10], 0)
            script = build(row[3], dict(zip(HEADER, row)))
            self.assertIn('1\tzl\tm-rr', script)

    def test_spiral_timing(self):
        from search import spin_timing
        runs = traces()
        for name, expected in [('p154', (451, 0)), ('m417', (451, 0)), ('v135', (467, 2))]:
            # No measured positions after branching at F462.
            a = runs[name]
            p, _, v, _ = a[462]
            arc = list(flight(p, v, 0j, 151, 6))
            self.assertEqual(spin_timing(name, a, 462, arc, 1, 220), expected)

    def test_contact(self):
        import os
        from pathlib import Path
        from contact import Stump
        mesh = os.getenv('KFR_MESH')
        if not mesh:
            self.skipTest('set KFR_MESH for local geometry')
        self.assertTrue(Path(mesh).is_file())
        collider = Stump(mesh)
        expected = dict(m417=2, p154=2, p157=3, v65=-1, v95=-1, v135=-1)
        for name, rows in traces().items():
            if name not in expected:
                continue
            f = next(i for i, row in rows.items() if row[3] == 25)
            p, _, v, _ = rows[f]
            angle = int(name[1:]) if name.startswith('v') else 70
            path = [(p, v)] + list(flight(p, v, 0j, angle, 7))
            tick = collider.hit(p-v, path)
            self.assertEqual(tick, expected[name])
            if tick >= 0:
                self.assertGreater(abs(rows[f+tick-1][2]), 20)
                self.assertLess(abs(rows[f+tick][2]), 7)
            else:
                self.assertGreater(min(abs(rows[i][2]) for i in range(f, f+8)), 20)

    def test_cpu_shards(self):
        from worker import tasks_for
        def cells(jobs):
            return sorted((seed, angle) for seed, angles, _, _ in tasks_for(jobs, 1, 3)
                          for angle in angles)
        self.assertEqual(len(cells(1)), 7*241)
        self.assertEqual(cells(1), cells(64))
        self.assertEqual(len(tasks_for(64, 1, 3)), 427)
        with self.assertRaises(ValueError):
            tasks_for(65, 1, 3)

    def test_turn_grid(self):
        from search import HEADER, miss
        from turn_grid import finish
        args = SimpleNamespace(reference=False, max_sj=1, free_sj=True, step=20,
                               duration=8, half=200, max_delay=1, appear=459,
                               spiral=False, margin=20, collider=None)
        rows = list(candidates(traces(), args))[:10]
        self.assertTrue(rows)
        angles, end, gap = finish(rows, [0, 30])
        for i, row in enumerate(rows):
            self.assertAlmostEqual(end[i,0], complex(row[14], row[15]))
            self.assertAlmostEqual(gap[i,0], row[0])
            self.assertAlmostEqual(miss(end[i,1]), gap[i,1])
            data = dict(zip(HEADER, row), turn_input=row[6]+8, end_angle=angles[i,1])
            script = build(row[3], data)
            self.assertIn(f'8\tb\tls({row[9]})\n64\tb\tls({row[9]+30})', script)


class MotionTests(unittest.TestCase):
    def test_other_platform(self):
        from math import pi
        from platform_motion import Top, step
        old = Top(0j, 30, 10, 20)
        new = Top(100j, 34, 20, 10, pi/2)
        p, y, supported, edge = step(old, new, True, 5+4j, 30, 2j, 10, 1)
        self.assertAlmostEqual(p, -2+112j)
        self.assertEqual((y, supported, edge), (40, False, False))
        self.assertEqual(step(None, old, False, 0j, 33, 0j, -4, 1),
                         (0j, 30, True, False))
        self.assertTrue(old.supports(-35, 1))
        self.assertFalse(old.supports(-35, -1))

    def test_vertical_carry(self):
        from platform_motion import Top, step
        old = Top(0j, 30, 20, 20)
        new = Top(5j, 25, 20, 20)
        self.assertEqual(step(old, new, True, 0j, 30, 1, 2, 1),
                         (1+5j, 27, True, False))
        self.assertEqual(step(old, new, False, 0j, 30, 1, 2, 1),
                         (1, 32, False, False))

    def test_dynamic_sj(self):
        import csv
        from search import HERE, moving_sj
        args = SimpleNamespace(half=200, lag=2, duration=8, radius=220)
        runs = traces()
        for name, angle, landing in [('m417',151,471), ('p154',154,471),
                                     ('p157',157,471), ('p147',147,469)]:
            rows = runs[name]
            seed = {f:r for f,r in rows.items() if f <= 451}
            arc = list(moving_sj(name, seed, 451, angle, 1, args))
            self.assertTrue(arc[-1][-1])
            self.assertEqual(arc[-1][0], landing)
            for f, p, y, *_ in arc:
                self.assertLess(abs(p-rows[f][0]), .1)
                self.assertLess(abs(y-rows[f][1]), .5)
        with (HERE/'results/turn-watch.csv').open() as source:
            row = next(r for r in csv.DictReader(source)
                       if r['run']=='turnBest' and r['frame']=='469')
        arc = list(moving_sj('m417', runs['m417'], 451, 65, 1, args))
        self.assertFalse(arc[-1][-1])
        self.assertLess(abs(arc[18][1]-complex(float(row['x']), float(row['z']))), 3)

    def test_deep_rim(self):
        from search import moving_sj
        args = SimpleNamespace(half=200, lag=2, duration=8, radius=220)
        runs = traces()
        for name, sj, landing, max_xz, max_y in [
                ('m418',452,473,2,.6), ('m419',453,474,7,.6), ('m420',454,476,5,5)]:
            rows = runs[name]
            seed = {f:r for f,r in rows.items() if f <= sj}
            arc = list(moving_sj(name, seed, sj, 151, 1, args))
            self.assertTrue(arc[-1][-1])
            self.assertEqual(arc[-1][0], landing)
            for f, p, y, *_ in arc:
                if f <= 469:
                    self.assertLess(abs(p-rows[f][0]), max_xz)
                    self.assertLess(abs(y-rows[f][1]), max_y)

    def test_prefix_and_batch(self):
        import os
        import numpy as np
        from turn_grid import finish, OFFSETS
        args = SimpleNamespace(reference=False, max_sj=1, free_sj=True, step=10,
                               duration=8, half=200, max_delay=1, appear=None,
                               spiral=True, radius=220, lag=2, margin=20,
                               angles=[151], collider=None)
        runs = {'m417': traces()['m417']}
        full = list(candidates(runs, args))
        args.prefix_only = True
        prefix = list(candidates(runs, args))
        self.assertTrue(prefix)
        expected = finish(full, OFFSETS)
        for gpu in ([False, True] if os.getenv('KFR_CUDA') else [False]):
            for ref, actual in zip(expected, finish(prefix, OFFSETS, gpu)):
                np.testing.assert_array_equal(ref.view(np.uint64), actual.view(np.uint64))
