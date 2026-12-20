#!/usr/bin/env python3
"""Diagnostic only: localize the F476 error with pre-contact measured states.

This is NOT input-only validation. Seed from observed F474 or F475; for F476
infer v from two earlier velocities, yaw from the three preceding samples.
F476 labels/positions/rounded pushes enter scoring only, never the predictor.
"""
import argparse
import json
import math
import subprocess
from pathlib import Path
CASES=("base8","sj1","rc232","sj5","rc138","rcL")
def vec(s,keys):return tuple(s['qt'+k] for k in keys)
def add(a,b):return [x+y for x,y in zip(a,b)]
def sub(a,b):return [x-y for x,y in zip(a,b)]
def mul(a,t):return [x*t for x in a]
def norm(x):return math.sqrt(sum(i*i for i in x))
def unit(v):
    n=norm(v);return mul(v,1/n) if n else (0,1,0)
def up_toward_y(v,r):
    v=unit(v);a=math.acos(min(1,max(-1,v[1])))
    if a<1e-9:return(0,1,0)
    s=math.sin(a*(1-r))/math.sin(a);return(v[0]*s,math.cos(a*(1-r)),v[2]*s)
def probe(exe,mesh,rows,projected=False):
    data=''.join(' '.join(map(str,row))+'\n' for row in rows)
    proc=subprocess.run([str(exe),'projected-probe' if projected else 'probe',str(mesh)],input=data,text=True,capture_output=True,check=True)
    out=[list(map(float,x.split())) for x in proc.stdout.splitlines()]
    if len(out)!=len(rows):raise ValueError('truncated jumpfire probe')
    return out
def estimate_history(exe,mesh,data):
    # LOCALIZATION ONLY: geometry queries start at each observed
    # previous position and use observed movement through F475.
    # No measured F476 position/velocity/correction is fed to the probe.
    # Incoming up initially vertical before four ground updates. For
    # this diagnostic approximate tilt relaxation as a vector slerp.
    up=[[ (0.,1.,0.)] for _ in data]
    n=[(0.,1.,0.) for _ in data];counts=[0]*len(data)
    for f in range(469,476):
        rr=[]
        for i,d in enumerate(data):
            prev=up[i][-1]
            towards=n[i] if 470<=f<=473 else (0.,1.,0.)
            ang=math.acos(min(1,max(-1,sum(x*y for x,y in zip(prev,towards)))))
            curr=unit(add(mul(prev,math.sin(.85*ang)),mul(towards,math.sin(.15*ang)))) if ang>=1e-10 else prev
            up[i].append(curr)
            rr.append([*vec(d[f-1],'xyz'),*vec(d[f],'uvw'),d[f-1]['qta'],d[f]['qta'],*prev,*curr,counts[i]])
        out=probe(exe,mesh,rr,True)
        n=[r[9:12] if r[0] else (0.,1.,0.) for r in out];counts=[int(r[1]) for r in out]
    return up

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('mesh',type=Path);p.add_argument('trials',type=Path)
    p.add_argument('--grounded-seed',action='store_true',help='also test two hypothetical orientations inferred from pre-F476 observations; neither is an input-only acceptance run')
    a=p.parse_args();data=[{d['qtf']:d for d in json.loads((a.trials/(name+'.json')).read_text())} for name in CASES]
    # Physical hypothesis: surface normal of last ground displacement is a
    # noisy proxy for the root up; 0.15 relaxation then attempts to restore up.
    for orient in (('upright','last_displacement','four_contact_history') if a.grounded_seed else ('upright',)):
        tilted=orient!='upright'
        if orient=='four_contact_history':
            up=estimate_history(a.exe,a.mesh,data)
        ups=[]
        for i,d in enumerate(data):
            if orient=='four_contact_history':
                ups.append([up[i][-2],up[i][-1],up_toward_y(up[i][-1],.15)])
            elif tilted:
                ng=unit(sub(sub(vec(d[472],'xyz'),vec(d[471],'xyz')),vec(d[472],'uvw')))
                ups.append([up_toward_y(ng,1-.85**i) for i in (1,2,3)])
            else:ups.append([(0,1,0)]*3)
        def row(i,frame,start,c):
            d=data[i]; v=vec(d[475],'uvw') if frame==475 else add(vec(d[475],'uvw'),sub(vec(d[475],'uvw'),vec(d[474],'uvw')))
            old=d[frame-1]['qta'];new=d[475]['qta'] if frame==475 else old+2*(old-d[474]['qta'])-(d[474]['qta']-d[473]['qta'])
            return [*start,*v,old,new,*ups[i][frame-475],*ups[i][frame-474],c]
        lower=probe(a.exe,a.mesh,[row(i,475,vec(d[474],'xyz'),0) for i,d in enumerate(data)],orient=='four_contact_history')
        print('orientation=',orient)
        for mode in ('reset_after_F475','free_from_F474'):
            rows=[row(i,476,vec(d[475],'xyz') if mode=='reset_after_F475' else lower[i][3:6],1 if mode=='reset_after_F475' else int(lower[i][1])) for i,d in enumerate(data)]
            current=probe(a.exe,a.mesh,rows,orient=='four_contact_history')
            print(mode,'case face475 error475_u face476 ground476 run477_pred/observed expected/predicted_476_correction_magnitudes correction_vector_error')
            for i,d in enumerate(data):
                line=current[i];state=bool(line[17]);actual=b'Run' in int(d[477]['qts']).to_bytes(8,'little')
                incoming=vec(d[476],'uvw');observed=sub(sub(vec(d[476],'xyz'),vec(d[475],'xyz')),incoming)
                predicted=line[6:9];error=norm(sub(predicted,observed))
                f475=lower[i];e475=norm(sub(f475[3:6],vec(d[475],'xyz')))
                print(CASES[i],int(f475[2]),'%.5f'%e475,int(line[2]),bool(line[0]),f'{int(state)}/{int(actual)}',f'{norm(observed):.5f}/{norm(predicted):.5f}',f'{error:.5f}')
if __name__=='__main__':main()
