#!/usr/bin/env python3
"""Build a tiny synthetic plane to exercise swept collision; no game data needed."""
import argparse
import math
from pathlib import Path
import struct
import subprocess
import tempfile
ROOT=Path(__file__).resolve().parents[1]
def floor(p, lip=False):
    k=math.sqrt(.5)
    p.write_bytes(b"KFRKCL1\0"+struct.pack("<I2I5f",1,0,1+int(lip),0,0,0,1,0)
                  +struct.pack("<16f2I",0,0,0,0,1,0,-1,0,0,0,0,-1,k,0,k,1000*k,17,7)
                  + (struct.pack("<16f2I",0,0,0,-1,0,0,0,1,0,0,0,-1,0,-k,k,1000*k,18,7) if lip else b""))
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument("--exe",type=Path)
    a=parser.parse_args()
    with tempfile.TemporaryDirectory() as d:
        t=Path(d);exe=a.exe
        if exe is None:
            exe=t/"jumpfire_test"
            subprocess.run(["c++","-std=c++17","-O2","-ffp-contract=off","-I",str(ROOT/"src"),str(ROOT/"test/jumpfire_test.cpp"),str(ROOT/"src/jumpfire.cpp"),"-o",str(exe)],check=True)
        p=t/"floor.kclcache";floor(p);subprocess.run([str(exe.resolve()),"synthetic",str(p)],check=True)
        floor(p,lip=True)
        subprocess.run([str(exe.resolve()),"lip",str(p)],check=True)
if __name__=="__main__":main()
