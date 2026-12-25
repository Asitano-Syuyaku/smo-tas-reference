import sys,math;sys.path.insert(0,'.');from show import load
S=[l.strip().split(',') for l in open(sys.argv[1]+'.pred.csv')];q={v['tf']:v for v in load()[-1]};last=None;big=0
for r in S:
    f=int(r[0]);v=q.get(f)
    if not v:continue
    p=[float(x) for x in r[6:9]];d=math.dist(p,(v['x'],v['y'],v['z']));gs=v['s'];ch=(r[9],gs)!=last
    if ch or f%25==0 or (d>3 and not big):print(f-297,'誤差%.1f'%d,'計算(%.0f,%.0f,%.0f)%s%s'%(*p,r[9],r[10]),'ゲーム(%.0f,%.0f,%.0f)%s'%(v['x'],v['y'],v['z'],gs));big=big or d>3
    last=(r[9],gs)
e=max(q);print('再生の最後',e,q[e]['s'],'木に最も近い',min((round(math.hypot(v['x']-2850,v['z']-8140)),t-297,round(v['y'])) for t,v in q.items() if t>400))
