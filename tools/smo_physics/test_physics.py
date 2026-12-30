"""Regression checks against independent yuzu watch frames."""
import json
from pathlib import Path
import unittest

from .inputs import read_trace, window
from .native import ACTIONS
from .replay import compare, replay, run_native
from .romfs import root
from .vector import f32

EXAMPLES = Path(__file__).resolve().parent / 'examples'


def scenario(name):
    return json.loads((EXAMPLES / (name + '.json')).read_text())


class SearchInputTests(unittest.TestCase):
    def test_stick_mode_at_window(self):
        from .find import absolute_stick, segments
        text = "/absStick on\n1\n/absStick off\n1\tls(5)\n/absStick on\n1"
        lead, _, _ = segments(text, 1, 2, 8)
        self.assertFalse(absolute_stick(lead, 90))
        self.assertTrue(absolute_stick(lead, 180))
        self.assertTrue(absolute_stick(["/absStick   on"], 90))

    def test_search_keeps_stick_radius(self):
        from tempfile import TemporaryDirectory
        from .find import tsv
        with TemporaryDirectory() as folder:
            scene = Path(folder) / 'map'
            scene.with_suffix('.tsv').write_text("0 1 8\n/absStick on\n1\tls(0.123456789;23)")
            text = tsv(scene, "0 | 1,0,0,244")
            pad, = window(text.splitlines(), 1, 1)
            self.assertEqual(pad.raw, complex(3683, 1671) / 32767)

    def test_exact_split_and_integer_coordinates(self):
        from tempfile import TemporaryDirectory
        from .find import dial, tsv
        with TemporaryDirectory() as folder:
            scene = Path(folder) / 'map'
            scene.with_suffix('.tsv').write_text(
                "1 7 8\n/absStick on\n1\ta\n4\tzl\tls(270)\n2\ty\tls(90)\n2\tb")
            result = '0 | 2,0,0,-1 2,0,0,-1,-22470,-23849 1,1,1,-1,-22470,-23849 1,1,1,-1'
            text = tsv(scene, result)
            pads = list(window(text.splitlines(), 1, 9))
            self.assertEqual([pad.buttons for pad in pads], [1]+[16]*4+[8]*2+[2]*2)
            self.assertEqual([pad.raw for pad in pads],
                             [0j, -1j, -1j]+[complex(-22470, -23849)/32767]*3+[1j, 0j, 0j])
            self.assertEqual(dial(['lsx(-22470;-23849)']), (0, -2))
            normal = tsv(scene, '0 | 3,0,0,-1 1,0,0,17 2,1,1,-1')
            self.assertEqual(next(window(normal.splitlines(), 5, 5)).raw,
                             next(window(['/absStick on', '1\tls(1.7)'], 1, 1)).raw)
            # Legacy edits can change the timeline length.
            self.assertIn('3\tzl', tsv(scene, '0 | 3,0,0,-1 2,1,1,-1'))
            for invalid in ('3,0,0,-1,1,2', '4,0,0,0,1,2', '4,0,0,-1,1', '4,0,0,-1,32768,0',
                            '1,0,0,-1 2,0,0,1', '3,0,0,-1 1,1,1,-1', '4,0,2,-1'):
                with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                    tsv(scene, f'0 | {invalid} 2,1,1,-1')


class GoalTests(unittest.TestCase):
    def test_roll_sensor(self):
        from .route_check import ACTIONS, roll_goal

        def state(distance, y=7248.56494140625, action='Roll'):
            return (-2750 + distance, y, 4550, -20, 0, 0, 0, 0, 1, ACTIONS.index(action),
                    0, 0, 0, 0, 1, 0)

        self.assertIsNone(roll_goal(state(290)))
        self.assertEqual(roll_goal(state(280)), .5)
        self.assertEqual(roll_goal(state(270)), 1.)
        self.assertIsNone(roll_goal(state(200, y=6800)))
        self.assertIsNone(roll_goal(state(280, action='Dive')))


