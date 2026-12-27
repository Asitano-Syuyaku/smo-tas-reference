"""小さい合成地形で各探索器をビルドして起動する。"""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "research/kfr-cascade/simulator/test"))
from test_geometry import fixture


class PortableSearch(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="sim test ")
        self.addCleanup(temp.cleanup)
        self.work = Path(temp.name)
        fixture(self.work / "demo mesh")

    def invoke(self, mode, *args, out="result", ok=True):
        proc = subprocess.run(
            [sys.executable, ROOT / "tools/sim_search.py", mode, "--mesh", "demo mesh",
             "--out", out, *args], cwd=self.work, capture_output=True, text=True,
            env=dict(os.environ, PRE="nonexistent", INIT="nonexistent"))
        self.assertEqual(proc.returncode == 0, ok, proc.stderr)
        dest = self.work / out
        self.assertEqual((dest / "summary.json").exists(), ok)
        return dest

    def test_tree(self):
        dest = self.invoke("tree", "--seconds", "0.1", "--count", "2", "--jobs", "2")
        scores = [float(r.split()[0]) for r in (dest/"ranked.txt").read_text().splitlines()]
        self.assertEqual(scores, sorted(scores))
        self.assertGreaterEqual(len(scores), 2)
        self.assertTrue((dest / "best.csv").read_text().startswith("298,"))
        self.assertEqual(json.loads((dest / "summary.json").read_text())["candidates"], len(scores))

    def test_kfr(self):
        dest = self.invoke("kfr", "--start", "3")
        self.assertTrue((dest / "run-3.txt").read_text().startswith("count 3 "))
        self.assertFalse((dest / "best.csv").exists())

    def test_roll(self):
        for mode in ("roll", "roll2"):
            with self.subTest(mode=mode):
                dest = self.invoke(mode, "--start", "31", "--smoke", out=mode)
                self.assertTrue((dest / "run-31.txt").read_text().startswith("count 31 16 "))

    def test_invalid(self):
        self.invoke("tree", "--seconds", "nan", ok=False)
        self.invoke("kfr", "--jobs", "0", ok=False)
        self.invoke("roll", "--start", "32", ok=False)
        self.invoke("tree", ok=False)  # 出力先の再利用は拒否


if __name__ == "__main__":
    unittest.main()
