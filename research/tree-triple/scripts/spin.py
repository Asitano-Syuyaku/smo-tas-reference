# spin.py 出力名 進行方向(世界角) 投げる向き(世界角) 後半 : u2(上投げRCまで成功)の続き。RC=606F。ジャンプ入力612F、607Fから 右/前/左 を1Fずつ回す
# 後半 = "F:キー+キー,F:キー" 例 "639:b,640:zl" (スティックは回し続ける)
import sys,os
sys.dont_write_bytecode=True
import tas
out,H,TH=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]);X={}
for q in (sys.argv[4].split(',') if len(sys.argv)>4 and sys.argv[4] else []):
    a,b=q.split(':')
    r=a.split('-');[X.setdefault(f,[]).extend(b.split('+')) for f in range(int(r[0]),int(r[-1])+1)]
RA,RZ=(int(z) for z in sys.argv[6].split('-')) if len(sys.argv)>6 else (0,-1)
GE=int(sys.argv[5]) if len(sys.argv)>5 else 606
ls=lambda w:'ls(%.4f)'%((w-90)%360);t=0;o=[]
for x in open('cand/u2.tsv').read().splitlines():
    p=x.split('\t')
    if not p[0].isdigit():o.append(x);continue
    n=int(p[0]);F=t+1-297
    if F>=606:break
    t+=n
    if n==1 and RA<=F<=RZ:x='\t'.join([z for z in p if not z.startswith('ls(')]+[ls([217-90,217,217+90][(F-RA)%3])]) # Roll中の先回し
    o.append(x)
for F in range(606,700):
    st=TH if F<=GE else [H-90,H,H+90][(F-GE-1)%3] # RC中(〜GE)は TH に固定して曲げ、その後に回す
    k=X.get(F,[])+(['b'] if F in(606,612) else [])
    if 607<=F<=611:k.append('y')
    o.append('1\t'+''.join(z+'\t' for z in dict.fromkeys(k))+ls(st))
o.append('30');open('cand/%s.tsv'%out,'w').write('\n'.join(o)+'\n')
r=tas.tas_build(os.path.abspath('cand/%s.tsv'%out));print(out,r['total_frames'],tas.tas_deploy(r['output'],name='tt_%s.stas'%out,overwrite=True)['bytes'])
