# 使い方: pre.py 名前 K  → 直前の再生(tt.jsonl)から、K F目までの入力と実測を固定する pre.txt を作る
import sys;sys.path.insert(0,'.');from show import load
n,K=sys.argv[1],int(sys.argv[2]);S=[l.strip().split(',') for l in open(n+'.pred.csv')][:K];f=int(S[-1][0]);v={x['tf']:x for x in load()[-1]}[f]
open('pre.txt','w').write('%d 1\n'%K+'\n'.join(' '.join(r[1:6]) for r in S)+'\n'+' '.join(repr(v[k]) for k in('x','y','z','vx','vy','vz','ang'))+'\n')
print(K,f,v['s'],[round(v[k],1) for k in('x','y','z','vx','vy','vz','ang')],'計算',S[-1][6:10])
