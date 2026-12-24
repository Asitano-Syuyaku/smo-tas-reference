import sys,os
from gen3 import *
for n in sys.argv[1:]:
    for t,g in read('lab_'+n,os.path.join(os.getenv('SMO_LOGS','.'),n+'.jsonl')):
        sp=[k for k in sorted(g) if k>t['k3'] and g[k][3][:5]=='SpinC']
        if not sp or sp[0]+1 not in g: print(t['c'],t['t'],'なし',len(g)); continue
        k=sp[0]; print('CT',t['c'],'引いてから',t['t'],'Spin',k-t['k3'],'速度',round(g[k-1][1]-g[k][1],1) if k-1 in g else None,'dY',round(g[k+1][0]-g[k][0],1),'dZ',round(g[k+1][1]-g[k][1],1))
