# utrc.py 元の台本名 出力名 Xを離すF RCのF : 着地後のRollから上投げRC(2投目)を出す台本。motion は RC の1F前、B は RC の F、その後 Y ホールド
import sys,os
sys.dont_write_bytecode=True
import tas
src,out,rel,T=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4])
BO=[int(x) for x in sys.argv[5].split(',')] if len(sys.argv)>5 else [] # 振りの Roll Boost の F
RB=['ar(0;3;0)','gr(0;0;0;-3;0;0)']
UT=['al(0;3;0)','gl(0;0;0;-2;0;0)','ar(0;3;0)','gr(0;0;0;-2;0;0)'];t=0;o=[]
for x in open('cand/%s.tsv'%src).read().splitlines():
    p=x.split('\t')
    if not p[0].isdigit():o.append(x);continue
    n=int(p[0]);F=t+1-297;t+=n
    if n!=1:
        if F<100:o.append(x)
        continue
    if F>T+20:break
    c=[z for z in p[1:]]
    if F>=rel:c=[z for z in c if z!='x']
    if F in BO:c=['zl']+[z for z in c if z=='x']+RB+['ls(113.6)']
    elif BO and BO[0]<F<T-1:c=['zl']+[z for z in c if z=='x']+['ls(113.6)']
    if F==T-1:c=['zl']+UT+[z for z in c if z.startswith('ls(')]
    if F>=T:c=(['b'] if F==T else ['y'])+['ls(113.6)'] # スイッチの方向(世界角 約203.6)
    o.append('1\t'+'\t'.join(c))
o+=['1\ty\tls(113.6)']*30+['20'];open('cand/%s.tsv'%out,'w').write('\n'.join(o)+'\n')
r=tas.tas_build(os.path.abspath('cand/%s.tsv'%out));print(out,'X離す',rel,'Boost',BO,'RC',T,r['total_frames'],tas.tas_deploy(r['output'],name='tt_%s.stas'%out,overwrite=True)['bytes'])
