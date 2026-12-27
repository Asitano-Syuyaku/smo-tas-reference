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
