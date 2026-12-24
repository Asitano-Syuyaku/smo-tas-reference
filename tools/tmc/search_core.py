# 足場の奥の端に近い START から立ち止まった状態で前へ入れ、a F目に FJ。全組み合わせを計算する
import csv,collections,json,sys
from model import *
START=1800.5
RUN=[0,.2,.38,.58,.79,1.01,1.24,1.47,1.72,1.98,2.24,2.51,2.79,3.09,3.38,3.69,4.01,4.34,4.67,5.02,5.37,5.73,6.1,6.48,6.87,7.27,7.67,8.09,8.51,8.94,9.38,9.83,10.29,10.76,11.24,11.72,12.22,12.72,13.23,13.75,14.]
def ground(s):  # 1F走った後の速度
    for a,b in zip(RUN,RUN[1:]):
        if s<b: return b if s<=a else min(14,b+(s-a))
    return 14.
def flight(stage,hold,s,z):
    n=air(stage,hold,s)
    for _ in range(n): s=min(14.,s+.5); z-=s
    return n,s,z

def plan(a,h1,h2,h3,p,g1=0,g2=0,start=START,dc=0,r=1.):
    """助走a F → 入力フレーム一式と予測。p=TJ踏切から何F目に引くか"""
    z=start;s=0
    for i in range(a+1): s=ground(s) if i else 0; z-=s
    n1,s,z=flight(1,h1,s,z)
    for _ in range(g1+1): s=ground(s); z-=s
    n2,s,z=flight(2,h2,s,z)
    for _ in range(g2+1): s=ground(s); z-=s
    k1=a; k2=k1+1+n1+g1; k3=k2+1+n2+g2
    q=tj(h3,p,z,s,r); F=32767
    ev={0:([],F)}
    for k,h in((k1,h1),(k2,h2),(k3,h3)): ev[k]=([0],F); ev[k+h]=([],F)
    if p is not None: ev[k3+p]=([],-int(F*r))
    c=(k3+q[0]-1+dc) if q else k3+32
    return dict(ev=ev,k3=k3,zT=round(z,1),s=s,q=q,ct=c,pred=clip(*q,p) if q and not dc else 0,key=[a,h1,h2,h3,p,g1,g2,dc],r=r)
