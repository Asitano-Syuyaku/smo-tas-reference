#!/usr/bin/env python3
"""Compare source-local KCL ray queries with the original world-triangle path.

This cross-check evaluates geometric queries on a static scene, not trajectories.
The two implementations intentionally differ on KCL's 0.01 edge allowance.
"""
import argparse
from pathlib import Path
import subprocess
import sys
import numpy as np

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("romfs",type=Path)
    p.add_argument("cache",type=Path)
    p.add_argument("probe",type=Path,help="geometry_test built from geometry_test.cpp")
    p.add_argument("--romfs-tools",type=Path,required=True)
    args=p.parse_args()
    sys.path.insert(0,str(args.romfs_tools.resolve()))
    import cascade,kfr
    mesh=kfr.rock_mesh(cascade.terrain(args.romfs))
    rng=np.random.default_rng(20261220)
    # Interior area, 0.4u margins at each crop edge, no BreakParts006 overlap.
    points=rng.uniform([10000.4,2250.4],[10459.6,2679.6],(512,2))
    rays=[(x,650,z,0,-240,0) for x,z in points]
    text="".join(" ".join(map(str,r))+"\n" for r in rays)
    output=subprocess.check_output([str(args.probe.resolve()),"probe",str(args.cache)],input=text,text=True).splitlines()
    if len(output)!=len(rays):raise RuntimeError("wrong row count")
    matches=misses=0;bad=[];delta=[]
    for (x,z),line in zip(points,output):
        base=cascade.raycast(mesh,np.array([x,650.,z]),[0,-1,0],240)
        if base is None and line=="none":misses+=1;continue
        f=line.split()
        if base is None or line=="none" or base[0]!=int(f[0]) or int(f[1])!=0:
            bad.append((x,z,base[0] if base is not None else "none",f[0]));continue
        matches+=1;delta.append(abs(float(f[4])-float(base[1][1])))
    print(f"same face: {matches}; both miss: {misses}; differing hit: {len(bad)}; "
          f"max height delta (same face): {max(delta,default=0):.7f} u")
    for row in bad[:10]:print("  differing geometry:",*row)
    if not matches or bad or max(delta,default=0)>.01:
        raise SystemExit("geometry comparison requires examination (not a gameplay result)")
if __name__=="__main__":main()

