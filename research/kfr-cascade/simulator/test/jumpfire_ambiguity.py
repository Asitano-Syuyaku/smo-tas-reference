#!/usr/bin/env python3
"""Sensitivity diagnostic, never a fit/search backend: vary only unobserved tilt.
Return both F476 outcomes, if possible, with identical *binary32* F475 XYZ
and the same observed facing/velocity. No F476 sample, outcome, or input search.
The trial set comes from caller paths; no tuning by name or pass/fail label.
"""
import argparse
import json
import math
from pathlib import Path
import struct
from jumpfire_localize import add,sub,unit,vec,up_toward_y,probe,estimate_history
def bits(v):
    return struct.pack("<3f",*v)
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("exe",type=Path);p.add_argument("mesh",type=Path)
    p.add_argument("files",nargs="+",type=Path,help="trial JSON files with F468–475 samples")
    args=p.parse_args()
    # Drop all later fields before passing anything to either diagnostic.
    dataset=[{r['qtf']:r for r in json.loads(f.read_text()) if 468<=int(r['qtf'])<=475} for f in args.files]
    history=estimate_history(args.exe,args.mesh,dataset)
    print("case grid bit_exact_F475 misses hits")
    for file,d,h in zip(args.files,dataset,history):
        # Center the grid on four observed contacts. Quantize centers just for
        # reproducibility; same grid in both tilt dimensions for every trial.
        # Half-width 0.001125 slope/axis = ~0.092 degrees at opposite corner.
        x0,z0=round(h[-1][0],5),round(h[-1][2],5)
        grid=[unit([x0+i*.000025,1,z0+j*.000025]) for i in range(-45,46) for j in range(-45,46)]
        rows475=[[ *vec(d[474],'xyz'),*vec(d[475],'uvw'),d[474]['qta'],d[475]['qta'],
                   *up_toward_y(u,1-1/.85),*u,0] for u in grid]
        lower=probe(args.exe,args.mesh,rows475,True);target=bits(vec(d[475],'xyz'))
        # Do NOT pick the "closest" result; accept all and only identical XYZ.
        same=[(u,r) for u,r in zip(grid,lower) if bits(r[3:6])==target and r[0]]
        v=add(vec(d[475],'uvw'),sub(vec(d[475],'uvw'),vec(d[474],'uvw')))
        a=d[475]['qta'];a476=a+2*(a-d[474]['qta'])-(d[474]['qta']-d[473]['qta'])
        rows476=[[*r[3:6],*v,a,a476,*u,*up_toward_y(u,.15),int(r[1])] for u,r in same]
        upper=probe(args.exe,args.mesh,rows476,True) if rows476 else []
        hits=sum(int(r[17]) for r in upper)
        print(file.stem,len(grid),len(same),len(same)-hits,hits,flush=True)
if __name__=="__main__":main()
