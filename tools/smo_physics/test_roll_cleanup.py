import contextlib
import io
from pathlib import Path
from types import SimpleNamespace
import unittest

from .course import Course
from .inputs import window
from .roll_cleanup import ROLL, compact, render, simplify, watch_air
from .romfs import root

DATA = Path(__file__).parent/'examples'


class RollCleanupTests(unittest.TestCase):
    def test_precision(self):
        for t in ('ls(110.1503878)', 'ls(0.11;180.3012301)', 'ls(89.99999)', 'lsx(10;20)'):
            def raw(stick):
                return next(window(['1\t'+stick], 1, 1, 180)).raw
            self.assertEqual(raw(t), raw(compact(t)))
        self.assertEqual(compact('ls(110.1503878)'), 'ls(110.15)')
        # 0.4476 gives (32766,255) and 0.4477 gives (32765,256).
        self.assertEqual(compact('ls(0.44764)'), 'ls(0.44764)')

    def test_split_and_merge(self):
        text = '\ufeff/absStick on\r\n3\tzl\tls(60)\trs(10)\r\n// test\r\n1\ty\n1\ty'
        edits = {2: '', 4: 'ls(0)', 5: 'ls(0)'}
        self.assertEqual(render(text, edits), '\ufeff/absStick on\r\n1\tzl\tls(60)\trs(10)\r\n'
                         '1\tzl\trs(10)\r\n1\tzl\tls(60)\trs(10)\r\n// test\r\n2\ty\tls(0)')

    def test_late_divergence(self):
        # A timer change after landing must reject both a hold and neutral.
        source = '1\n1\tls(10)\n1\tls(20)\n1\tls(30)\n1\tls(10)\n1\n'
        course = SimpleNamespace(spec={'camera_yaw': 180}, frame=0, offset=1, end=5)
        def replay(pads, detail):
            rows = [(0,)*6+(ROLL, 0, i >= 3) for i in range(5)]
            rows[-1] = (0,)*6+(ROLL, int(pads[0].raw == pads[1].raw or pads[1].raw == 0), True)
            return rows, 'ok'
        course.replay = replay
        with contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(simplify(course, source), source)
        course.replay = lambda pads, detail: ([], 'wall')
        with self.assertRaisesRegex(ValueError, 'unsupported F1'):
            simplify(course, source)

    @unittest.skipUnless(root(), 'needs a local RomFS')
    def test_goal909(self):
        original = DATA/'cloud_run/goal909.tsv'
        recorded = original.with_suffix('.csv')
        clean = DATA/'cloud_run/goal909-clean.tsv'
        text = original.read_text()
        for config, start, end in [('cloud_run', 'default', 763), ('goal909', 'default', 861),
                                   ('goal909', 'rock_roll', 909)]:
            course = Course(DATA/f'course_cascade_{config}.json', start)
            with contextlib.redirect_stderr(io.StringIO()):
                text = simplify(course, text, end, recorded)
            before = course.replay(course.pads(original, end), detail=True)
            after = course.replay(course.pads(clean, end), detail=True)
            self.assertEqual(before, after)
            self.assertEqual((len(after[0]), after[1]), (end-course.frame, 'ok'))
        self.assertEqual(after[0][-1][3:6], (0, 0, 0))
        self.assertEqual(text, clean.read_text())
        a, b = [list(window(f.read_text().splitlines(), 1, 944, 180)) for f in (original, clean)]
        changed = {f for f, (u, v) in enumerate(zip(a, b), 1) if u.raw != v.raw}
        self.assertEqual(len(changed), 81)
        self.assertTrue(changed <= watch_air(recorded))
        self.assertTrue(all((u.buttons, u.motion) == (v.buttons, v.motion) for u, v in zip(a, b)))
        self.assertEqual([sum(u.raw != v.raw for u, v in zip(p, p[1:])) for p in (a, b)], [304, 257])
