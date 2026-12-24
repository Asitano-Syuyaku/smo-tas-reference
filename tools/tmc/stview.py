import os,sys; from gen3 import *
FL=2312.75
for t,g in read('lab_'+sys.argv[1],os.path.join(os.getenv('SMO_LOGS','.'),sys.argv[1]+'.jsonl')):
    k1,k2,k3=t['k']; ks=sorted(g); a=[k for k in ks if k3+2<=k<=k3+5]
    if not a: print('記録なし',t['h'],len(ks)); continue
    a=a[0]; n=a-k3-1; y=g[a][0]-FL; w=25*min(n,3)+sum(25-i for i in range(1,n-2)); zt=g[a][1]+14*n
    sp=[(b,round((g[x][1]-g[b][1])/(b-x),2)) for x,b in zip(ks,ks[1:]) if x>=0 and b<=k2+4]
    print('FJ,SJ,待ち',t['h'],'引き',t['s'],'TJ' if abs(y-w)<1.5 else '×',round(y,1),w,'踏切Z 予測',t['zT'],'実測',round(zt,1),'FJの速度',sp)