class SkewTests(unittest.TestCase):
    @unittest.skipUnless(root(), 'needs a local RomFS')
    def test_triple_jump(self):
        """Three air Cap Throws after one Triple Jump, frames counted from its first rising frame."""
        import math
        from .skew import displacement, root_joint

        def way(degrees):
            return [math.sin(math.radians(degrees)), 0, math.cos(math.radians(degrees))]

        for frame, measured in ((39, (58.163, 156.795, -21.292)), (40, (-66.881, 115.28, -31.148)),
                                (41, (-65.698, 61.742, -28.004))):
            moved = displacement(root_joint(frame), way(113.53), way(250.4))
            for a, b in zip(moved, measured):
                self.assertAlmostEqual(a, b, delta=.005)


class CappyTests(unittest.TestCase):
    @unittest.skipUnless(root(), 'needs a local RomFS')
    def test_throw_into_wall(self):
        """Throws after the Triple Jump at the Cascade rock: whether Cappy leaves, stays, and gives a Cap Bounce."""
        from .cappy import bounces, throw, triangles
        from .kfr_check import OBJECTS, world
        from .romfs import placements

        terrain, faces = world(), triangles(placements('WaterfallWorldHomeStageMap', 5, OBJECTS))
        for case in scenario('kfr_cappy'):
            with self.subTest(name=case['name']):
                place, how = throw(terrain, faces, case['mario'], case['rest'], case['direction'])
                self.assertEqual(how, case['how'])
                if how == 'stays':
                    for a, b in zip(place, case['cappy']):
                        self.assertAlmostEqual(a, b, delta=.0005)
                self.assertEqual(how == 'stays' and bounces(case['pound'], place), case['bounce'])


class ReplayTests(unittest.TestCase):
    def check_segment(self, config, tsv):
        with tsv.open(encoding='utf-8-sig') as stream:
            samples = list(replay(config, stream, EXAMPLES))
        initial = config['initial']
        observed = read_trace(EXAMPLES / initial['csv'], config['frame'] + 1,
                              config['end'], initial.get('run'))
        result = compare(samples, observed)
        expected = config['end'] - config['frame']
        self.assertEqual(result['compared'], expected, result)
        self.assertEqual(result['position_exact'], expected, result)
        self.assertEqual(result['velocity_exact'], expected, result)

    @unittest.skipUnless(root(), 'needs a local RomFS')
    def test_cascade(self):
        for run in ('switch', 'partial', 'brake', 'throw'):
            with self.subTest(run=run):
                config = scenario('cascade')
                config['initial']['run'] = run
                if run == 'throw':
                    # CT transition and root displacement measured separately via GDB.
                    config['events'] = [dict(frame=486, action='CT',
                                             skew=[24.188478, 187.573547, 21.363771])]
                self.check_segment(config, EXAMPLES / (run + '.tsv'))

    def test_lost(self):
        config = scenario('lost')
        self.check_segment(config, (EXAMPLES / config['initial']['csv']).with_suffix('.tsv'))

    def test_cascade_platform_jumps(self):
        """Check the two input branches and yuzu observations beyond the model's edge stop."""
        import csv
        import math

        folder = EXAMPLES / 'cloud_run'
        with (folder / 'platform765-jumps.csv').open() as stream:
            rows = {(r['run'], int(r['frame'])): r for r in csv.DictReader(stream)}
        prefix = None
        for name, suffix, tail, speed in (
            ('Sideflip', '', ['2\tls(325)', '1\tb\tls(325)'], 9),
            ('Backflip', '-backflip', ['1', '1\tzl', '1\tzl\tb'], 5),
        ):
            lines = (folder / f'platform765{suffix}.tsv').read_text().splitlines()
            pads = list(window(lines, 1, 800, 180))
            if prefix is None:
                prefix = pads[:765]
            self.assertEqual(pads[:765], prefix)
            self.assertEqual(pads[765:], list(window([*tail, '32'], 1, 35, 180)))
            jump = rows[name, 769]
            self.assertEqual(rows[name, 768]['state'], 'Jump')
            self.assertEqual(float(jump['vy']), 31)
            self.assertAlmostEqual(math.hypot(float(jump['vx']), float(jump['vz'])), speed, delta=.0001)
            self.assertAlmostEqual(float(rows[name, 800]['y']) - float(rows[name, 768]['y']), 496, delta=.001)


