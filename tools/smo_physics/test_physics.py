"""Regression checks against independent yuzu watch frames."""
import json
from pathlib import Path
import unittest

from .inputs import read_trace
from .replay import compare, replay

EXAMPLES = Path(__file__).resolve().parent / 'examples'


def scenario(name):
    return json.loads((EXAMPLES / (name + '.json')).read_text())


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


class CloudTests(unittest.TestCase):
    def test_sj_segments(self):
        from .cloud_check import results

        # Permit only the unresolved suffixes. Earlier divergence is a failure.
        contacts = {
            'new-m417-1-126': (474, 474),
            'new-p157-2-154': (472, 473),
            'new-v135-2-149': (467, 468),
        }
        frames = yaw_frames = runs = 0
        for name, result in results():
            runs += 1
            frames += result['compared']
            yaw_frames += result['yaw_compared']
            with self.subTest(run=name):
                self.assertEqual(result['missing'], 0)
                for key, earliest in zip(('position', 'velocity'), contacts.get(name, (None, None))):
                    first = result[key+'_first']
                    if first is not None:
                        self.assertIsNotNone(earliest, result)
                        self.assertGreaterEqual(first, earliest, result)
                if name in ('m420', 'new-m420-2-137'):
                    self.assertLessEqual(result['yaw_max'], .000214)
                else:
                    self.assertEqual(result['yaw_exact'], result['yaw_compared'], result)
        self.assertEqual((runs, frames, yaw_frames), (25, 1053, 1017))

    def test_pose_requires_right_handed_basis(self):
        from .cloud_check import segments

        _, config, lines = next(segments())
        config['pose'] = [-1., 0., 0., 0., 1., 0., 0., 0., 1.]
        with self.assertRaisesRegex(ValueError, 'right-handed'):
            list(replay(config, lines))
