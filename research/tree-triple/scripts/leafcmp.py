import sys,math,struct;sys.path.insert(0,'.');from show import load
import numpy as np
f32=np.float32;SEED=int(sys.argv[1]) if len(sys.argv)>1 else 1
Q=load();A={v['tf']:v for v in Q[-2]};B={v['tf']:v for v in Q[-1]};F=[f for f in sorted(A) if f in B and f>=250 and A[f].get('l5') is not None and B[f].get('l5') is not None]
print('比べたF',F[0]-297,'〜',F[-1]-297,len(F));L=['l%d'%k for k in range(6)]
print('葉の角度が違うF',[f-297 for f in F if any(A[f][k]!=B[f][k] for k in L)][:10],' 位置が違うF',[f-297 for f in F if any(A[f][k]!=B[f][k] for k in 'xyz')][:10])
def mix(h):
    h&=0xffffffff;h^=h>>16;h=h*0x85ebca6b&0xffffffff;h^=h>>13;h=h*0xc2b2ae35&0xffffffff;return h^h>>16
key=mix((2908*73856093^1077*19349663^8166*83492791)&0xffffffff)
def draw(leaf,c):return (mix(SEED+key+((c*8+leaf)*0x9E3779B9&0xffffffff))>>9)/8388608
def sim(leaf,n):
    a=f32(0);v=f32(0);o=[]
    for c in range(n):
        v=f32(v+f32(a*f32(-.01)))
        if draw(leaf,c)<.05:v=f32(v+f32(-.05))
        a=f32(f32(a*f32(.92)));a=f32(v+a);o.append(float(a))
    return o
S=[sim(l,500) for l in range(6)]
# 動き始めのFを全葉共通の1つで探す
best=None
for st in range(120,260):
    e=0;n=0
    for f in F:
        c=f-297-st
        if 0<=f-297<=240:
            for l in range(6):e+=abs((S[l][c] if c>=0 else 0)-B[f][L[l]]);n+=1
    if best is None or e<best[0]:best=(e,st,n)
print('計算との合計差 %.6f'%best[0],'動き始め 転がり開始から',best[1],'F  比べた数',best[2])
c=lambda f:f-best[1]
for f in (180,200,220,240):print(f,'計算',[round(S[l][c(f)],4) for l in range(6)],'ゲーム',[round(B[f+297][k],4) for k in L] if f+297 in B else None)
