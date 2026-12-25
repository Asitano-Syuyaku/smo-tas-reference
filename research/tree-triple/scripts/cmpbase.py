# 記録(tt.jsonl)の最後の再生を、基準CSVと320Fまで比べ、以降の状態の変わり目を出す。cmpbase.py [記録]
import sys,csv,math;sys.path.insert(0,__file__.rsplit('/',1)[0]);from show import load
P=sys.argv[1] if len(sys.argv)>1 else 'tt.jsonl'
N=int(sys.argv[2]) if len(sys.argv)>2 else 0      # 最後のN本だけ
for q in load(P)[-N:]:
    q={v['tf']-297:v for v in q if v.get('vx') is not None};b={int(r['f']):r for r in csv.DictReader(open('tt_tj_vc.csv'))}
    e=[(math.dist([q[f][k] for k in 'xyz'],[float(b[f][k]) for k in 'xyz']),f) for f in b if f in q]
    print('基準との差 最大%.4f'%max(e)[0] if e else 'なし','比べたF',len(e),'葉の開始',next((f for f in sorted(q) if f>100 and q[f]['l1']),None));p=None
    for f in sorted(q):
        v=q[f]
        if f>=(int(sys.argv[3]) if len(sys.argv)>3 else 318) and (p is None or v['s']!=p['s'] or v['vy']>p['vy']+3 or f%20==0):print(f,v['s'],'(%.1f,%.1f,%.1f)'%(v['x'],v['y'],v['z']),'h%.2f vy%.2f 向き%.1f'%(math.hypot(v['vx'],v['vz']),v['vy'],v['ang']))
        p=v
