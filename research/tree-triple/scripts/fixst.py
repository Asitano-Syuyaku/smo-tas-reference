# fixst.py 元の名前 出力名 Yを離すF motionのF : 台本はそのままで、TJ以降のYホールドとSTのmotionだけを後付けで変える(予測は元のものを使う)
import sys,os,shutil
src,out,R,M=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4])
A='al(3;3;0)\tgl(0;0;0;-3;-3;0)';t=0;o=[]
for l in open('cand/%s.tsv'%src):
    l=l.rstrip('\n');p=l.split('\t')
    if not p[0].isdigit():o.append(l);continue
    n=int(p[0]);f=t+1-297;t+=n
    if not(n==1 and 240<=f<=M+1):o.append(l);continue
    c=[x for x in p[1:] if x!='y' and not x.startswith(('al(','gl('))]
    if f<R:c.insert(0,'y')
    if f==M:c.insert(0,A)
    o.append('1\t'+'\t'.join(c))
open('cand/%s.tsv'%out,'w').write('\n'.join(o)+'\n')
for e in('pred','txt'):shutil.copy('cand/%s.%s'%(src,e),'cand/%s.%s'%(out,e))
sys.dont_write_bytecode=True
import tas
r=tas.tas_build(os.path.abspath('cand/%s.tsv'%out));print(out,r['total_frames'],tas.tas_deploy(r['output'],name='tt_%s.stas'%out,overwrite=True)['bytes'])
