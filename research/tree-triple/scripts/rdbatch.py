# つないだ台本の記録を試験ごとに分けて CSV にし、状態の変わり目を出す。rdbatch.py 名前 [最初のF]
import sys,os,csv,math,json,struct
D='data/';n=sys.argv[1];f0=int(sys.argv[2]) if len(sys.argv)>2 else 320
Q=[{}];last=0
for l in open('tt_%s.jsonl'%n):
    v=json.loads(l)['values'];t=v.get('tf') or 0
    if t and t<last-5:Q.append({})
    if t and v.get('vx') is not None:Q[-1][t]=v;last=t
T=sum(int(l.split()[0]) for l in open(D+n+'.tsv') if l.split() and l.split()[0].isdigit())
R=[q for q in Q if len(q)>50 and abs(max(q)-T)<=40][-1]      # 台本の長さと合う、最後の再生を使う(古い記録が混ざるため)
ix=[l.rstrip('\n').split('\t') for l in open(D+n+'.idx')];off=[int(a) for a,_ in ix]+[10**9]
nm=lambda v:struct.pack('<Q',int(v)).split(b'\0')[0].decode('latin1');K='x y z vx vy vz ang l0 l1 l2 l3 l4 l5'.split()
b={int(r['f']):r for r in csv.DictReader(open(os.path.dirname(os.path.abspath(__file__))+'/../tt_h24_cliff.csv'))}
w=csv.writer(open(D+n+'.csv','w'),lineterminator='\n');w.writerow(['trial','f']+K+['state'])
for i,(o,lab) in enumerate(ix):
    q={t-off[i]-297:v for t,v in R.items() if off[i]<t<=off[i+1]};p=None
    e=[math.dist([q[f][k] for k in 'xyz'],[float(b[f][k]) for k in 'xyz']) for f in b if f in q and f<=276]
    print('##',i,lab,'| 276Fまでの基準との差 最大%.3f'%(max(e) if e else -1),'葉の開始',next((f for f in sorted(q) if f>100 and q[f]['l1']),None))
    for f in sorted(q):
        v=q[f];s=nm(v['st'])
        if f>=-30:w.writerow([i,f]+[repr(v[k]) for k in K]+[s])
        if f>=f0 and p and (s!=p[1] or v['vy']>p[0]['vy']+3):print('  ',f,s,'(%.1f,%.1f,%.1f)'%(v['x'],v['y'],v['z']),'h%.2f vy%.2f 向き%.1f'%(math.hypot(v['vx'],v['vz']),v['vy'],v['ang']))
        p=(v,s)
