import json,struct,math,sys
def load(p='tt.jsonl'):
    R=[json.loads(l) for l in open(p)];R=[r for r in R if len(r['values'])>=6 and r['values'].get('x') is not None and r['values'].get('tf')]
    nm=lambda v:struct.pack('<Q',int(v)).split(b'\0')[0].decode('latin1');out={}
    # 最後の再生だけ: tf が減った所で区切る
    runs=[[]]
    for r in R:
        if runs[-1] and r['values']['tf']<runs[-1][-1]['values']['tf']:runs.append([])
        runs[-1].append(r)
    return [[dict(v['values'],s=nm(v['values']['st'])) for v in q] for q in runs if len(q)>50]
if __name__=='__main__':
    a,b,step=int(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3]);Q=load();print('再生',len(Q),[len(q) for q in Q]);p=None
    for v in Q[-1]:
        if a<=v['tf']<=b and (v['tf']%step==0 or (p and p['s']!=v['s'])):
            print(v['tf'],v['s'],'(%.0f,%.1f,%.0f)'%(v['x'],v['y'],v['z']),'向き%.0f'%v['ang'],'h%.1f vy%.1f 進行%.0f'%(math.hypot(v['x']-p['x'],v['z']-p['z']),v['y']-p['y'],math.degrees(math.atan2(v['x']-p['x'],v['z']-p['z']))%360) if p else '')
        p=v
