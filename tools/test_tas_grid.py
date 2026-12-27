"""TAS 入力の列挙、採点、出力の回帰テスト。"""
import csv
from itertools import product
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parent


class GridTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="grid test ")
        self.addCleanup(temp.cleanup)
        self.work = Path(temp.name)
        (self.work / "base.tsv").write_bytes(
            b"\xef\xbb\xbf/absStick on\r\n{{f}}\t{{key}}\tls({{a}})\r\n1\tls({{a}})\r\n")
        (self.work / "axes.json").write_text('{"f":[1,2],"key":["b",""],"a":[15,20]}')
        (self.work / "runner.py").write_text(
            'import pathlib, sys\n'
            'line = pathlib.Path(sys.argv[1]).read_text().splitlines()[1]\n'
            'angle = int(line.split("(")[1].split(")")[0])\n'
            'state = "hit" if "b" in line else "miss"\n'
            'pathlib.Path(sys.argv[2]).write_text(f"state,x\\nmiss,99\\n{state},{angle}\\n")\n')
        self.run_args = ["--run", sys.executable, "runner.py", "{input}", "{csv}"]

    def grid(self, *args, ok=True):
        r = subprocess.run([sys.executable, TOOLS/"tas_grid.py", "base.tsv", "axes.json",
                            "--out", "out", *args], cwd=self.work, text=True, capture_output=True)
        self.assertEqual(r.returncode == 0, ok, r.stderr)
        return self.work / "out"

    def test_inputs(self):
        out = self.grid()
        self.assertEqual(len(list(out.glob("*.tsv"))), 8)
        self.assertEqual((out / "000007.tsv").read_bytes(),
                         b"\xef\xbb\xbf/absStick on\r\n2\t\tls(20)\r\n1\tls(20)\r\n")
        self.grid(ok=False)

    def test_ranking(self):
        out = self.grid("--jobs", "2", "--where", "state=hit", "--max", "x",
                        "--top", "2", *self.run_args)
        self.assertEqual(sorted(p.name for p in out.glob("*.tsv")),
                         ["rank-001-000001.tsv", "rank-002-000005.tsv"])
        with (out / "results.csv").open() as f:
            self.assertEqual([r["score"] for r in csv.DictReader(f)],
                             ["15.0", "20.0", "", ""] * 2)

    def test_no_matches(self):
        out = self.grid("--where", "state=skip", "--min", "x", *self.run_args)
        self.assertFalse(list(out.glob("*.tsv")))

    @unittest.skipUnless(os.environ.get("SMO_TEST_CL"), "optional OpenCL test")
    def test_gpu_bytes(self):
        import grid_opencl
        from tas_grid import SLOT
        device = None
        if os.environ["SMO_TEST_CL"] == "cpu":
            cl = grid_opencl.cl
            device = next(d for p in cl.get_platforms() for d in p.get_devices(cl.device_type.CPU))
        axes = {"angle": [0, -0.0, 1.0000000000000002, 1e-200],
                "key": ["", "b", "日本語"], "f": list(range(1, 701))}
        template = "\ufeff{{f}}\t{{key}}\tls({{angle}})\r\n1\tls({{angle}})\r\n"
        actual = grid_opencl.expand(template, SLOT, axes, device)
        for values, data in zip(product(*axes.values()), actual, strict=True):
            args = dict(zip(axes, values))
            self.assertEqual(data, SLOT.sub(lambda m: str(args[m[1]]), template).encode())

    def test_validation(self):
        self.assertFalse(self.grid("--budget", "7", ok=False).exists())
        (self.work / "axes.json").write_text('{"f":[1]}')
        self.assertFalse(self.grid(ok=False).exists())


if __name__ == "__main__":
    unittest.main()
