#!/usr/bin/env python3
"""Independent synthetic prism fixture; optionally exercise the user's local cache, too."""
from pathlib import Path
import argparse
import math
import os
import struct
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[1]
def fixture(path):
    k=math.sqrt(.5)
    def rec(f,y):
        return struct.pack("<16f2I",0,y,0,0,1,0,-1,0,0,0,0,-1,k,0,k,10*k,f,7)
    def obj(i,n,offset,c,s):
        return struct.pack("<2I5f",i,n,*offset,c,s)
    path.write_bytes(b"KFRKCL1\0"+struct.pack("<I",2)+obj(0,2,(0,0,0),1,0)
                     +rec(104,0)+rec(3,-1)+obj(1,1,(20,4,0),0,1)+rec(104,0))
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--course-cache",type=Path)
    args=parser.parse_args()
    with tempfile.TemporaryDirectory() as d:
        d=Path(d);exe=d/"geometry_test"
        subprocess.run([os.environ.get("CXX","c++"),"-O2","-std=c++17","-ffp-contract=off",
                        "-I"+str(ROOT/"src"),str(ROOT/"test/geometry_test.cpp"),"-o",str(exe)],check=True)
        f=d/"synthetic.kclcache";fixture(f)
        subprocess.run([str(exe),"synthetic",str(f)],check=True)
        bad=d/"short.kclcache";bad.write_bytes(f.read_bytes()[:-1])
        assert subprocess.run([str(exe),"synthetic",str(bad)],capture_output=True).returncode!=0
        if args.course_cache:subprocess.run([str(exe),"course",str(args.course_cache)],check=True)
if __name__=="__main__":main()

