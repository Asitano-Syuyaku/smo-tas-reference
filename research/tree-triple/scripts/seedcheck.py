# 記録した葉の角度(接触前)を、seedからの計算と比べて、効いているseedと風の開始Fを出す。seedcheck.py 名前
import csv,os,sys,collections
import numpy as np
f32=np.float32;D='data/'
def mix(h):
    h&=0xffffffff;h^=h>>16;h=h*0x85ebca6b&0xffffffff;h^=h>>13;h=h*0xc2b2ae35&0xffffffff;return h^h>>16
def sim(seed,l,n=120):
    a=v=f32(0);o=[]
    for c in range(n):
        v=f32(v+f32(a*f32(-.01)))
        if (mix(seed+0xC8AFDC84+(c*8+l)*0x9E3779B9)>>9)/8388608<.05:v=f32(v+f32(-.05))
        a=f32(v+f32(a*f32(.92)));o.append(float(a))
    return o
R=collections.defaultdict(dict)
for r in csv.DictReader(open(D+sys.argv[1]+'.csv')):R[int(r['trial'])][int(r['f'])]=r
S={s:[sim(s,l) for l in range(6)] for s in(1,2,3)}
for t,q in R.items():
    F=[f for f in q if 150<=f<=235];b=[]
    for s in S:
        for st in range(145,180):
            e=[abs((S[s][l][f-st] if f>=st else 0)-float(q[f]['l%d'%l])) for f in F for l in range(6)]
            b.append((max(e) if e else 9,s,st,len(F)))
    print('試験',t,'最大差 %.6f seed %d 風の開始 %dF 比べたF %d'%min(b))
