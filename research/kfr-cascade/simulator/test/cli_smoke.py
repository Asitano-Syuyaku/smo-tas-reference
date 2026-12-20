#!/usr/bin/env python3
"""Bounded CLI exercise, not a game-physics acceptance pass."""
import argparse
import csv
from pathlib import Path
import subprocess
import tempfile

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--binary", default="kfr_sim", type=Path)
    p.add_argument("--mesh", required=True, type=Path)
    p.add_argument("--tsv", required=True, type=Path)
    a = p.parse_args()
    e, m, t = (str(x.resolve(strict=True)) for x in (a.binary,a.mesh,a.tsv))
    def invoke(mode,*args, pipe=None, ok=True):
        r = subprocess.run([e,mode,"--mesh",m,*map(str,args)],input=pipe,text=True,capture_output=True,timeout=60)
        assert (r.returncode == 0) == ok, (r.returncode,r.stdout,r.stderr)
        return r
    with tempfile.TemporaryDirectory(prefix="kfr_cli_smoke_") as d:
        p = Path(d)
        a, b = p/"once.csv", p/"batch.csv"
        invoke("replay","--tsv",t,"--out",a)
        invoke("batch",pipe=f"{t}\t{b}\n")
        assert a.read_bytes() == b.read_bytes(), "batch/replay mismatch"
        with a.open() as f:
            trace = list(csv.DictReader(f))
        assert [int(x["frame"]) for x in trace] == list(range(298,539))
        assert all(x["state"] and x["floor"] in {"0","1"} for x in trace)
        src = Path(t).read_bytes()
        bad = p/"bad.tsv"
        assert b"/absStick on" in src
        bad.write_bytes(src.replace(b"/absStick on", b"/absStick off", 1))
        invoke("replay","--tsv",bad,"--out",p/"must-not-exist.csv",ok=False)
        assert not (p/"must-not-exist.csv").exists()
        invoke("replay","--tsv",t,"--out",p/"short.csv","--end",412)
        with (p/"short.csv").open() as f:
            assert list(csv.DictReader(f))[-1]["frame"] == "412"
        invoke("batch",pipe="not-a-pair\n",ok=False)
        invoke("replay","--tsv",t,"--out",t,ok=False)
        assert Path(t).read_bytes() == src
    print("CLI smoke: replay, batch parity, frame bounds, bad switch/pair, source preservation PASS")
if __name__ == "__main__":
    main()
