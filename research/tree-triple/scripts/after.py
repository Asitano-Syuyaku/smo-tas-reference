# after.py 出力名 終わりのF "F範囲:キー+キー@世界角,..." : sp6(スイッチを10.75秒で押す)の続き。角度なしはスティックなし。637F以降を指定する
# 例 "637-760/2:b" は 637 から 760 まで2Fおきに b
import sys,os
sys.path.insert(0,os.path.expanduser('./yuzu-mcp'));sys.dont_write_bytecode=True
import tas
out,end=sys.argv[1],int(sys.argv[2]);K={};A={};base=sys.argv[4] if len(sys.argv)>4 else 'sp6'
for q in sys.argv[3].split(','):
    r,b=q.split(':');b,_,ang=b.partition('@');r,_,st=r.partition('/');a=r.split('-')
    for f in range(int(a[0]),int(a[-1])+1,int(st or 1)):
        if b:K.setdefault(f,[]).extend(b.split('+'))
        if ang:
            z=ang.split('|');A[f]=float(z[(f-int(a[0]))%len(z)])
M={'TT':[],'ut':['al(0;3;0)','gl(0;0;0;-2;0;0)','ar(0;3;0)','gr(0;0;0;-2;0;0)'],'bst':['ar(0;3;0)','gr(0;0;0;-3;0;0)'], 'dr':['al(3;3;0)','gl(0;0;0;3;-3;0)'], 'dl':['al(-3;3;0)','gl(0;0;0;3;3;0)'], 'mu':['al(0;3;0)','gl(0;0;0;-3;0;0)'], 'md':['al(0;3;0)','gl(0;0;0;3;0;0)'], 'ul':['al(-3;3;0)','gl(0;0;0;-3;3;0)'], 'ur':['al(3;3;0)','gl(0;0;0;-3;-3;0)']}
t=0;o=[]
for x in open('cand/%s.tsv'%base).read().splitlines():
    p=x.split('\t')
    if not p[0].isdigit():o.append(x);continue
    n=int(p[0]);F=t+1-297
    if F>=637:break
    t+=n;o.append(x)
for F in range(637,end+1):
    k=[]
    for z in K.get(F,[]):k+=M.get(z,[z])
    o.append('1\t'+'\t'.join(k+(['ls(%.4f)'%((A[F]-90)%360)] if F in A else [])))
o.append('20');open('cand/%s.tsv'%out,'w').write('\n'.join(o)+'\n')
r=tas.tas_build(os.path.abspath('cand/%s.tsv'%out));print(out,r['total_frames'],tas.tas_deploy(r['output'],name='tt_%s.stas'%out,overwrite=True)['bytes'])
