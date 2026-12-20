"""RomFS なしで行える KFR の回帰チェック。"""
import gzip
import json
from pathlib import Path
import unittest
import numpy as np

from . import kfr, kfr_tsv


class KfrTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        path = Path(__file__).resolve().parents[2]/'research/kfr-cascade/trials.json.gz'
        cls.data = json.loads(gzip.decompress(path.read_bytes()))

    def test_tsv(self):
        row = dict(mode='measured-v19', sj=473, tj=479, switch=7, weight=.5,
                   heading=237.37)
        text = kfr_tsv.render(row, self.data['base8.tsv'], self.data['rc232.tsv'])
        prefix, frames = kfr_tsv.split_script(text)
        self.assertEqual(prefix, kfr_tsv.split_script(self.data['base8.tsv'])[0])
        self.assertEqual(frames[439], 'zl\tls(231.000000)')
        self.assertEqual([f for f in frames if f >= 470 and 'b' in frames[f].split()],
                         [473, *range(479, 487)])
        self.assertEqual(frames[522], 'zl\ty')
        self.assertRaises(ValueError, kfr_tsv.render, dict(row, mode='grid'), text, text)

    def test_race(self):
        race = {x['qtf']: x for x in self.data['race0.json']}
        self.assertEqual(race[298]['qtv'], -3)
        self.assertEqual(race[686]['qtv'], 25)
        self.assertAlmostEqual(np.hypot(race[522]['qtu'], race[522]['qtw']), 27.58, 2)

    def test_tj(self):
        # 十分に広い合成平面。8F押しの高さ曲線と着地Fを確認。
        flat = np.array([[[-5000., 1000, -5000], [6000, 1000, -5000], [0, 1000, 6000]]])
        pos = np.array([[0., 527., 0.], [0., 529., 0.], [10000., 527., 0.]])
        land, end, speed = kfr.triple(flat, pos, np.zeros(3), np.array([7, -7, 0]))
        np.testing.assert_array_equal(land, [40, 41, 0])
        self.assertTrue(np.all(end[:2, 1] == 1000))
        self.assertGreater(speed[0], 24)

    def test_sphere(self):
        tri = np.array([[[-100., 0, -100], [100, 0, -100], [0, 0, 100]]])
        mesh = tri, np.array([[0., 1., 0.]]), np.array([1])
        pos = np.array([[0., -12, 0], [0., 0, 0]])
        np.testing.assert_allclose(kfr.ball_fix(mesh, pos), [[0, 2, 0], [0, 0, 0]])
        depth, face, _ = kfr.floor_hits(mesh, pos, np.zeros(2))
        np.testing.assert_allclose(depth, [12, 0])
        np.testing.assert_array_equal(face, [1, -1])
