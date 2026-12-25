# longx.py 結果ファイル 出力名 何番目 Xを離すF(GPからの差) : SJのスティックが進行方向から大きくずれる候補を除き、n番目の候補に「RC下投げ→Xホールド」「rs(135)とR2回」を付けた台本を作る
import sys,os,re,subprocess
sys.dont_write_bytecode=True
import tas
f,out,k,dx=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]);C=[]
for l in open(f):
    p=l.split('|')[1].split()
    if float(l.split()[0])<900 and abs((float(p[11])-272+180)%360-180)<40:C.append(l.strip())
print('使える候補',len(C));l=C[k];print(l[:60],l.split('|')[2])
subprocess.run(['python3','midtsv.py',out,l],check=True,capture_output=True)
rc,fj,sj,tj,gp,ld=map(int,re.search(r'RC(\d+) FJ(\d+) SJ(\d+) TJ(\d+).*GP(\d+) 着地(\d+)',l).groups());rel=gp+dx;t=0;o=[]
for x in open('cand/%s.tsv'%out).read().splitlines():
    p=x.split('\t')
    if not p[0].isdigit():o.append(x);continue
    n=int(p[0]);F=t+1-297;t+=n
    if n!=1:
        if F<100:o.append(x)
        else:end=p[1:]
        continue
    c=[z for z in p[1:] if not z.startswith('rs(')]
    if rc<=F<=gp:c=[z for z in c if z!='y']
    if rc<F<rel:c.insert(0,'x')
    if 345<=F<=rc+4:c.append('rs(135)')
    if F in(rc+5,tj+10):c.insert(0,'r')
    if F==1:o.append('/speed 4')
    if F==226:o.append('/speed 1')
    o.append('1\t'+'\t'.join(c))
o+=['1\tzl\t'+('x\t' if ld+1+j<rel else '')+'\t'.join(end) for j in range(30)]+['25','1\tr','40']
open('cand/%s.tsv'%out,'w').write('\n'.join(o)+'\n');r=tas.tas_build(os.path.abspath('cand/%s.tsv'%out));print(out,'Xを離すF',rel,tas.tas_deploy(r['output'],name='tt_%s.stas'%out,overwrite=True)['bytes'])
