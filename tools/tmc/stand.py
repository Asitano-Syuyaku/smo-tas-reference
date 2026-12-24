# 助走なし(その場でスティックとAを同時に入れてFJ)
from gen3 import *; from model import *; import search_core as sc
F=32767
def flight(st,h,v,z,pl=None):
    N=air(st,h,v)
    for i in range(1,N+1):
        b=pl and pl[0]<=i-1<pl[0]+pl[1]; v=(v-pl[2] if v>0 else v-.5*pl[2]) if b else min(14.,v+.5); z-=v
    return N,v,z
def chain(z0,h1,h2,so=None,g1=0,g2=0,a=0):
    # その場のFJは1F遅れて跳び始め、holdも実質1F短い(実測)
    z=z0;v=0.;lag=0
    if a==0: v=.18;z-=v;lag=1;h1=max(1,h1-1)
    for i in range(1,a+1): v=sc.ground(v); z-=v
    n1,v,z=flight(1,h1,v,z)
    for _ in range(g1+1): v=sc.ground(v); z-=v
    n2,v,z=flight(2,h2,v,z,so)
    for _ in range(g2+1): v=sc.ground(v); z-=v
    k1=a;k2=k1+lag+1+n1+g1;k3=k2+1+n2+g2; return z,v,(k1,k2,k3)
def events(ks,h,so=None):
    ev={0:([],F)}
    for k,x in zip(ks,h): ev[k]=([0],F); ev[k+x]=([],F)
    if so:
        A,K,R=so; k2=ks[1]
        for k in range(k2+A,k2+A+K): ev[k]=([0] if k-k2<h[1] else [],-int(F*R))
        ev[k2+A+K]=([0] if A+K<h[1] else [],F)
    return ev
if __name__=='__main__':
    T=[]
    for h1,h2,so,g1,g2 in((1,1,None,0,0),(1,1,None,0,1),(1,2,None,0,0),(2,1,None,0,0),(2,2,None,0,0),(1,3,None,0,0),(3,1,None,0,0),(1,1,None,2,0),(1,1,(4,3,1.),0,0),(1,1,(4,8,1.),0,0),(4,4,None,0,0),(2,3,(4,2,1.),0,0)):
        z,v,ks=chain(1800.,h1,h2,so,g1,g2); ev=events(ks,(h1,h2,3),so)
        T.append(dict(z0=1800,y=2325,ev=[(k,*w) for k,w in sorted(ev.items())],n=ks[2]+6,sp=4,k=ks,f=None,s=so,h=(h1,h2,g1,g2),zT=round(z,1),v=v))
    make('lab_st3',T,ax='y',settle=30)
