# mktail.py 名前 着地F b1 b2 t r1 r2 th h 着地state F [元=sp6] [終わりF] : 上の床の着地後〜スイッチの台本。Spinの先回し(右/前/左)を転がり中と空中に入れる
import sys,os
sys.dont_write_bytecode=True
import tas
n=sys.argv[1];L,b1,b2,t=map(int,sys.argv[2:6]);r1,r2,th,h=map(float,sys.argv[6:10]);S=int(sys.argv[10]);base=sys.argv[11] if len(sys.argv)>11 else 'sp7';end=int(sys.argv[12]) if len(sys.argv)>12 else S+60;J=int(sys.argv[13]) if len(sys.argv)>13 else 8
ls=lambda w:'ls(%.4f)'%((w-90)%360);tt=0;o=[]
for x in open('cand/%s.tsv'%base).read().splitlines():
    p=x.split('\t')
    if not p[0].isdigit():o.append(x);continue
    F=tt+1-297
    if F>L:break
    tt+=int(p[0]);o.append(x)
B=['ar(0;3;0)','gr(0;0;0;-3;0;0)'];U=['al(0;3;0)','gl(0;0;0;-2;0;0)','ar(0;3;0)','gr(0;0;0;-2;0;0)'];T=L+t
B2=B;H=os.environ.get('HAND','')
if H=='L':B2=['al(0;3;0)','gl(0;0;0;-3;0;0)'];U=['ar(0;3;0)','gr(0;0;0;-2;0;0)']   # 2回目のBoost=左手、上投げ=右手
if H=='Y':B2=['al(0;3;0)','gl(0;0;0;-3;0;0)'];U=[]   # 確認用: 投げをYボタンにする
if H=='R':B2=['ar(0;3;0)','gr(0;0;0;-3;0;0)'];U=['al(0;3;0)','gl(0;0;0;-2;0;0)']   # 逆
HEAD=list(o);import spincheck
def body(cs):
  o=list(HEAD)
  for F in range(L+1,end+1):
      k=F-L;K=[]
      if F<T:
          K=['zl']+(B if k==b1 else B2 if k==b2 else U if F==T-1 else []);a=r1 if k<=b1+9 else r2
          if k>b1+1+cs and F<T-2 and k not in(b2,b2-1):a+=(k%3-1)*90
      elif F<=T+J: # 踏切のFまでは th に固定(真横のスティックは曲がるかどうかが不安定)
          a=th;K=(['b','y'] if H=='Y' and F==T else ['b']) if F in(T,T+J-2) else ['y'] if F<T+J-2 else [] if F<T+J else ['b']*0
      else:
          a=h+((F-T-J)%3-1)*90;K=['b'] if F==S+1 else ['zl'] if S+3<=F<=S+39 else []
      o.append('1\t'+''.join(z+'\t' for z in K)+ls(a))
  o.append('30');open('cand/%s.tsv'%n,'w').write('\n'.join(o)+'\n');return [f for f,_ in spincheck.check(n) if f>560]
for cs in range(0,24): # 先回しを始めるFを遅らせて、Spinの成立がBの5〜26F前に来るようにする(有効は30F)
  Z=body(cs)
  if any(S+1-26<=f<=S+1-4 for f in Z):break
else:print('Spinの成立が合わない')
r=tas.tas_build(os.path.abspath('cand/%s.tsv'%n));print(n,r['total_frames'],tas.tas_deploy(r['output'],name='tt_%s.stas'%n,overwrite=True)['bytes'])
print('先回しの遅れ',cs,'Spin成立',Z,'使うF',S+1)