@unittest.skipUnless(root(), 'needs a local RomFS')
class CloudTests(unittest.TestCase):
    def test_sj_segments(self):
        from .cloud_check import results

        frames = yaw_frames = runs = 0
        for name, result in results():
            runs += 1
            frames += result['compared']
            yaw_frames += result['yaw_compared']
            with self.subTest(run=name):
                self.assertLessEqual(result['missing'], 3)  # dropped watch samples
                self.assertEqual(result['position_exact'], result['compared'], result)
                self.assertEqual(result['velocity_exact'], result['compared'], result)
                self.assertEqual(result['yaw_exact'], result['yaw_compared'], result)
        self.assertEqual((runs, frames, yaw_frames), (41, 1718, 1682))

    def test_tree_triple(self):
        from .tree_check import results

        counts = {}
        for name, r in results():
            counts[name] = r['compared']
            with self.subTest(jump=name):
                self.assertEqual((r['position_exact'], r['velocity_exact'], r['yaw_exact']), (r['compared'],)*3, r)
        self.assertEqual(counts, dict(FJ=3, SJ=14, TJ=45, dives=58, trunkFJ=25, trunkSJ=45, trunkTJ=51,
                                      poundjump=49, vault=58))

    def test_tree_route(self):
        """To the cliff from inputs and the wind seed only: twice from F156, once from the rolls at F2."""
        from .route_check import results

        found = {name: (last, worst) for name, last, _, worst in results()}
        self.assertEqual({n: last for n, (last, _) in found.items()}, dict(unseen=382, landing381=381, landing375=375))
        self.assertLess(found['unseen'][1], .001)
        self.assertLess(found['landing381'][1], .0001)
        self.assertLess(found['landing375'][1], .0001)

    def test_goal_1683_approach(self):
        from .route_check import goal_errors

        errors = {f: (p, v) for f, p, v in goal_errors()}
        self.assertEqual(len(errors), 613)
        self.assertEqual(max(max(e) for e in errors.values()), 0)

    def test_wall_finishes(self):
        from .route_check import wall_finishes

        counts = {'1681': 262, '1681_repeat': 260, '1683': 261, '1683_t3': 259, '1686': 261, '1689': 262}
        for name, first, goal, predicted, correction, errors in wall_finishes():
            with self.subTest(name=name):
                self.assertEqual(predicted, goal)
                self.assertEqual(len(errors), counts.pop(name))
                self.assertIn(goal, errors)
                self.assertEqual(max(p for p, _ in errors.values()), 0)
                if name.startswith('1681'):
                    self.assertEqual(correction, 0.12524402141571045)
                self.assertEqual(max(v for _, v in errors.values()), 0)
        self.assertFalse(counts)

    def test_kfr_from_rest(self):
        import subprocess
        import tempfile
        from . import kfr_scene as kfr
        from .inputs import window
        from .kfr_check import replay, world
        from .vector import f32

        gene = EXAMPLES / 'kfr.txt'
        with tempfile.TemporaryDirectory() as tmp:
            exe, scene = Path(tmp)/'kfr', Path(tmp)/'scene.bin'
            subprocess.run(['g++', '-x', 'c++', '-std=c++17', '-O2', '-ffp-contract=off', '-DSMO_NO_OCTREE',
                            '-pthread', EXAMPLES.parent / 'native/kfr.cu', '-o', exe], check=True)
            kfr.export(scene)
            trace = subprocess.check_output([exe, scene, gene, 'trace'], text=True).splitlines()
        g = kfr.numbers(gene.read_text())
        changes = kfr.changes(g)
        pads = [(p.control.real, p.control.imag, p.held, changes.get(f, 0))
                for f, p in enumerate(window(kfr.tsv(g).splitlines(), 299, 700), 299)]
        start = scenario('kfr_ab1')['start']
        states = [start, *replay(world(), start, 'Still', pads)]
        self.assertEqual(len(states), 403)
        self.assertIn('frame 700 tj 668', trace[-1])
        for f, (row, expected) in enumerate(zip(trace[:-1], states, strict=True), 298):
            self.assertEqual(int(row.split()[0]), f)
            self.assertEqual([f32(float(x)) for x in row.split()[-6:]], list(expected[:6]), f)

    def test_cascade_race(self):
        """A course and inputs the model was not fitted to: Jumpfire, QT Roll, slope and rock."""
        from .kfr_check import errors

        # fs295 goes on through the throw, the Cap Bounce off Cappy and the wall after it,
        # wj738 through the wall slide and the wall jump.
        for name, frames in (('air133', (413, 700, 285)), ('ab1', (299, 520, 221)), ('ct708', (413, 718, 306)),
                             ('ct710', (413, 720, 308)), ('fs295', (413, 737, 323)),
                             ('wj738', (700, 757, 58))):
            with self.subTest(name=name):
                found = errors(name)
                self.assertEqual((min(found), max(found), len(found)), frames)
                self.assertEqual(max(found.values()), 0)

    def test_controller_replay(self):
        """Check motion throws and the wall climb using controller input alone."""
        from .course import Course
        from .sim_check import compare, RESULTS, RECORDS

        race = Course(EXAMPLES / "course_cascade.json", "roll")
        for name in ("dss-773", "dss-773b"):
            with self.subTest(name=name):
                self.assertTrue(compare(race, name, RESULTS / (name+".tsv"), RESULTS / "dss-773.csv",
                                        773, .0015, name))
        # The cap watch is one update ahead of the player watch.
        states, reason = race.replay(race.pads(RESULTS / "fs-wj738.tsv", 711))
        self.assertEqual(reason, "ok")
        def frame(f):
            return states[f-race.frame-1]
        self.assertEqual(frame(626)[10:13], (7140.37841796875, 1062.8712158203125, -256.7483825683594))
        self.assertEqual([frame(f)[9] for f in (697, 698)], [5, 6])  # Return, Catch
        self.assertEqual([frame(f)[8] for f in (446, 624, 711)], [1, 2, 3])
        tree = Course(EXAMPLES / "course_lost.json")
        self.assertTrue(compare(tree, "1683", RECORDS / "tt_goal_1683.tsv",
                                RECORDS / "tt_goal_1683.csv", 1108, 0))

    def test_controller_limits(self):
        """Bonk, Cap Catch Pop, ground pound fall and an ignored ground pound. Unknown transitions must stop."""
        from .course import Course

        folder = EXAMPLES / "blind"
        race = Course(EXAMPLES / "course_cascade.json", "roll")
        common = (folder / "common.tsv").read_text()
        for name, last, expected in (("c1", 798, "ok"), ("wj738", 770, "ok"),
                                     ("pop734", 765, "cap catch pop exit"),
                                     ("fsR3", 752, "ground pound landing"),
                                     ("fsYh295", 753, "ground pound landing")):
            with self.subTest(name=name):
                pads = [*window((common + (folder / (name + ".tsv")).read_text()).splitlines(),
                                1, last-race.frame+(expected != "ok"),
                                race.spec.get("camera_yaw"))]
                states, reason = race.replay(pads)
                self.assertEqual((race.frame+len(states), reason), (last, expected))
                for f, row in read_trace(folder / "watch.csv", 413, last, name).items():
                    for x, k in zip(states[f-race.frame-1], ("x", "y", "z", "vx", "vy", "vz")):
                        self.assertAlmostEqual(x, row[k], delta=.0015, msg=f"F{f} {k}")

    def test_search_failures(self):
        """Candidates of the search that failed in the game, for reasons the model then learned. find778: Cappy slides
        over an edge before he stops, and Mario bounces off him out of a dive that has only just been chosen.
        find2: a bounce out of the rising throw, on the frame the ground pound is chosen, and a bonk at the end.
        findab: B pressed as A is released just after a wall kick is a new press, and gives a Cap Catch Pop."""
        from .course import Course

        race = Course(EXAMPLES / "course_cascade.json")
        for name, action, error in (("find778", "CapBounce", .001), ("find2", "Damage", .001),
                                    ("findab", "CapCatchPop", .012)):
            with self.subTest(name=name):
                lines = (EXAMPLES / f"blind/{name}.tsv").read_text().splitlines()
                watch = read_trace(EXAMPLES / "blind/watch.csv", 299, 800, name)
                states, _ = race.replay([*window(lines, 1, max(watch)-race.frame, race.spec.get("camera_yaw"))])
                self.assertEqual(len(states), max(watch)-race.frame)
                self.assertGreater(len(watch), 30)
                self.assertIn(ACTIONS.index(action), [int(m[6]) for m in states])
                for f, row in watch.items():
                    for x, k in zip(states[f-race.frame-1], ("x", "y", "z", "vx", "vy", "vz")):
                        self.assertAlmostEqual(x, row[k], delta=error, msg=f"F{f} {k}")
                if name == "find778":
                    # One update ahead of the player: over the edge on F708, stopped on F709.
                    for f, cap in ((708, (5388.6719, 1826.4287, -1464.7637)), (709, (5385.3066, 1827.2211, -1492.699))):
                        for x, y in zip(states[f-race.frame-1][10:13], cap):
                            self.assertAlmostEqual(x, y, delta=.001)

    def test_switch_cutscene(self):
        """Measured on 1.3.0, switch pounded on F628: B on F630, F634, F637 and F734 is ignored, on F735 Mario jumps.
        find1106 is the search's 1106F candidate, which pressed B on F734 and never left the switch."""
        from dataclasses import replace
        from .course import Course

        race = Course(EXAMPLES / "course_lost.json")
        record = race.pads(EXAMPLES.parents[2] / "research/tree-triple/tt_goal_1681.tsv", 740)
        expected, reason = race.replay(record)
        self.assertEqual(reason, "ok")
        height = {f: m[1] for f, m in enumerate(expected, race.frame+1)}
        self.assertEqual(height[735], height[734])
        self.assertAlmostEqual(height[736]-height[735], 38.5, places=3)
        for f in (630, 634, 637):
            with self.subTest(frame=f):
                pads = record.copy()
                pads[f-race.frame-1] = replace(pads[f-race.frame-1], held=True)
                self.assertEqual(race.replay(pads), (expected, "ok"))
        states, reason = race.replay(race.pads(EXAMPLES / "blind/find1106.tsv"))
        self.assertEqual((race.frame+len(states), reason), (734, "ground transition"))
        self.assertEqual(states[-1][1], states[-2][1])

    def test_cloud_boost(self):
        """Mario lands on the cloud of the Cloud Kingdom as it grows, which carries him up to 140 units a frame into a TJ
        at 42.4. Many contacts at once: the game keeps 64 and 32. Not recorded, so chosen: the frame the cloud appears
        and the 0.01 degree lean at the start. Without the lean the feet miss the cloud on F27 by one rounding step."""
        from .course import Course

        race = Course(EXAMPLES / "course_cloud_boost.json")
        states, reason = race.replay(race.pads(EXAMPLES / "cloud_boost.tsv"))
        self.assertEqual((len(states), reason), (82, "ok"))
        watch = read_trace(EXAMPLES / "cloud_boost.csv", 1, 82)
        exact = 0
        for f, row in watch.items():
            error = max(abs(x-f32(row[k])) for x, k in zip(states[f-1], ("x", "y", "z", "vx", "vy", "vz")))
            self.assertLess(error, .001, f"F{f}")
            exact += error == 0
        self.assertEqual(len(watch), 81)
        self.assertGreaterEqual(exact, 75)
        self.assertAlmostEqual(sum(v*v for v in states[29][3:6:2])**.5, 42.43, delta=.01)

    def test_spinthrow(self):
        """Two Spinthrows (both hands swung right) on the start platform of the Cloud Kingdom, measured on 1.3.0. The cap
        watch is one update ahead of Mario's. In the first the cap hits a cloud target, and stays where it was. The
        second was recorded with that cloud still there, and the cap slides along it."""
        import csv
        from .scene import Terrain

        world = Terrain((), "CloudWorldHomeStageMap", 1, ["CloudWorldHomeGround000"]).world
        world.part("CloudWorldHomeStep000", [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0])
        rows = {}
        with (EXAMPLES / "spinthrow.csv").open() as source:
            for r in csv.DictReader(source):
                name, f = r.pop("run"), int(r.pop("frame"))
                rows.setdefault(name, {})[f] = {k: float(v) for k, v in r.items()}
        self.assertEqual(world.part("CapAppearTargetStepC", [1, 0, 0, 0, 0, 1, 0, -250, 0, 0, 1, 8650], False), 2)
        # At most this many units off. A missing sample of Mario is interpolated, which is felt for a while.
        for name, last, gap in (("hit", 118, .2), ("still", 120, .6)):
            with self.subTest(name=name):
                world.activate(2, name == "still")
                seen = rows[name]
                first = min(seen)
                mario = []
                for f in range(first+1, last+2):
                    a, b = (seen[f], seen[f]) if f in seen else (seen[f-1], seen[f+1])
                    mario.append([(a[k]+b[k])/2 for k in "xyz"])
                path = world.spinthrow(mario, [seen[first][k] for k in ("dx", "dy", "dz")],
                                       [seen[first][k] for k in ("ux", "uy", "uz")])
                self.assertEqual(len(path), last-first+1)
                lost = {f+d for f in range(first, last+2) if f not in seen for d in (-1, 0, 1)}
                for f, (cap, tail) in enumerate(path, first):
                    if f not in seen or f in lost or f > last:
                        continue
                    exact = f < min(lost)
                    for x, k in zip(cap, ("cx", "cy", "cz")):
                        self.assertAlmostEqual(x, seen[f][k], delta=.003 if exact else gap, msg=f"F{f} {k}")
                    if f >= first+10:
                        for x, k in zip(tail, ("tx", "ty", "tz")):
                            self.assertAlmostEqual(x, seen[f][k], delta=.003 if exact else gap, msg=f"F{f} {k}")
        target = (0, -250, 8650)
        away = [sum((a+b-c)**2 for a, b, c in zip((r["cx"], r["cy"], r["cz"]), (0, 20, 0), target))**.5
                for f, r in sorted(rows["hit"].items()) if f in (117, 118)]
        self.assertTrue(away[1] < 220 < away[0])
        self.assertEqual([rows["hit"][f]["cx"] for f in (118, 119, 121)], [rows["hit"][118]["cx"]]*3)

    def test_cloud_run(self):
        """From rest via the cloud and QT Roll to the rock, then Shirane Bounce (F784) or Triple Throw
        Fake Shirane (F772, F766, F765, F764, F763). The overhang run loses all upward speed on the wall kick.
        The button run uses Y to boost a roll and holds swings for several frames."""
        import csv
        from .course import Course

        race = Course(EXAMPLES / "course_cascade_cloud_run.json")
        # Edge contact ends the simulation. Record the actual event times, not a uniform shift.
        edge = {
            "platform766": (701, 705, 726, 728, 755, 766),
            "platform765": (700, 704, 724, 726, 754, 765),
            "platform764": (699, 703, 723, 725, 753, 764),
            "platform763": (698, 702, 722, 724, 752, 763),
        }
        for name, jump in (("rock659", 659), ("rock665", 665), ("platform784", 659), ("platform772", 664),
                           ("platform766", 663), ("platform765", 662), ("platform764", 661), ("platform763", 660), ("overhang", 664), ("button", None)):
            with self.subTest(name=name), (EXAMPLES / "cloud_run" / f"{name}.csv").open() as source:
                game = {int(r["frame"]): [float(r[k]) for k in ("x", "y", "z", "vx", "vy", "vz")]
                        for r in csv.DictReader(source)}
                # These two inputs go on to the goal. A swing in the air calls Cappy back before the Triple Throw.
                source = {"platform764": "goal910", "platform763": "goal909"}.get(name, name)
                lines = (EXAMPLES / "cloud_run" / f"{source}.tsv").read_text().splitlines()
                # One more input checks that the previous frame was an edge landing.
                landing = name in edge
                states, why = race.replay([*window(lines, race.frame+1, max(game)+int(landing), 180)])
                self.assertEqual(why, "dive landing on edge or slope" if landing else "ok")
                rows = dict(enumerate(states, race.frame+1))
                tolerance = .001 if landing or name == "overhang" else .03
                if name in ("platform765", "platform764", "platform763"):
                    tolerance = .0012  # max |dz| = 0.001099 during the dive
                for f, measured in game.items():
                    for x, y in zip(rows[f][:6], measured):
                        self.assertAlmostEqual(x, y, delta=tolerance, msg=f"F{f}")
                if jump:
                    self.assertEqual(next(f for f in rows if f > 600 and ACTIONS[int(rows[f][6])] == "TJ"), jump)
                if landing:
                    throw, bounce, wall, kick, dive, end = edge[name]
                    self.assertEqual(list(game), list(range(299, end+1)))
                    self.assertEqual(max(rows), end)
                    self.assertEqual(rows[throw][8], 3)  # Triple Throw
                    for f, action in ((throw, "CT"), (bounce, "CatchBounce"), (wall, "WallSlide"),
                                      (kick, "WallJump"), (dive, "Dive")):
                        self.assertNotEqual(ACTIONS[int(rows[f-1][6])], action)
                        self.assertEqual(ACTIONS[int(rows[f][6])], action)
                    self.assertAlmostEqual(rows[kick][4], 22.05, delta=.001)
                elif name == "overhang":
                    self.assertEqual(ACTIONS[int(rows[728][6])], "WallSlide")
                    self.assertEqual(ACTIONS[int(rows[729][6])], "WallJump")
                    self.assertAlmostEqual(rows[729][4], -.95, delta=.001)

    def test_cascade_goal(self):
        """The second dive (F806), its Roll and the goal sensor (F911) of the 10.24 run, from the measured halt."""
        import csv
        from .course import Course

        race = Course(EXAMPLES / "course_cascade_goal.json")
        folder = EXAMPLES / "cloud_run"
        with (folder / "goal912.csv").open() as source:
            game = {int(r["frame"]): r for r in csv.DictReader(source)}
        states, why = race.replay(race.pads(folder / "goal912.tsv"))
        self.assertEqual(why, "ok")
        self.assertEqual(race.frame+len(states), 912)
        self.assertEqual([float(game[912][k]) for k in ("vx", "vy", "vz")], [0]*3)
        for f, row in enumerate(states, race.frame+1):
            for x, k in zip(row[:3], "xyz"):  # the lean and the exact facing at F805 were not recorded
                self.assertAlmostEqual(x, float(game[f][k]), delta=3.1, msg=f"F{f}")

    def test_cloud_from_input(self):
        """Roll, Spinthrow, the cloud Cappy calls up, SJ, landing on it: Cascade, from F399 by input alone. The frame of the
        hit is the one before the measured appearance. Mario's lean at F399 was not recorded and is taken from the floor."""
        import csv
        import sys
        from .course import Course

        folder = EXAMPLES.parents[2] / "research/kfr-cascade/cloud"
        sys.path.insert(0, str(folder))
        try:
            from inputs import build
        finally:
            sys.path.remove(str(folder))
        race = Course(EXAMPLES / "course_cascade_cloud.json")
        with (folder / "watch.csv").open() as source:
            watch = {}
            for r in csv.DictReader(source):
                watch.setdefault(r["run"], {})[int(r["frame"])] = [float(r[k]) for k in "xyz"]
        for name, hit, jump, last, error in (("m417", 451, 473, 0, 0), ("m418", 451, None, 0, 0), ("m419", 452, None, 540, .5),
                                             ("m420", 452, None, 540, .5), ("p147", 459, None, 0, 0),
                                             ("p154", 451, 473, 540, 1), ("p157", 451, 473, 540, .1)):
            with self.subTest(name=name):
                lines = [line for line in build(name).splitlines() if not line.startswith("$")]
                pads = [*window(lines, race.frame+1, 540, 225.5)]
                states, _ = race.replay(pads)
                rows = dict(enumerate(states, race.frame+1))
                self.assertEqual(next(f for f in rows if rows[f][9] == 7), hit)  # Cappy rebounds
                self.assertEqual(next((f for f in rows if ACTIONS[int(rows[f][6])] == "TJ"), None), jump)
                for f in range(race.frame+1, last+1):
                    if f in watch[name]:
                        for x, y in zip(rows[f][:3], watch[name][f]):
                            self.assertAlmostEqual(x, y, delta=error, msg=f"F{f}")

    def test_ledge_stops(self):
        """Falling at a wall whose top is near may end on the ledge. Lower on a cliff Mario slides."""
        import math
        from .course import Course
        from .inputs import Pad
        from .sim import simulate

        race = Course(EXAMPLES / "course_cascade.json", "roll")

        def fall(x, y, z, degrees):
            c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
            start = (x, y, z, 8*c, -5, 8*s, s, 0, c, 0, 1, 0, -c, 0, s, 0, 1, 0, 0, 0)
            pad = Pad(complex(c, s), raw=complex(c, s))
            return simulate(race.world, start, "Fall", [pad]*12, race.config, race.data)

        self.assertEqual(fall(8742.6, 922, 1370.1, 356)[1], "possible ledge grab")
        states, reason = fall(5466.4, 2610, -1494.1, 207.7)
        self.assertEqual(reason, "ok")
        self.assertEqual(ACTIONS[int(states[-1][6])], "WallSlide")

    def test_full_runs(self):
        """From the first roll to the goal with no measured state in between, the cutscene included."""
        from .route_check import full_runs

        counts = {'1681': 1049, '1681_repeat': 1100, '1683': 1100, '1683_t3': 1100, '1686': 1099, '1689': 1102}
        goals = {'1681': 1107, '1681_repeat': 1107, '1683': 1108, '1683_t3': 1108, '1686': 1109, '1689': 1111}
        for name, goal, correction, errors in full_runs():
            with self.subTest(name=name):
                self.assertEqual(goal, goals.pop(name))
                self.assertEqual(len(errors), counts[name])
                self.assertIn(goal, errors)
                self.assertEqual(max(max(e) for e in errors.values()), 0)
        self.assertFalse(goals)

    def test_native_matches(self):
        """The C++ replay, with the octree and with the search grid, equals the checked one."""
        from .cloud_check import REGION, segments

        for name, config, lines in segments():
            if config['events'] or config['controls']:
                continue
            expected = [(*s.values(), *s.air.matrix[2::3]) for s in replay(config, lines)]
            for region in (None, REGION):
                with self.subTest(run=name, region=region):
                    actual = run_native(config, lines, region=region)
                    self.assertEqual([row[:9] for row in actual], expected)

    def test_native_actions(self):
        """Dives, bounces off Cappy and a wall behind a switch, in C++."""
        from .tree_check import TSV, segments

        for name, config in segments():
            if config.get('support'):
                continue
            with TSV.open(encoding='utf-8-sig') as stream:
                lines = list(stream)
            expected = [(*s.values(), *s.air.matrix[2::3]) for s in replay(config, lines)]
            around = tuple(zip(*((min(a)-400, max(a)+400) for a in list(zip(*expected))[:3])))
            for region in (None, around):
                with self.subTest(segment=name, region=region):
                    self.assertEqual([row[:9] for row in run_native(config, lines, region=region)], expected)

    def test_random_batch(self):
        """Unusual contacts: the search grid must agree with the game's octree on all of them."""
        import numpy as np
        from .cloud_check import REGION, segments
        from .search import PROGRAM, Batch

        configs = {name: config for name, config, _ in segments()}
        batch = Batch([configs[name] for name in ('m417', 'm418', 'p154', 'p157')], 530, REGION)
        rng = np.random.default_rng(20261227)
        programs = np.zeros(800, PROGRAM)
        programs['seed'] = rng.integers(0, 4, 800)
        inputs = programs['inputs']
        inputs['frames'] = rng.integers(1, 14, (800, 12))
        inputs['angle'] = rng.integers(0, 360, (800, 12))
        inputs['jump'] = rng.random((800, 12)) < .6
        inputs['frames'][:400, 8:] = 0
        # The second half also changes action, and may fly out of the region.
        inputs['change'][400:, 4:] = np.where(rng.random((400, 8)) < .3, rng.integers(6, 13, (400, 8)), 0)
        inputs['jump'][:, 1:3], inputs['jump'][:, 3] = 0, 1
        fast, exact = batch.run(programs), batch.run(programs, octree=True)
        decided = fast['status'] == 0
        self.assertGreater(decided[:400].mean(), .97)
        self.assertGreater(decided[400:].mean(), .8)
        self.assertGreater((fast['wall'] > 0).sum(), 300)
        self.assertGreater((fast['launch'] > 0).sum(), 80)
        self.assertEqual(fast[decided].tobytes(), exact[decided].tobytes())

    def test_recorded_collider(self):
        from .collider_check import results

        total = 0
        for name, exact, calls in results():
            total += calls
            with self.subTest(trace=str(name)):
                self.assertEqual(exact, calls)
        self.assertGreaterEqual(total, 139)

    def test_pose_requires_right_handed_basis(self):
        from .cloud_check import segments

        _, config, lines = next(segments())
        config['pose'] = [-1., 0., 0., 0., 1., 0., 0., 0., 1.]
        with self.assertRaisesRegex(ValueError, 'right-handed'):
            list(replay(config, lines))
