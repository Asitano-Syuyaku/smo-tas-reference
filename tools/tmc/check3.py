import sys,os
from gen3 import *; from model import *
n=sys.argv[1]
for t,g in read('lab_'+n,os.path.join(os.getenv('SMO_LOGS','.'),n+'.jsonl')):
    if not g or max(g)<t['n']-20: print(t['key'],'未到達',len(g)); continue
    ks=sorted(g); k3=t['k3']; s0=g.get(-1) or g[ks[0]]
    tk=[(k,round(g[k][0],1),round(g[k][1],1),g[k][3][:4]) for k in ks if k3-3<=k<=k3+4]
    de=[k for k in ks if k>k3 and g[k][3]=='' and g[k][0]]; D=de[0] if de else None
    sp=[k for k in ks if k>k3 and g[k][3][:5]=='SpinC'][:1]; e=g[ks[-1]]
    b=[k for k in ks if D and k<D][-1:]; 
    print(t['key'],'予測',t['pred'],'→','★抜け' if D and e[1]<560 else '―','| 触れる 予測F',t['k3']+1+t['q'][0] if t['q'] else None,round(t['q'][2],1) if t['q'] else None,'実測',[(k,round(g[k][1],1)) for k in b],'取得',D,'演出中',(round(g[de[3]][0],1),round(g[de[3]][1],1)) if len(de)>3 else None,'開始',tuple(map(lambda q:round(q,1),s0[:2])),'踏切',t['zT'],tk[:3] if '-v' in sys.argv else '')
