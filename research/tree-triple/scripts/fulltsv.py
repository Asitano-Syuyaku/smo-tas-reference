# fulltsv.py 名前 "midall の結果1行" : 崖上382F〜スイッチを押すまでの台本。sp7 と同じ作り(下投げはX、カメラは RC+5F と TJ+10F にR)
import sys,os,subprocess,re
n,line=sys.argv[1:3];rd=lambda p:open(p).read().strip()
o=subprocess.run(['./midall','../lost_tree_sw.kcl','pool3.txt',rd('cand/s382a.txt'),rd('cand/land382l.txt'),'dump',line],capture_output=True,text=True,check=True).stdout.splitlines()
h=next(q for q in o if '| RC' in q);print(h[h.index('| RC'):]);R=[x.split()[1:] for x in o if x.startswith('R ')]
RC,TJ,L=(int(re.search(k+r'(\d+)',h)[1]) for k in('RC','TJ','着地'));L-=1 # 着地=Rollingの1F目。Dive が床に触れたのはその前のF
touch=int(re.search(r'触れる(\d+)',h)[1]);q=h.split('|')[1].split();tl=q[-9:]
DT=['al(0;3;0)','gl(0;0;0;2;0;0)','ar(0;3;0)','gr(0;0;0;2;0;0)'];RB=['ar(0;3;0)','gr(0;0;0;-3;0;0)'];f0=int(R[0][0]);t=0;T=[]
for l in open('cand/sp7.tsv'):
    l=l.rstrip('\n');p=l.split('\t')
    if not p[0].isdigit():T.append(l);continue
    f=t+1-297;t+=int(p[0])
    if f>=f0:break
    T.append(l)
for i,r in enumerate(R):
    f,zl,y,b,sh,_,ang=r[:7];f=int(f)
    if f>L:break
    rc=sh=='1' and R[i+1][3]=='1' and R[i+1][1]=='0';k=['zl'] if zl=='1' else []
    if b=='1':k.append('b')
    if y=='1' and zl=='1':k.append('y')
    if RC<f<=min(TJ+18,int(os.environ.get('XEND','542'))) and zl!='1':k.append('x') # 下投げの帽子は早めに戻す。戻ってから上投げRCまで13F以上あけないと上投げがSTになる(f2は12FでST)
    k+=DT if rc else RB if sh=='1' else [];k+=['r'] if f in(RC+5,TJ+10) else []
    T.append('1\t'+''.join(z+'\t' for z in k)+'ls(%s)'%ang+('\trs(135)' if f<=RC+4 else ''))
open('cand/%s_a.tsv'%n,'w').write('\n'.join(T)+'\n')
b1,b2,tt,j,bd=map(int,tl[:5]);S=touch+1+bd
print('着地',L,'踏切の設定',tl);print(subprocess.run(['python3','mktail.py',n,str(L),str(b1),str(b2),str(tt),*tl[5:9],str(S),n+'_a',str(S+45),str(j)],capture_output=True,text=True))
