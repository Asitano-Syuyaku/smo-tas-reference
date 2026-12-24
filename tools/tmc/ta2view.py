import os,sys; from gen4 import *
o={}
for l in open(os.path.join(os.getenv('SMO_DATA','data'),'input/anyp-wooded-1.jsonl')):
    v=json.loads(l)['values']
    if 12130<=v['frame']<=12442: o[v['frame']]=v.get('z') or 0
for t,g in read('lab_'+sys.argv[1],os.path.join(os.getenv('SMO_LOGS','.'),sys.argv[1]+'.jsonl')):
    c=t['ct'];k3=t['k3'];ks=sorted(g)
    if not ks or max(ks)<t['end']-20: print('TJ',t['h3'],t['h'],t['s'],'未到達',len(ks)); continue
    bad=sum(abs(g[k][1]-o[k])>2 for k in ks if 12210<k<12440 and k in o)
    print('TJ%d'%t['h3'],'2段目',t['h'],'待ち',t['g'],'引き',t['s'],'踏切',t['zT'],'初動×' if bad>5 else '初動OK','★抜け' if g[ks[-1]][1]<560 else '―',[(k-k3-1,round(g[k][0],1),round(g[k][1],1),g[k][3][:4]) for k in ks if c<=k<=c+4],'終',round(g[ks[-1]][1],1))
