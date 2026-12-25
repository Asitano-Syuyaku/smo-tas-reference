# capvar.py 元 出力 カメラ(none|角度:開始F:終了F[,角度:開始F:終了F]) Yを離すF(0=そのまま) : カメラとYホールドだけを変え、最後に L でカメラを戻して帽子を確認できるようにする
import sys,os
src,out,cam,Y=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4])
RB=[int(x) for x in sys.argv[5].split(',')] if len(sys.argv)>5 else [] # Rボタンを押すF
C=[] if cam=='none' else [(a,int(b),int(c)) for a,b,c in (x.split(':') for x in cam.split(','))]
t=0;o=[]
for l in open('cand/%s.tsv'%src):
    l=l.rstrip('\n');p=l.split('\t')
    if not p[0].isdigit():o.append(l);continue
    n=int(p[0]);f=t+1-297;t+=n
    if n!=1:
        if f<100:o.append(l)
        continue
    c=[x for x in p[1:] if not x.startswith('rs(')]
    if Y and Y<=f<=567:c=[x for x in c if x!='y']
    c+=['rs(%s)'%a for a,b,e in C if b<=f<=e]
    if f==1:o.append('/speed 4') # SPEED: 前半だけ4倍速
    if f==226:o.append('/speed 1')
    if f in RB:c.insert(0,'r')
    o.append('1\t'+'\t'.join(c))
o+=['40','1\tl','45'];open('cand/%s.tsv'%out,'w').write('\n'.join(o)+'\n')
P='cand/%s.pred'%src
if os.path.exists(P):open('cand/%s.pred'%out,'w').write(open(P).read())
sys.dont_write_bytecode=True
import tas
r=tas.tas_build(os.path.abspath('cand/%s.tsv'%out));print(out,r['total_frames'],tas.tas_deploy(r['output'],name='tt_%s.stas'%out,overwrite=True)['bytes'])
