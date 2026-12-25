# midtsv.py 出力名 "midの結果1行" [元=lefta] : 着地後の計算結果を台本にする(RC=下投げ、カメラは F345〜520 に右スティック斜め上)
import sys,os,subprocess
out,line=sys.argv[1],sys.argv[2];src=sys.argv[3] if len(sys.argv)>3 else 'lefta'
rd=lambda p:open(p).read().strip()
o=subprocess.run(['./mid','../lost_tree.kcl','pool3.txt',rd('cand/s382a.txt'),rd('cand/land382l.txt'),'dump',line],capture_output=True,text=True,check=True).stdout.splitlines()
print(o[0]);open('cand/%s.pred'%out,'w').write('\n'.join(o)+'\n')
R=[x.split()[1:] for x in o if x.startswith('R ')]
DT='al(0;3;0)\tgl(0;0;0;2;0;0)\tar(0;3;0)\tgr(0;0;0;2;0;0)\t';RB='ar(0;3;0)\tgr(0;0;0;-3;0;0)\t'
f0=int(R[0][0]);t=0;T=[]
for l in open('cand/%s.tsv'%src):
    l=l.rstrip('\n');p=l.split('\t')
    if not p[0].isdigit():T.append(l);continue
    n=int(p[0]);f=t+1-297;t+=n
    if f>=f0:break
    T.append(l+('\trs(135)' if n==1 and 345<=f<=520 else ''))
for i,r in enumerate(R):
    f,zl,y,b,sh,_,ang=r[:7];rc=sh=='1' and i+1<len(R) and R[i+1][3]=='1' and R[i+1][1]=='0'
    T.append('1\t'+''.join(k+'\t' for k,v in(('zl',zl),('b',b),('y',y)) if v=='1')+(DT if rc else RB if sh=='1' else '')+'ls(%s)'%ang+('\trs(135)' if 345<=int(f)<=520 else ''))
T.append('60\tls(%s)'%R[-1][6]);open('cand/%s.tsv'%out,'w').write('\n'.join(T)+'\n')
sys.dont_write_bytecode=True
import tas
r=tas.tas_build(os.path.abspath('cand/%s.tsv'%out));print(out,r['total_frames'],tas.tas_deploy(r['output'],name='tt_%s.stas'%out,overwrite=True)['bytes'])
